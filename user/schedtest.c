// KALCHEMY[F6] TEST for the priority scheduler. Run on ONE CPU:  make qemu CPUS=1   then:  schedtest
// Three CPU-bound children get priority 9, 5, 1 (started worst-first). Each writes its priority into
// a pipe when it finishes, so the parent sees the real FINISH order. Strict priority => 1, 5, 9.
#include "kernel/types.h"
#include "user/user.h"
#include "kernel/procinfo.h" // KALCHEMY[F7] Only one CPU guarantees finish order.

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
  // KALCHEMY[F7] Parallel children can finish in any order.
  struct meminfo info;
  if (meminfo(&info) < 0)
    exit(1);
  int prios[3] = {9, 5, 1};
  int pfd[2];
  pipe(pfd);
  setpriority(getpid(), 0);   // parent highest priority so it can fork all children first
  for (int i = 0; i < 3; i++)
    if (fork() == 0)
      spin(prios[i], pfd[1]);
  close(pfd[1]);
  char order[3] = {0}; // KALCHEMY[F7] Detect incomplete results.
  for (int i = 0; i < 3; i++)   // read() sleeps, so children get the CPU
    read(pfd[0], &order[i], 1);
  for (int i = 0; i < 3; i++)
    wait(0);
  // KALCHEMY[F7] On SMP check that each child completed once.
  if (info.cpus > 1) {
    int seen = 0;
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++)
        if (order[i] == prios[j])
          seen |= 1 << j;
    printf("parallel completion: %d %d %d -> %s (use CPUS=1 for order)\n",
           order[0], order[1], order[2], seen == 7 ? "PASS" : "FAIL");
    exit(seen != 7);
  }
  int ok = order[0] == 1 && order[1] == 5 && order[2] == 9;
  printf("finish order: %d %d %d (expect 1 5 9) -> %s\n", order[0], order[1], order[2], ok ? "PASS" : "FAIL");
  exit(!ok);
}
