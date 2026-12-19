#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int res = hello();
  printf("hello() returned: %d\n", res);
  exit(0);
}
