// KALCHEMY[F14] On one CPU the child must move from medium to high.
#include "kernel/types.h"
#include "user/user.h"
#include "kernel/procinfo.h"

int
main(void)
{
  int start, status, gate[2];
  if (pipe(gate) < 0)
    exit(1);
  setpriority(getpid(), 3);
  int pid = fork();
  if (pid < 0)
    exit(1);
  if (pid == 0) {
    if (read(gate[0], &start, sizeof(start)) != sizeof(start))
      exit(-1);
    exit(uptime() - start);
  }
  setpriority(getpid(), 2);
  start = uptime();
  write(gate[1], &start, sizeof(start));
  while (uptime() - start < 75)
    ;
  if (wait(&status) != pid)
    exit(1);
  // With spare CPUs this is a load demo, without a wait guarantee.
  struct meminfo info;
  if (meminfo(&info) < 0)
    exit(1);
  if (info.cpus > 1) {
    printf("agingtest: child ran at +%d ticks. Use CPUS=1 to check aging.\n",
           status);
    exit(0);
  }
  int ok = status >= 50 && status < 75;
  printf(
    "agingtest: priority 3 ran at +%d ticks, priority 2 busy for 75 -> %s\n",
    status, ok ? "PASS" : "FAIL");
  exit(!ok);
}
