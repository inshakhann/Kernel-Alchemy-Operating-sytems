// KALCHEMY[F11] Process controls, recent CPU activity and kernel events.
#include "kernel/types.h"
#include "kernel/procinfo.h"
#include "user/user.h"
#include "user/tui.h"

static struct procinfo procs[NPROC];
static int count, selected, filter, self, parent;
static char *status = "";

static void
tabs(int tab)
{
  static char *names[] = {"Processes", "Gantt", "Log"};
  title("Task Manager");
  for (int i = 0; i < 3; i++) {
    move(3, 3 + i * 15);
    color(tab == i ? GOLD : DIM);
    put(names[i]);
  }
  color(TEXT);
}

static void
value(int y, int x, uint64 n, int width)
{
  uint64 limit = 1;
  for (int i = 0; i < width; i++)
    limit *= 10;
  move(y, x);
  if (n >= limit)
    put("...");
  else
    number(n);
}

static void
processes(void)
{
  static char *state[] = {"UNUSED",   "USED",    "SLEEPING",
                          "RUNNABLE", "RUNNING", "ZOMBIE"};
  static int colors[] = {DIM, TEXT, DIM, GOLD, OK, DANGER};
  move(5, 3);
  color(TEAL);
  put(
    "PID    PPID   NAME            STATE      PRIO  CPU      MEM KiB   SYSCALLS");
  int first = selected < 15 ? 0 : selected - 14;
  for (int i = first; i < count && i < first + 15; i++) {
    struct procinfo *p = &procs[i];
    int y = 6 + i - first;
    color(TEXT);
    reverse(i == selected);
    value(y, 3, p->pid, 6);
    value(y, 10, p->ppid, 6);
    move(y, 17);
    field(p->name, 15);
    reverse(0);
    color(colors[p->state]);
    move(y, 33);
    put(state[p->state]);
    color(TEXT);
    value(y, 44, p->priority, 2);
    value(y, 50, p->cpu_ticks, 8);
    value(y, 59, p->sz / 1024, 9);
    value(y, 69, (uint)p->syscall_count, 10);
  }
  move(22, 3);
  color(TEAL);
  struct procinfo *p = &procs[selected];
  // KALCHEMY[F14] Show the effective queue, including temporary boosts.
  static char *queues[] = {"High", "Medium", "Low"};
  put(queues[PRIO_QUEUE(p->priority)]);
  put("   Base ");
  number(p->base_priority);
  put("  Wait ");
  number(p->wait_ticks);
  put("  Switches ");
  number(p->ctx_switches);
  move(22, 52);
  put(status);
  hints("Tab switch  Up/Down select  k kill  +/- raise/lower priority  q back");
}

static void
control(int key)
{
  struct procinfo *p = &procs[selected];
  if (key == UP && selected)
    selected--;
  if (key == DOWN && selected + 1 < count)
    selected++;
  if (key == 'k') {
    if (p->pid <= 1 || p->pid == self || p->pid == parent)
      status = "Protected process";
    else
      status = kill(p->pid) < 0 ? "Kill failed" : "Kill requested";
  }
  if (key == '+' || key == '-') {
    int prio = p->base_priority + (key == '+' ? -1 : 1);
    status =
      setpriority(p->pid, prio) < 0 ? "Priority limit" : "Priority updated";
  }
}

// KALCHEMY[F11] Rank by recent samples, including recently exited tasks.
#define WINDOW 60
static struct sample samples[SAMPLE_CAP];
static struct {
  int pid, active;
} ranks[SAMPLE_CAP];

