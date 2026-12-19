// KALCHEMY[F5] "nice" command: nice <pid> <prio 0..9>  (0 = highest priority)
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 3) {
    fprintf(2, "usage: nice pid prio(0-9)\n");
    exit(1);
  }
  if (setpriority(atoi(argv[1]), atoi(argv[2])) < 0) {
    fprintf(2, "nice: failed\n");
    exit(1);
  }
  exit(0);
}
