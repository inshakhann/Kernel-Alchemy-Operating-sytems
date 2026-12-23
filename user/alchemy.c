// KALCHEMY[F9] The first program visible after boot.
#include "kernel/types.h"
#include "user/user.h"
#include "user/tui.h"

static void
splash(void)
{
  static char *logo[] = {
    "  ███   █      █████  █   █  █████  █   █  █   █",
    " █   █  █      █      █   █  █      ██ ██  █   █",
    " █   █  █      █      █   █  █      █ █ █   █ █ ",
    " █████  █      █      █████  ████   █   █    █  ",
    " █   █  █      █      █   █  █      █   █    █  ",
    " █   █  █      █      █   █  █      █   █    █  ",
    " █   █  █████  █████  █   █  █████  █   █    █  ",
  };
  clear();
  color(GOLD);
  for (int i = 0; i < 7; i++) {
    move(7 + i, 15);
    put(logo[i]);
  }
  color(TEAL);
  move(13, 64);
  put("xv6");
  color(TEXT);
  move(16, 23);
  put("Turn a teaching kernel into your own.");
  move(19, 31);
  color(DIM);
  put("────  Loading  ────");
  flush();
  pause(15);
}

static void
run(char *path, char **argv, int prompt)
{
  tui_stop();
  int pid = fork();
  if (pid == 0) {
    exec(path, argv);
    fprintf(2, "Cannot start %s\n", path);
    exit(1);
  }
  if (pid > 0)
    wait(0);
  if (tui_start() < 0)
    exit(1);
  if (pid < 0 || prompt) {
    if (pid < 0)
      put("Cannot fork\n");
    put("\nPress any key to return");
    flush();
    getkey();
  }
}

int
main(int argc, char **argv)
{
  if (tui_start() < 0)
    exit(1);
  int nested = strcmp(argv[0], "dashboard") == 0;
  if (!nested)
    splash();
  for (;;) {
    title("ALCHEMY xv6");
    box(4, 3, 21, 78);
    move(6, 6);
    put("6  Shell");
    hints("Enter  open shell");
    flush();
    int key = getkey_timeout(10);
    if (key == '6' || key == ENTER)
      run("/sh", (char *[]){"sh", 0}, 0);
    if (nested && key == 'q')
      break;
  }
  tui_stop();
  exit(0);
}
