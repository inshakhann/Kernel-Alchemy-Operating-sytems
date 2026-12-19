// KALCHEMY[F6] ANSI terminal dashboard for xv6 process and syscall demos.
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/procinfo.h"
#include "user/user.h"

#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define CLEAR   "\033[2J\033[H"

#define LINE "+---------------------------------------------------------------+\n"

static char *state_name[] = {
  "UNUSED", "USED", "SLEEP", "RUNNABLE", "RUNNING", "ZOMBIE"
};

static char *state_color(int state) {
  switch (state) {
  case 2: return CYAN;
  case 3: return YELLOW;
  case 4: return GREEN;
  case 5: return RED;
  default: return WHITE;
  }
}

static void print_number(int value, int width) {
  int digits = 1;
  int n = value;

  if (n < 0) {
    digits++;
    n = -n;
  }
  while (n >= 10) {
    n /= 10;
    digits++;
  }
  while (digits++ < width)
    printf(" ");
  printf("%d", value);
}

static void draw_header(void) {
  int total = getprocs();

  printf(CLEAR);
  printf(CYAN BOLD LINE RESET);
  printf(CYAN BOLD "|" RESET "       " MAGENTA BOLD "KERNEL ALCHEMY" RESET
         CYAN BOLD "  /  " RESET BLUE BOLD "XV6 SYSTEM DASHBOARD"
         RESET "                  " CYAN BOLD "|\n" RESET);
  printf(CYAN BOLD LINE RESET);
  printf("  " DIM "Process monitor and syscall demos" RESET
         "                         " DIM "xv6-riscv" RESET "\n");
  printf("  " WHITE "ACTIVE PROCESSES  " GREEN BOLD "%d" RESET
         "       " WHITE "SYSCALLS  " YELLOW "hello  getprocs  getprocinfo" RESET "\n",
         total);
  printf(CYAN LINE RESET);
}

static void show_processes(void) {
  struct procinfo table[64];
  int count = getprocinfo(table, 64);

  printf("\n" BOLD WHITE "  PID   STATE       SYSCALLS   NAME\n" RESET);
  printf(DIM "  ----  ----------  --------   ----------------\n" RESET);
  if (count < 0) {
    printf("  " RED BOLD "getprocinfo() failed" RESET "\n");
    return;
  }

  for (int i = 0; i < count; i++) {
    int state = table[i].state;
    int len = 0;

    if (state < 0 || state > 5)
      state = 0;
    while (state_name[state][len])
      len++;

    printf("  ");
    print_number(table[i].pid, 4);
    printf("  %s%s%s", state_color(state), state_name[state], RESET);
    while (len++ < 12)
      printf(" ");
    print_number(table[i].syscall_count, 8);
    printf("   " CYAN "%s" RESET "\n", table[i].name);
  }
}

static void wait_for_enter(void) {
  char input[8];
  printf("\n" DIM "Press Enter to return to the menu..." RESET);
  gets(input, sizeof(input));
}

int main(void) {
  char input[16];

  for (;;) {
    draw_header();
    printf("\n  " BOLD "DASHBOARD MENU" RESET "\n\n");
    printf("  " GREEN BOLD "[1]" RESET "  Process table       " DIM "PID, state, syscall count" RESET "\n");
    printf("  " GREEN BOLD "[2]" RESET "  Process count       " DIM "getprocs()" RESET "\n");
    printf("  " GREEN BOLD "[3]" RESET "  Kernel hello        " DIM "hello() returns 42" RESET "\n");
    printf("  " GREEN BOLD "[4]" RESET "  Fork demo           " DIM "create and reap a child" RESET "\n");
    printf("  " RED BOLD   "[q]" RESET "  Quit\n\n");
    printf("  " YELLOW BOLD "Select an option > " RESET);

    gets(input, sizeof(input));
    switch (input[0]) {
    case '1':
      draw_header();
      show_processes();
      wait_for_enter();
      break;
    case '2': {
      int count = getprocs();
      draw_header();
      printf("\n  Active processes: " GREEN BOLD "%d" RESET "\n", count);
      wait_for_enter();
      break;
    }
    case '3': {
      int result;
      draw_header();
      printf("\n  Calling " YELLOW "hello()" RESET "...\n");
      result = hello();
      printf("  Return value: " GREEN BOLD "%d" RESET "\n", result);
      wait_for_enter();
      break;
    }
    case '4': {
      int pid;
      draw_header();
      printf("\n  Starting a temporary child process...\n");
      pid = fork();
      if (pid == 0) {
        getprocs();
        hello();
        exit(0);
      } else if (pid > 0) {
        wait(0);
        printf("  Child process " GREEN BOLD "%d" RESET " exited.\n", pid);
      } else {
        printf("  " RED BOLD "fork() failed" RESET "\n");
      }
      wait_for_enter();
      break;
    }
    case 'q':
    case 'Q':
      printf(CLEAR GREEN BOLD "Exited Kernel Alchemy Dashboard.\n" RESET);
      exit(0);
    default:
      printf("\n  " RED "Choose 1, 2, 3, 4, or q." RESET "\n");
      wait_for_enter();
      break;
    }
  }
}
