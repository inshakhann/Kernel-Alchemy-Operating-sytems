// KALCHEMY[F7] Count only events from this test and its child.
#include "kernel/types.h"
#include "kernel/syscall.h"
#include "kernel/procinfo.h"
#include "user/user.h"

static struct logentry records[LOG_CAP];

int
main(void)
{
  int parent = getpid(), a = 0, b = 0;
  int r = trace((1 << SYS_getpid) | (1 << SYS_uptime));
  getpid();
  uptime();
  int child = fork();
  if (child == 0) {
    getpid();
    exit(0);
  }
  wait(0);
  trace(0);
  getpid();
  int n = dmesg(records, LOG_CAP);
  for (int i = 0; i < n; i++) {
    if (records[i].kind == LOG_TRACE) {
      a += records[i].pid == parent;
      b += records[i].pid == child;
    }
  }
  int ok = r == 0 && a == 2 && b == 1;
  printf("tracetest: parent=%d child=%d -> %s\n", a, b, ok ? "PASS" : "FAIL");
  exit(!ok);
}
