// KALCHEMY[F9] Keep the original shell command.
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  exec("/alchemy", (char *[]){"dashboard", 0});
  exit(1);
}
