#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/procinfo.h"
#include "user/user.h"

static char *states[] = {
  "UNUSED", "USED", "SLEEPING", "RUNNABLE", "RUNNING", "ZOMBIE"
};

int
main(void)
{
  struct procinfo ptable[64];
  int n = getprocinfo(ptable, 64);
  if (n < 0) {
    printf("ps: getprocinfo failed\n");
    exit(1);
  }

  printf("PID\tSTATE\t\tSYSCALLS\tNAME\n");
  for (int i = 0; i < n; i++) {
    printf("%d\t%s\t\t%d\t\t%s\n",
           ptable[i].pid,
           states[ptable[i].state],
           ptable[i].syscall_count,
           ptable[i].name);
  }
  exit(0);
}
