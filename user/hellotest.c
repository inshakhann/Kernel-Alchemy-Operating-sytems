// KALCHEMY[F6] TEST for custom syscalls hello(), getprocs() and the extended getprocinfo().
#include "kernel/types.h"
#include "kernel/procinfo.h"
#include "user/user.h"

static int fails;
static void
check(char *what, int ok)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok)
    fails++;
}

int
main(void)
{
  struct procinfo pi[64];
  int n, i, found = 0;

  check("hello() returns 42", hello() == 42);
  n = getprocs();
  check("getprocs() >= 2 (init + this test)", n >= 2);
  int m = getprocinfo(pi, 64);
  check("getprocinfo() count matches getprocs()", m == n);
  for (i = 0; i < m; i++)
    if (pi[i].pid == getpid() && pi[i].syscall_count > 0 && pi[i].priority >= 0)
      found = 1;
  check("getprocinfo() lists this process with syscall_count > 0", found);
  check("getprocinfo(bad pointer) fails", getprocinfo((struct procinfo *)0xFFFFFFF0000L, 4) < 0);
  printf(fails ? "hellotest: %d FAILED\n" : "hellotest: ALL PASSED\n", fails);
  exit(fails != 0);
}
