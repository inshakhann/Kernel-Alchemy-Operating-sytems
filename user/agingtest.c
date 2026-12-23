// KALCHEMY[F7] On one CPU the child needs a boost to run.
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int start, status, gate[2];
  if (pipe(gate) < 0)
    exit(1);
  setpriority(getpid(), 5);
  int pid = fork();
  if (pid < 0)
    exit(1);
  if (pid == 0) {
    if (read(gate[0], &start, sizeof(start)) != sizeof(start))
      exit(-1);
    exit(uptime() - start);
  }
  setpriority(getpid(), 4);
  start = uptime();
  write(gate[1], &start, sizeof(start));
  while (uptime() - start < 75)
    ;
  if (wait(&status) != pid)
    exit(1);
  int ok = status >= 50 && status < 75;
  printf("agingtest: priority 5 ran at +%d ticks, priority 4 busy for 75 -> %s\n",
         status, ok ? "PASS" : "FAIL (use CPUS=1)");
  exit(!ok);
}
