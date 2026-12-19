// KALCHEMY[F6] TEST for trace(): expect [TRACE] lines for getpid and uptime, none for other calls,
// and the same lines for the forked child (mask inherited).
#include "kernel/types.h"
#include "user/user.h"
#include "kernel/syscall.h"

int
main(void)
{
  int r = trace((1 << SYS_getpid) | (1 << SYS_uptime));
  printf("trace() returned %d (expect 0)\n", r);
  printf("--- parent calls getpid, uptime (expect 2 [TRACE] lines) ---\n");
  getpid();
  uptime();
  if (fork() == 0) {
    printf("--- child calls getpid (expect 1 [TRACE] line, inherited mask) ---\n");
    getpid();
    exit(0);
  }
  wait(0);
  trace(0);
  printf("--- tracing off: getpid must print nothing ---\n");
  getpid();
  printf(r == 0 ? "tracetest: PASS\n" : "tracetest: FAIL\n");
  exit(r != 0);
}
