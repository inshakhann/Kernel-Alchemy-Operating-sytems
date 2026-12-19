// KALCHEMY[F1] struct filled by the EXTENDED syscall getprocinfo() and read by ps/dashboard.
struct procinfo {
  int pid;
  int state;
  int syscall_count;
  char name[16];
  int priority;   // KALCHEMY[F5] added so ps can show scheduling priority
};