static void
gantt(void)
{
  static char *blocks[] = {"█", "▓", "▒", "░", "▇", "▅", "▃", "▁"};
  struct meminfo m;
  int n = getsched(samples, SAMPLE_CAP);
  uint now = uptime();
  int rows = 0;
  for (int i = 0; i < n; i++) {
    struct sample *s = &samples[i];
    if (!s->pid || now - s->tick >= WINDOW)
      continue;
    int j = 0;
    while (j < rows && ranks[j].pid != s->pid)
      j++;
    if (j == rows) {
      ranks[j].pid = s->pid;
      ranks[j].active = 0;
      rows++;
    }
    ranks[j].active++;
  }

  move(5, 3);
  color(DIM);
  put("PID    NAME");
  move(5, 19);
  put("-59       -49       -39       -29       -19       -9     now");
  move(6, 19);
  for (int i = 0; i < 6; i++)
    put("┬─────────");
  for (int y = 0; y < rows && y < 10; y++) {
    int best = 0;
    for (int i = 1; i < rows; i++)
      if (ranks[i].active > ranks[best].active)
        best = i;
    int pid = ranks[best].pid;
    ranks[best].active = -1;
    color(TEXT);
    value(7 + y, 3, pid, 6);
    move(7 + y, 10);
    char *name = "exited";
    for (int i = 0; i < count; i++)
      if (procs[i].pid == pid)
        name = procs[i].name;
    field(name, 8);
    int cpu[WINDOW] = {0};
    for (int i = 0; i < n; i++) {
      uint age = now - samples[i].tick;
      if (samples[i].pid == pid && age < WINDOW)
        cpu[WINDOW - 1 - age] = samples[i].cpu + 1;
    }
    move(7 + y, 19);
    color(TEAL);
    for (int i = 0; i < WINDOW; i++)
      put(cpu[i] ? blocks[cpu[i] - 1] : " ");
  }
  move(19, 3);
  color(TEAL);
  if (meminfo(&m) == 0)
    for (int i = 0; i < m.cpus && i < NCPU; i++) {
      put(blocks[i]);
      put(" CPU ");
      number(i);
      put("  ");
    }
  move(21, 3);
  color(DIM);
  put("Last 60 ticks    One column per tick    Newest at right    t=");
  number(now);
  hints("Tab switch  q back");
}

// KALCHEMY[F11] Filter before choosing the last 18 records.
static void
logs(void)
{
  static struct logentry events[LOG_CAP];
  static char *names[] = {"all", "lifecycle", "trace"};
  int n = dmesg(events, LOG_CAP);
  move(3, 56);
  color(TEAL);
  put("Filter  ");
  put(names[filter]);
  int first = n, shown = 0;
  while (first > 0 && shown < 18) {
    struct logentry e = events[--first];
    if (!filter || (filter == 1 && e.kind == KLOG_LIFE) ||
        (filter == 2 && e.kind == LOG_TRACE))
      events[n - 1 - shown++] = e;
  }
  for (int i = 0; i < shown; i++) {
    struct logentry *e = &events[n - shown + i];
    move(5 + i, 3);
    color(DIM);
    put("[t=");
    number(e->tick);
    put("] ");
    color(TEXT);
    field(e->text, 61);
  }
  if (!shown) {
    move(6, 3);
    color(DIM);
    put("No events here yet. Try lifetest or tracetest in Programs.");
  }
  hints("Tab switch  f filter  q back");
}

int
main(void)
{
  if (tui_start() < 0)
    exit(1);
  self = getpid();
  int tab = 0;
  for (;;) {
    int pid = procs[selected].pid;
    count = getprocinfo(procs, NPROC);
    if (count <= 0)
      break;
    if (selected >= count)
      selected = count - 1;
    for (int i = 0; i < count; i++) {
      if (procs[i].pid == pid)
        selected = i;
      if (procs[i].pid == self)
        parent = procs[i].ppid;
    }
    tabs(tab);
    if (tab == 0)
      processes();
    if (tab == 1)
      gantt();
    if (tab == 2)
      logs();
    flush();
    int key = getkey_timeout(10);
    if (key == 'q' || key == ESC)
      break;
    status = "";
    if (key == '\t')
      tab = (tab + 1) % 3;
    else if (tab == 0)
      control(key);
    else if (tab == 2 && key == 'f')
      filter = (filter + 1) % 3;
  }
  tui_stop();
  exit(count <= 0);
}
