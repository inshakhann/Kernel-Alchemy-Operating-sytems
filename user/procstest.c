#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int n = getprocs();
  printf("Active processes: %d\n", n);
  exit(0);
}
