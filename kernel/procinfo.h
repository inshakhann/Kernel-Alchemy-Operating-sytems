struct procinfo {
  int pid;
  int state;
  int syscall_count;
  char name[16];
};
