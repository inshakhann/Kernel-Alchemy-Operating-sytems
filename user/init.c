// init: The initial user-level program

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/spinlock.h"
#include "kernel/sleeplock.h"
#include "kernel/fs.h"
#include "kernel/file.h"
#include "user/user.h"
#include "kernel/fcntl.h"

char *argv[] = {"alchemy", 0}; // KALCHEMY[F9]

int
main(void)
{
  int pid, wpid;

  if (open("console", O_RDWR) < 0) {
    mknod("console", CONSOLE, 0);
    open("console", O_RDWR);
  }
  dup(0); // stdout
  dup(0); // stderr

  // KALCHEMY[F9] Reap orphans and restart the dashboard.
  for (;;) {
    pid = fork();
    if (pid < 0) {
      pause(10);
      continue;
    }
    if (pid == 0) {
      exec("/alchemy", argv);
      pause(10);
      exit(1);
    }
    do {
      wpid = wait(0);
    } while (wpid > 0 && wpid != pid);
  }
}
