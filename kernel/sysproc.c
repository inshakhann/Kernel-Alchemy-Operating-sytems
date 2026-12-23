#include "procinfo.h"
#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    struct proc *p = myproc(); // KALCHEMY[F11]
    acquire(&p->lock);
    p->sz += n;
    release(&p->lock);
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// ===== KALCHEMY[F1] custom syscalls =====
// KALCHEMY[F1] Return 42.
uint64
sys_hello(void)
{
  // KALCHEMY[F7] Keep the result silent.
  return 42;
}

// KALCHEMY[F1] syscall #2 (simple): returns the number of non-UNUSED processes.
uint64
sys_getprocs(void)
{
  extern struct proc proc[NPROC];
  struct proc *p;
  int count = 0;

  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->state != UNUSED)
      count++;
    release(&p->lock);
  }
  return count;
}

extern struct proc proc[NPROC];

// KALCHEMY[F1] syscall #3 (EXTENDED): takes (user buffer, max) args, fills struct procinfo[]
// for every live process with copyout(), returns the count. Extended = arguments + user-memory copy.
uint64
sys_getprocinfo(void)
{
  uint64 addr;
  int max;
  argaddr(0, &addr);
  argint(1, &max);

  struct proc *my_p = myproc();
  struct proc *p;
  struct procinfo pi;
  int count = 0;

  // KALCHEMY[F11] Lock the parent link before the process.
  extern struct spinlock wait_lock;
  if (!addr || addr >= my_p->sz || max <= 0 || max > NPROC)
    return -1;
  for (p = proc; p < &proc[NPROC] && count < max; p++) {
    acquire(&wait_lock);
    acquire(&p->lock);
    if (p->state == UNUSED) {
      release(&p->lock);
      release(&wait_lock);
      continue;
    }
    memset(&pi, 0, sizeof(pi));
    pi.pid = p->pid;
    pi.ppid = p->parent ? p->parent->pid : 0;
    pi.state = p->state;
    pi.sz = p->sz;
    pi.syscall_count = p->syscall_count;
    pi.priority = p->priority;
    pi.base_priority = p->base_priority;
    pi.cpu_ticks = p->cpu_ticks;
    pi.ctx_switches = p->ctx_switches;
    if (p->state == RUNNABLE)
      pi.wait_ticks = nowticks() - p->ready_since;
    safestrcpy(pi.name, p->name, sizeof(pi.name));
    release(&p->lock);
    release(&wait_lock);
    if (addr >= my_p->sz || sizeof(pi) > my_p->sz - addr ||
        copyout(my_p->pagetable, my_p->sz, addr, (char *)&pi, sizeof(pi)) < 0)
      return -1;
    addr += sizeof(pi);
    count++;
  }
  return count;
}

// KALCHEMY[F2] trace(mask): set this process's trace mask (children inherit it in kfork).
uint64
sys_trace(void)
{
  uint64 mask; // KALCHEMY[F7]
  argaddr(0, &mask);
  if (mask >= (1UL << 33)) // KALCHEMY[F7] Highest call number is 32.
    return -1;
  myproc()->tracemask = mask;
  return 0;
}

// KALCHEMY[F5] setpriority(pid, prio): change a process's scheduling priority (0 best .. 9 worst).
uint64
sys_setpriority(void)
{
  int pid, prio;
  struct proc *p;
  argint(0, &pid);
  argint(1, &prio);
  if (prio < 0 || prio > PRIO_MAX)
    return -1;
  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->pid == pid && p->state != UNUSED) {
      // KALCHEMY[F14] Move queued tasks before releasing their lock.
      p->base_priority = prio;
      p->ready_since = nowticks();
      changepriority(p, prio);
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

// KALCHEMY[F7] Select event groups and read the newest records.
uint64
sys_klog(void)
{
  int flags;
  argint(0, &flags);
  if (flags & ~(KLOG_LIFE | KLOG_SCHED | KLOG_STATE))
    return -1;
  return logflags(flags);
}

uint64
sys_dmesg(void)
{
  uint64 addr;
  int n;
  argaddr(0, &addr);
  argint(1, &n);
  return logread(addr, n);
}

// KALCHEMY[F8] Mode zero restores cooked input.
uint64
sys_consmode(void)
{
  int flags;
  argint(0, &flags);
  if (flags & ~(RAW | NONBLOCK))
    return -1;
  return consolemode(flags);
}

// KALCHEMY[F10] Total includes pages reserved by the kernel.
uint64
sys_meminfo(void)
{
  uint64 addr;
  argaddr(0, &addr);
  struct proc *p = myproc();
  struct meminfo info = {freepages(), (PHYSTOP - KERNBASE) / PGSIZE,
                         __atomic_load_n(&online, __ATOMIC_RELAXED)};
  if (!addr || addr >= p->sz || sizeof(info) > p->sz - addr)
    return -1;
  return copyout(p->pagetable, p->sz, addr, (char *)&info, sizeof(info));
}

// KALCHEMY[F11] Take a stable snapshot of the timeline.
uint64
sys_getsched(void)
{
  uint64 addr;
  int n;
  argaddr(0, &addr);
  argint(1, &n);
  return schedread(addr, n);
}
