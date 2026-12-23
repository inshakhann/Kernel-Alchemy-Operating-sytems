// KALCHEMY[F9] The first program visible after boot.
#include "kernel/types.h"
#include "user/user.h"
#include "user/tui.h"
// KALCHEMY[F10] File and system panels.
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/procinfo.h"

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
    // KALCHEMY[F10] Keep the result visible until the next dashboard frame.
    printf("%s\nPress any key to return\n", pid < 0 ? "Cannot fork" : "");
    getkey();
  }
}

// KALCHEMY[F10] Home and System share the same live readings.
static void
label(int row, char *s)
{
  move(row, 39);
  color(DIM);
  put(s);
  move(row, 54);
  color(TEXT);
}

static void
systempanel(void)
{
  struct meminfo m;
  box(4, 36, 20, 78);
  move(6, 39);
  color(TEAL);
  put("System");
  if (meminfo(&m) < 0)
    return;
  label(8, "Uptime");
  number((uint)uptime() / 10);
  put(" s");
  label(10, "Processes");
  number(getprocs());
  label(12, "Free memory");
  number(m.free_pages * 4);
  put(" / ");
  number(m.total_pages * 4);
  put(" KiB");
  label(14, "CPUs");
  number(m.cpus);
  put(" online  /  ");
  number(NCPU);
  put(" max");
  label(16, "Scheduler");
  put("3 queues + aging"); // KALCHEMY[F14]
  label(18, "Clock");
  put("10 ticks per second");
}

static void
systemview(void)
{
  for (;;) {
    title("System");
    systempanel();
    box(4, 3, 20, 33);
    move(6, 6);
    color(TEAL);
    put("Kernel Alchemy");
    color(TEXT);
    move(8, 6);
    put("xv6 on RISC-V");
    move(10, 6);
    put("4096 bytes per page");
    move(12, 6);
    number(NPROC); // KALCHEMY[F10]
    put(" process slots");
    move(14, 6);
    // KALCHEMY[F14] Queue boundaries match nice and Task Manager.
    put("High 0-2   Medium 3-6");
    move(15, 6);
    put("Low 7-9");
    move(16, 6);
    put("Boost every 51 ticks");
    move(18, 6);
    put("Round-robin per queue");
    hints("q back");
    flush();
    int k = getkey_timeout(10);
    if (k == 'q' || k == ESC)
      return;
  }
}

static struct {
  char *name, *description;
  char *args[4];
} programs[] = {
  {"hellotest", "Check hello and process information", {"hellotest"}},
  {"procstest", "Check fork, wait and heap page release", {"procstest"}}, // KALCHEMY[F15]
  {"lifetest", "Check lifecycle records in the log", {"lifetest"}},
  {"schedtest", "Check priority order on one CPU", {"schedtest"}},
  {"agingtest", "Watch a waiting child run on one CPU", {"agingtest"}},
  {"tracetest", "Check trace inheritance", {"tracetest"}},
  {"trace", "Trace getpid calls in hellotest", {"trace", "2048", "hellotest"}},
  {"ps", "Print a process snapshot", {"ps"}},
  {"dmesg", "Print the last 128 kernel events", {"dmesg"}},
  {"ls", "List the root directory", {"ls"}},
  {"forktest", "Exercise process allocation", {"forktest"}},
};

static void
launcher(void)
{
  int sel = 0, n = sizeof(programs) / sizeof(programs[0]);
  for (;;) {
    title("Programs");
    box(3, 3, 22, 78);
    for (int i = 0; i < n; i++) {
      move(5 + i, 6);
      reverse(sel == i);
      put("  ");
      put(programs[i].name);
      put("  ");
      reverse(0);
      move(5 + i, 25);
      put(programs[i].description);
    }
    hints("Up/Down select  Enter run  q back");
    flush();
    int k = getkey_timeout(10);
    if (k == 'q' || k == ESC)
      return;
    if (k == UP)
      sel = (sel + n - 1) % n;
    if (k == DOWN)
      sel = (sel + 1) % n;
    if (k == ENTER) {
      run(programs[sel].name, programs[sel].args, 1);
      return;
    }
  }
}

// KALCHEMY[F10] Read only the visible directory entries into memory.
#define ROWS 15
static struct item {
  char name[DIRSIZ + 1];
  struct stat st;
} items[ROWS];

static int
listing(int top)
{
  int fd = open(".", O_RDONLY);
  if (fd < 0)
    return -1;
  // KALCHEMY[F13] Filter before counting so paging skips system files.
  struct stat dir;
  if (fstat(fd, &dir) < 0) {
    close(fd);
    return -1;
  }
  struct dirent de;
  int n = 0;
  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    if (!de.inum)
      continue;
    struct item item = {0};
    memmove(item.name, de.name, DIRSIZ);
    if (!strcmp(item.name, ".") ||
        (dir.ino == ROOTINO && !strcmp(item.name, "..")))
      continue;
    if (stat(item.name, &item.st) < 0 || item.st.bundled ||
        item.st.type == T_DEVICE)
      continue;
    if (n >= top && n < top + ROWS)
      items[n - top] = item;
    n++;
  }
  close(fd);
  return n;
}

