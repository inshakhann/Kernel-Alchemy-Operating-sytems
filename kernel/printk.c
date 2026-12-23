//
// formatted console output -- printk, panic.
//

#include <stdarg.h>

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "proc.h"
#include "procinfo.h" // KALCHEMY[F7]

volatile int panicking = 0; // printing a panic message
volatile int panicked = 0;  // spinning forever at end of a panic

// lock to avoid interleaving concurrent printk's.
static struct {
  struct spinlock lock;
} pr;

// KALCHEMY[F7] One lock protects both the flags and the ring.
static struct spinlock eventlock;
static int klog_flags = 0;
static struct logentry events[LOG_CAP];
static int next, count;

static char digits[] = "0123456789abcdef";

// KALCHEMY[F7] A null destination means panic output.
static void
emit(char **dst, int c)
{
  if (!dst)
    consputc(c);
  else if (*dst < events[next].text + sizeof(events[next].text) - 1)
    *(*dst)++ = c;
}

static void
printint(char **dst, long long xx, int base, int sign)
{
  char buf[20];
  int i;
  unsigned long long x;

  if (sign && (sign = (xx < 0)))
    x = -xx;
  else
    x = xx;

  i = 0;
  do {
    buf[i++] = digits[x % base];
  } while ((x /= base) != 0);

  if (sign)
    buf[i++] = '-';

  while (--i >= 0)
    emit(dst, buf[i]);
}

static void
printptr(char **dst, uint64 x)
{
  int i;
  emit(dst, '0');
  emit(dst, 'x');
  for (i = 0; i < (sizeof(uint64) * 2); i++, x <<= 4)
    emit(dst, digits[x >> (sizeof(uint64) * 8 - 4)]);
}

// KALCHEMY[F7] Use the same format for events and panics.
static void
format(char **dst, char *fmt, va_list ap)
{
  int i, cx, c0, c1, c2;
  char *s;

  for (i = 0; (cx = fmt[i] & 0xff) != 0; i++) {
    if (cx != '%') {
      emit(dst, cx);
      continue;
    }
    i++;
    c0 = fmt[i + 0] & 0xff;
    c1 = c2 = 0;
    if (c0)
      c1 = fmt[i + 1] & 0xff;
    if (c1)
      c2 = fmt[i + 2] & 0xff;
    if (c0 == 'd') {
      printint(dst, va_arg(ap, int), 10, 1);
    } else if (c0 == 'l' && c1 == 'd') {
      printint(dst, va_arg(ap, uint64), 10, 1);
      i += 1;
    } else if (c0 == 'l' && c1 == 'l' && c2 == 'd') {
      printint(dst, va_arg(ap, uint64), 10, 1);
      i += 2;
    } else if (c0 == 'u') {
      printint(dst, va_arg(ap, uint32), 10, 0);
    } else if (c0 == 'l' && c1 == 'u') {
      printint(dst, va_arg(ap, uint64), 10, 0);
      i += 1;
    } else if (c0 == 'l' && c1 == 'l' && c2 == 'u') {
      printint(dst, va_arg(ap, uint64), 10, 0);
      i += 2;
    } else if (c0 == 'x') {
      printint(dst, va_arg(ap, uint32), 16, 0);
    } else if (c0 == 'l' && c1 == 'x') {
      printint(dst, va_arg(ap, uint64), 16, 0);
      i += 1;
    } else if (c0 == 'l' && c1 == 'l' && c2 == 'x') {
      printint(dst, va_arg(ap, uint64), 16, 0);
      i += 2;
    } else if (c0 == 'p') {
      printptr(dst, va_arg(ap, uint64));
    } else if (c0 == 'c') {
      emit(dst, va_arg(ap, uint));
    } else if (c0 == 's') {
      if ((s = va_arg(ap, char *)) == 0)
        s = "(null)";
      for (; *s; s++)
        emit(dst, *s);
    } else if (c0 == '%') {
      emit(dst, '%');
    } else if (c0 == 0) {
      break;
    } else {
      // Print unknown % sequence to draw attention.
      emit(dst, '%');
      emit(dst, c0);
    }
  }
}

// KALCHEMY[F7] Only panic writes kernel messages to the UART.
int
printk(char *fmt, ...)
{
  va_list ap;
  if (panicking == 0)
    acquire(&pr.lock);
  va_start(ap, fmt);
  format(0, fmt, ap);
  va_end(ap);

  if (panicking == 0)
    release(&pr.lock);

  return 0;
}

void
panic(char *s)
{
  panicking = 1;
  printk("panic: ");
  printk("%s\n", s);
  panicked = 1; // freeze uart output from other CPUs
  for (;;)
    ;
}

void
printkinit(void)
{
  initlock(&pr.lock, "pr");
  initlock(&eventlock, "events"); // KALCHEMY[F7]
}

// KALCHEMY[F7] Trace is selected per process. Kind zero is a diagnostic.
int
logflags(int flags)
{
  acquire(&eventlock);
  int old = klog_flags;
  klog_flags = flags;
  release(&eventlock);
  return old;
}

void
event(int kind, int pid, char *fmt, ...)
{
  acquire(&eventlock);
  if (kind == 0 || kind == LOG_TRACE || (klog_flags & kind)) {
    struct logentry *e = &events[next];
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    e->pid = pid;
    e->tick = nowticks();
    char *dst = e->text;
    va_list ap;
    va_start(ap, fmt);
    format(&dst, fmt, ap);
    va_end(ap);
    next = (next + 1) % LOG_CAP;
    if (count < LOG_CAP)
      count++;
  }
  release(&eventlock);
}

int
logread(uint64 addr, int n)
{
  struct proc *p = myproc();
  if (!addr || n < 1 || n > LOG_CAP || addr >= p->sz)
    return -1;
  acquire(&eventlock);
  if (n > count)
    n = count;
  if (n * sizeof(events[0]) > p->sz - addr)
    n = -1;
  for (int i = 0; i < n; i++) {
    int slot = (next + LOG_CAP - n + i) % LOG_CAP;
    if (copyout(p->pagetable, p->sz, addr, (char *)&events[slot],
                sizeof(events[slot])) < 0) {
      n = -1;
      break;
    }
    addr += sizeof(events[slot]);
  }
  release(&eventlock);
  return n;
}
