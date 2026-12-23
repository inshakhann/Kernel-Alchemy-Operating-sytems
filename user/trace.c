// KALCHEMY[F2] "trace" command: trace <mask> <cmd> [args]   e.g.  trace 32 grep hello README
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc < 3) {
    fprintf(2, "usage: trace mask command [args]\n");
    exit(1);
  }
  // KALCHEMY[F7] Parse all 33 mask bits.
  uint64 mask = 0;
  for (char *s = argv[1]; *s; s++) {
    if (*s < '0' || *s > '9' || mask > (1UL << 32))
      exit(1);
    mask = mask * 10 + *s - '0';
  }
  if (mask >= (1UL << 33) || trace(mask) < 0) {
    fprintf(2, "trace: failed\n");
    exit(1);
  }
  exec(argv[2], &argv[2]);
  fprintf(2, "trace: exec %s failed\n", argv[2]);
  exit(1);
}
