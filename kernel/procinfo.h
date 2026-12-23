// KALCHEMY[F1] struct filled by the EXTENDED syscall getprocinfo() and read by ps/dashboard.
struct procinfo {
  int pid;
  int state;
  int syscall_count;
  char name[16];
  int priority;   // KALCHEMY[F5] added so ps can show scheduling priority
};

// KALCHEMY[F7] A snapshot is ordered oldest to newest.
#define LOG_CAP 128
#define LOG_TRACE 8
struct logentry {
  unsigned tick;
  int kind;
  int pid;
  char text[80];
};

// KALCHEMY[F10] Physical page counts and online CPUs.
struct meminfo {
  int free_pages, total_pages, cpus;
};
