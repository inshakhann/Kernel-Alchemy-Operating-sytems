// KALCHEMY[F7] Read one stable snapshot before printing.
#include "kernel/types.h"
#include "kernel/procinfo.h"
#include "user/user.h"

static struct logentry logbuf[LOG_CAP];

int
main(void)
{
  int n = dmesg(logbuf, LOG_CAP);
  for (int i = 0; i < n; i++)
    printf("[t=%d] %s\n", logbuf[i].tick, logbuf[i].text);
  exit(n < 0);
}
