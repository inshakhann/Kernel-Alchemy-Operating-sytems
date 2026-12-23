// KALCHEMY[F4] "klog" command: klog <flags>  (1=lifecycle 2=scheduler dispatch 4=sleep/wakeup/yield; 0=off)
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "usage: klog flags   (1=life 2=sched 4=state, sum them, 0=off)\n");
    exit(1);
  }
  // KALCHEMY[F7] Reject input that atoi would silently turn into zero.
  if (argv[1][0] < '0' || argv[1][0] > '7' || argv[1][1]) {
    fprintf(2, "klog: expected flags 0..7\n");
    exit(1);
  }
  int old = klog(atoi(argv[1]));
  printf("klog: flags %d -> %d\n", old, atoi(argv[1]));
  exit(0);
}
