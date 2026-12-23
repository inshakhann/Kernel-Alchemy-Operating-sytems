// KALCHEMY[F6] TEST: getprocs() must grow by one while a child is alive and shrink after wait().
#include "kernel/types.h"
#include "user/user.h"

// KALCHEMY[F15] Measure heap growth, reuse and release in bytes.
#include "kernel/riscv.h"

static int
heaptest(void)
{
  char *start = sbrk(0);
  char *a = malloc(32);
  char *b = malloc(32);
  if (!a || !b)
    return 0;
  int small = sbrk(0) - start;
  b[0] = 42;
  free(a);
  char *large = malloc(3 * PGSIZE);
  if (!large)
    return 0;
  large[3 * PGSIZE - 1] = 7;
  free(large);
  int released = sbrk(0) - start;
  int intact = b[0] == 42;
  free(b);
  int final = sbrk(0) - start;
  printf("heap growth: small=%d after large free=%d after all frees=%d\n",
         small, released, final);
  return intact && small == PGSIZE && released == PGSIZE && final == 0 &&
         malloc(~0U) == 0;
}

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
  int ok = (during == before + 1) && (after == before) && heaptest(); // KALCHEMY[F15]
  printf(ok ? "procstest: PASS\n" : "procstest: FAIL\n");
  exit(!ok);
}