static void
edit(char *name)
{
  run("/edit", (char *[]){"edit", name, 0}, 0);
}

static void
files(void)
{
  int top = 0, sel = 0;
  char *msg = "";
  for (;;) {
    if (sel < top)
      top = sel;
    if (sel >= top + ROWS)
      top = sel - ROWS + 1;
    int n = listing(top);
    // KALCHEMY[F13] Keep the new-file prompt available in an empty root.
    if (n < 0) {
      chdir("/");
      sel = top = 0;
      msg = "Cannot read directory";
      n = 0;
    }
    if (!n)
      sel = top = 0;
    if (n && sel >= n) {
      sel = n - 1;
      continue;
    }
    title("Files");
    box(3, 3, 22, 78);
    move(4, 6);
    color(TEAL);
    put("Name                     Type                Bytes");
    move(4, 67);
    if (n) {
      number(sel + 1);
      put(" / ");
      number(n);
    } else {
      move(6, 6);
      color(DIM);
      put("No user files yet. Press n to create one.");
    }
    color(TEXT);
    for (int i = 0; i < ROWS && top + i < n; i++) {
      struct item *it = &items[i];
      move(6 + i, 6);
      reverse(top + i == sel);
      field(it->name, DIRSIZ);
      reverse(0);
      move(6 + i, 31);
      put(it->st.type == T_DIR    ? "directory"
          : it->st.type == T_FILE ? "file"
                                  : "device");
      move(6 + i, 51);
      number(it->st.size);
    }
    move(23, 3);
    color(DANGER);
    put(msg);
    hints("Enter open  n new  d delete  Backspace parent  q back");
    flush();
    int k = getkey_timeout(10);
    if (k < 0)
      continue;
    msg = "";
    struct item *it = n ? &items[sel - top] : 0; // KALCHEMY[F13]
    if (k == 'q' || k == ESC)
      break;
    if (k == UP && sel)
      sel--;
    if (k == DOWN && sel + 1 < n)
      sel++;
    if (k == BACKSPACE || (k == ENTER && it && it->st.type == T_DIR)) {
      if (chdir(k == BACKSPACE ? ".." : it->name) == 0)
        sel = top = 0;
      else
        msg = "Cannot open directory";
    } else if (k == ENTER && it && it->st.type == T_FILE) {
      edit(it->name);
    } else if (k == 'n') {
      char name[DIRSIZ + 1];
      // KALCHEMY[F13] Never open a hidden entry through the new-file prompt.
      if (filename(name)) {
        struct stat st;
        if (stat(name, &st) == 0)
          msg = "Name already in use";
        else
          edit(name);
      }
    } else if (k == 'd' && it && strcmp(it->name, "..")) {
      clearline(23); // KALCHEMY[F10] Clear any previous error.
      move(23, 3);
      color(DANGER);
      put("Delete ");
      field(it->name, DIRSIZ);
      put("?  y confirm  any other key cancel");
      flush();
      if (getkey() == 'y' && unlink(it->name) < 0)
        msg = "Cannot delete this entry";
    }
  }
  chdir("/");
}

int
main(int argc, char **argv)
{
  static char *menu[] = {"Task Manager", "Editor", "Files",
                         "Programs",     "System", "Shell"};
  if (tui_start() < 0)
    exit(1);
  int nested = argc && strcmp(argv[0], "dashboard") == 0;
  if (!nested)
    splash();
  chdir("/");
  int sel = 0;
  for (;;) {
    title("ALCHEMY xv6");
    box(4, 3, 20, 33);
    move(6, 6);
    color(TEAL);
    put("Workspace");
    for (int i = 0; i < 6; i++) {
      move(8 + i * 2, 6);
      color(DIM);
      number(i + 1);
      put("  ");
      color(TEXT);
      reverse(i == sel);
      put("  ");
      put(menu[i]);
      put("  ");
      reverse(0);
    }
    systempanel();
    hints(nested ? "Up/Down select  Enter open  1-6 jump  q back"
                 : "Up/Down select  Enter open  1-6 jump");
    flush();
    int k = getkey_timeout(10);
    if (nested && k == 'q')
      break;
    if (k == UP)
      sel = (sel + 5) % 6;
    if (k == DOWN)
      sel = (sel + 1) % 6;
    if (k >= '1' && k <= '6')
      sel = k - '1';
    else if (k != ENTER)
      continue;
    switch (sel) {
    case 0:
      run("/taskman", (char *[]){"taskman", 0}, 0);
      break;
    case 1:
      edit(0);
      break;
    case 2:
      files();
      break;
    case 3:
      launcher();
      break;
    case 4:
      systemview();
      break;
    case 5:
      run("/sh", (char *[]){"sh", 0}, 0);
      break;
    }
  }
  tui_stop();
  exit(0);
}
