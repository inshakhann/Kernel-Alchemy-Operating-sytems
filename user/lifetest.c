// KALCHEMY[F7] Check lifecycle records after reaping the children.
#include "kernel/param.h"
#include "kernel/procinfo.h"
static struct logentry records[LOG_CAP];
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int old = klog(1 | 4);
  int a = fork();
  if (a == 0)
    exit(7);
  int b = fork();
  if (b == 0) {
    pause(5);
    exit(0);
  }
  int c = fork();
  if (c == 0) {
    for (;;)
      pause(1);
  }
  pause(2);
  kill(c);
  int st, reaped = 0, status7 = 0;
  for (int i = 0; i < 3; i++) {
    int p = wait(&st);
    if (p > 0)
      reaped++;
    if (p == a && st == 7)
      status7 = 1;
  }
  klog(old);
  int n = dmesg(records, LOG_CAP), life = 0;
  for (int i = 0; i < n; i++)
    if (records[i].kind == KLOG_LIFE && records[i].pid == a)
      life++;
  int ok = reaped == 3 && status7 && life == 4;
  printf("lifetest: reaped=%d status_ok=%d -> %s\n", reaped, status7, ok ? "PASS" : "FAIL");
  exit(!ok);
}
