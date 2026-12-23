// KALCHEMY[F1] "ps" user command: uses the extended getprocinfo() syscall.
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
  static struct procinfo ptable[64]; // KALCHEMY[F11] Keep off the stack.
  int n = getprocinfo(ptable, 64);
  if (n < 0) {
    printf("ps: getprocinfo failed\n");
    exit(1);
  }

  printf("PID\tSTATE\t\tPRIO\tSYSCALLS\tNAME\n");  // KALCHEMY[F5] PRIO column added
  for (int i = 0; i < n; i++) {
    printf("%d\t%s\t\t%d\t%d\t\t%s\n",
           ptable[i].pid,
           states[ptable[i].state],
           ptable[i].priority,
           ptable[i].syscall_count,
           ptable[i].name);
  }
  exit(0);
}
