// KALCHEMY[F6] TEST: getprocs() must grow by one while a child is alive and shrink after wait().
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int before = getprocs();
  int pfd[2];
  pipe(pfd);
  int pid = fork();
  if (pid == 0) {
    char c;
    read(pfd[0], &c, 1);   // child blocks until parent releases it
    exit(0);
  }
  int during = getprocs();
  write(pfd[1], "x", 1);
  wait(0);
  int after = getprocs();
  printf("procstest: before=%d during=%d after=%d\n", before, during, after);
  int ok = (during == before + 1) && (after == before);
  printf(ok ? "procstest: PASS\n" : "procstest: FAIL\n");
  exit(!ok);
}
