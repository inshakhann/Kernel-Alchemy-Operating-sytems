// KALCHEMY[F6] TEST for the priority scheduler. Run on ONE CPU:  make qemu CPUS=1   then:  schedtest
// Three CPU-bound children get priority 9, 5, 1 (started worst-first). Each writes its priority into
// a pipe when it finishes, so the parent sees the real FINISH order. Strict priority => 1, 5, 9.
#include "kernel/types.h"
#include "user/user.h"

static void
spin(int prio, int wfd)
{
  setpriority(getpid(), prio);
  volatile unsigned long x = 0;
  for (unsigned long i = 0; i < 60000000UL; i++)
    x += i;
  char c = (char)prio;
  write(wfd, &c, 1);   // report finish
  exit(0);
}

int
main(void)
{
  int prios[3] = {9, 5, 1};
  int pfd[2];
  pipe(pfd);
  setpriority(getpid(), 0);   // parent highest priority so it can fork all children first
  for (int i = 0; i < 3; i++)
    if (fork() == 0)
      spin(prios[i], pfd[1]);
  close(pfd[1]);
  char order[3];
  for (int i = 0; i < 3; i++)   // read() sleeps, so children get the CPU
    read(pfd[0], &order[i], 1);
  for (int i = 0; i < 3; i++)
    wait(0);
  int ok = order[0] == 1 && order[1] == 5 && order[2] == 9;
  printf("finish order: %d %d %d (expect 1 5 9) -> %s\n", order[0], order[1], order[2], ok ? "PASS" : "FAIL");
  exit(!ok);
}
