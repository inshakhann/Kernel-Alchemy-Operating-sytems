// KALCHEMY[F6] extra demo: ANSI dashboard built on getprocs()/getprocinfo().
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/procinfo.h"
#include "user/user.h"

// ANSI escape codes for colors and screen control
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define CLEAR   "\033[2J\033[H"

static char *states[] = {
  "UNUSED  ",
  "USED    ",
  "SLEEPING",
  "RUNNABLE",
  "RUNNING ",
  "ZOMBIE  "
};

static char *state_color(int s) {
  switch (s) {
    case 4: return GREEN;   // RUNNING
    case 3: return YELLOW;  // RUNNABLE
    case 2: return CYAN;    // SLEEPING
    case 5: return RED;     // ZOMBIE
    default: return RESET;
  }
}

static void draw_header(void) {
  int total = getprocs();
  printf(CLEAR);
  printf(CYAN BOLD "+======================================================+\n" RESET);
  printf(CYAN BOLD "|        " MAGENTA "KERNEL ALCHEMY - xv6 SYSTEM DASHBOARD" CYAN "         |\n" RESET);
  printf(CYAN BOLD "+======================================================+\n" RESET);
  printf(BOLD "  Active Processes: " GREEN "%d" RESET "   |   Custom Syscalls: " YELLOW "hello, getprocs, getprocinfo\n" RESET, total);
  printf(CYAN "+------------------------------------------------------+\n" RESET);
}

static void show_ps_table(void) {
  struct procinfo ptable[64];
  int n = getprocinfo(ptable, 64);

  printf("\n" BOLD BLUE "  PID   STATE       SYSCALLS   NAME\n" RESET);
  printf("  ---   ---------   --------   ----------------\n");

  if (n < 0) {
    printf(RED "  Error: getprocinfo() failed.\n" RESET);
    return;
  }

  for (int i = 0; i < n; i++) {
    int st = ptable[i].state;
    if (st < 0 || st > 5) st = 0;
    printf("  %d     %s%s%s    %d          %s\n",
           ptable[i].pid,
           state_color(st),
           states[st],
           RESET,
           ptable[i].syscall_count,
           ptable[i].name);
  }
  printf("\n");
}

static void wait_enter(void) {
  char buf[16];
  printf(BOLD "\n  Press Enter to return to menu..." RESET);
  gets(buf, sizeof(buf));
}

int main(void) {
  char input[16];

  while (1) {
    draw_header();
    printf("\n" BOLD "  MENU OPTIONS:\n" RESET);
    printf("    " GREEN "[1]" RESET " Live Process Table   " CYAN "(SYS_getprocinfo + copyout)\n" RESET);
    printf("    " GREEN "[2]" RESET " Active Process Count " CYAN "(SYS_getprocs)\n" RESET);
    printf("    " GREEN "[3]" RESET " Kernel Hello Test    " CYAN "(SYS_hello)\n" RESET);
    printf("    " GREEN "[4]" RESET " Spawn Demo Child     " CYAN "(fork + exit + syscall count)\n" RESET);
    printf("    " RED   "[q]" RESET " Exit Dashboard\n\n");
    printf(BOLD YELLOW "  Select option > " RESET);

    gets(input, sizeof(input));
    char choice = input[0];

    if (choice == '1') {
      draw_header();
      show_ps_table();
      wait_enter();
    } else if (choice == '2') {
      draw_header();
      int count = getprocs();
      printf("\n  " BOLD "Active Processes reported by kernel: " GREEN "%d\n" RESET, count);
      wait_enter();
    } else if (choice == '3') {
      draw_header();
      printf("\n  Calling " YELLOW "hello()" RESET " syscall...\n");
      int ret = hello();
      printf("  Kernel returned: " GREEN BOLD "%d\n" RESET, ret);
      wait_enter();
    } else if (choice == '4') {
      draw_header();
      printf("\n  Forking a temporary child process...\n");
      int pid = fork();
      if (pid == 0) {
        // Child makes a few syscalls so its syscall_count goes up
        getprocs();
        hello();
        exit(0);
      } else if (pid > 0) {
        wait(0);
        printf("  " GREEN "Child process (PID %d) finished and exited.\n" RESET, pid);
        printf("  (Check the [PROC] exiting log above for its syscall count!)\n");
      } else {
        printf(RED "  fork() failed.\n" RESET);
      }
      wait_enter();
    } else if (choice == 'q' || choice == 'Q') {
      printf(CLEAR);
      printf(GREEN "Exited Kernel Alchemy Dashboard.\n" RESET);
      exit(0);
    }
  }
}
