// KALCHEMY[F6] TEST for the priority scheduler. Run on ONE CPU:  make qemu CPUS=1   then:  schedtest
// Start three CPU-bound children at priorities 9, 5 and 1.
// KALCHEMY[F14] A pipe reports completion across high, medium and low.
#include "kernel/types.h"
#include "user/user.h"
#include "kernel/procinfo.h" // KALCHEMY[F7] Only one CPU guarantees finish order.

static void
spin(int prio, int wfd, int gate)
{
  // KALCHEMY[F14] Start only after the parent has assigned all queues.
  char start;
  if (read(gate, &start, 1) != 1)
    exit(1);
  volatile unsigned long x = 0;
  for (unsigned long i = 0; i < 60000000UL; i++)
    x += i;
  char c = (char)prio;
  write(wfd, &c, 1); // report finish
  exit(0);
}

// KALCHEMY[F14] Priority 6 must get a turn while 3 is busy in Medium.
static int
rotation(void)
{
  int fds[2], start, delay;
  if (pipe(fds) < 0)
    return 0;
  setpriority(getpid(), 6);
  int child = fork();
  if (child < 0)
    return 0;
  if (!child) {
    if (read(fds[0], &start, sizeof(start)) != sizeof(start))
      exit(-1);
    exit(uptime() - start);
  }
  setpriority(getpid(), 3);
  start = uptime();
  write(fds[1], &start, sizeof(start));
  while (uptime() - start < 5)
    ;
  return wait(&delay) == child && delay >= 0 && delay < 5;
}

int
main(void)
{
  // KALCHEMY[F7] Parallel children can finish in any order.
  struct meminfo info;
  if (meminfo(&info) < 0)
    exit(1);
  int prios[3] = {9, 5, 1};
  int pfd[2], gate[2]; // KALCHEMY[F14]
  if (pipe(pfd) < 0 || pipe(gate) < 0)
    exit(1);
  setpriority(getpid(),
              0); // parent highest priority so it can fork all children first
  // KALCHEMY[F14] Move the ready children into low, medium and high.
  for (int i = 0; i < 3; i++) {
    int pid = fork();
    if (pid == 0) {
      close(gate[1]);
      spin(prios[i], pfd[1], gate[0]);
    }
    if (pid < 0 || setpriority(pid, prios[i]) < 0)
      exit(1);
  }
  close(gate[0]);
  write(gate[1], "run", 3);
  close(gate[1]);
  close(pfd[1]);
  char order[3] = {0};        // KALCHEMY[F7] Detect incomplete results.
  for (int i = 0; i < 3; i++) // read() sleeps, so children get the CPU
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
  int rr = rotation(); // KALCHEMY[F14]
  printf("medium queue rotation -> %s\n", rr ? "PASS" : "FAIL");
  int ok = rr && order[0] == 1 && order[1] == 5 && order[2] == 9;
  printf("finish order: %d %d %d (expect 1 5 9) -> %s\n", order[0], order[1],
         order[2], ok ? "PASS" : "FAIL");
  exit(!ok);
}
