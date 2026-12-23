// KALCHEMY[F8] Compose a frame, then send it in one write.
#include "kernel/types.h"
#include "user/user.h"
#include "user/tui.h"
#include "kernel/fs.h" // KALCHEMY[F10]

// KALCHEMY[F8] Keep both screens off the one-page user stack.
#define ROWS 24
#define COLS 80

struct cell {
  char glyph[4]; // ASCII or a single-column UTF-8 box or block.
  uchar fg, inverse;
};

static struct cell screen[ROWS][COLS], shown[ROWS][COLS];
static int row, col, fg, inverse, visible;
static int entering, oldrow, oldcol, oldvisible;
static char frame[12288];
static int used;

void
move(int y, int x)
{
  row = y - 1;
  col = x - 1;
}

void
cursor(int show)
{
  visible = show;
}

void
color(int c)
{
  fg = c;
}

void
reverse(int on)
{
  inverse = on;
}

// Drawing changes memory only. Keep the last column free of wrap.
void
put(char *s)
{
  while (*s && row >= 0 && row < ROWS && col >= 0 && col < COLS - 1) {
    struct cell *c = &screen[row][col++];
    *c = (struct cell){.fg = fg, .inverse = inverse};
    c->glyph[0] = *s++;
    for (int i = 1; i < 3 && (*s & 0xc0) == 0x80; i++)
      c->glyph[i] = *s++;
  }
}

void
field(char *s, int width)
{
  while (width-- > 0 && *s) {
    char ch[] = {*s >= ' ' && *s <= '~' ? *s : ' ', 0};
    put(ch);
    s++;
  }
}

static char *
decimal(uint64 n)
{
  static char digits[21];
  char *p = digits + 20;
  do {
    *--p = '0' + n % 10;
  } while ((n /= 10));
  return p;
}

void
number(uint64 n)
{
  put(decimal(n));
}

void
clear(void)
{
  memset(screen, 0, sizeof(screen));
  row = col = fg = inverse = visible = 0;
}

void
clearline(int y)
{
  if (y >= 1 && y <= ROWS)
    memset(screen[y - 1], 0, sizeof(screen[0]));
}

static void
emit(char *s)
{
  while (*s && used < sizeof(frame))
    frame[used++] = *s++;
}

static void
position(int y, int x)
{
  emit("\033[");
  emit(decimal(y + 1));
  emit(";");
  emit(decimal(x + 1));
  emit("H");
}

// KALCHEMY[F8] Overwrite changed runs in place, including erased text.
void
flush(void)
{
  used = 0;
  emit("\033[?2026h");
  int start = used;
  if (entering)
    emit("\033[?1049h\033[?7l\033[0m\033[?25l");

  int ink = TEXT, rev = 0;
  for (int y = 0; y < ROWS; y++) {
    if (!memcmp(screen[y], shown[y], sizeof(screen[y])))
      continue;
    int next = -1;
    for (int x = 0; x < COLS - 1; x++) {
      struct cell *c = &screen[y][x];
      if (!memcmp(c, &shown[y][x], sizeof(*c)))
        continue;
      if (x != next)
        position(y, x);
      if (ink != c->fg) {
        ink = c->fg;
        if (ink == TEXT)
          emit("\033[39m");
        else {
          emit("\033[38;5;");
          emit(decimal(ink));
          emit("m");
        }
      }
      if (rev != c->inverse) {
        rev = c->inverse;
        emit(rev ? "\033[7m" : "\033[27m");
      }
      emit(c->glyph[0] ? c->glyph : " ");
      shown[y][x] = *c;
      next = x + 1;
    }
  }
  if (ink || rev)
    emit("\033[0m");
  if (visible &&
      (used != start || !oldvisible || row != oldrow || col != oldcol))
    position(row, col);
  if (visible != oldvisible)
    emit(visible ? "\033[?25h" : "\033[?25l");
  if (used == start)
    return;
  emit("\033[?2026l");
  write(1, frame, used);
  entering = 0;
  oldvisible = visible;
  oldrow = row;
  oldcol = col;
}

int
tui_start(void)
{
  if (consmode(RAW | NONBLOCK) < 0)
    return -1;
  memset(shown, 0, sizeof(shown));
  entering = 1;
  oldvisible = 0;
  return 0;
}

void
tui_stop(void)
{
  // KALCHEMY[F8] Restore the shell's screen, wrapping and cursor.
  static char restore[] = "\033[0m\033[?7h\033[?1049l\033[?25h";
  if (!entering)
    write(1, restore, sizeof(restore) - 1);
  consmode(0);
}

void
box(int top, int left, int bottom, int right)
{
  color(DIM);
  for (int y = top; y <= bottom; y++) {
    move(y, left);
    if (y == top || y == bottom) {
      put(y == top ? "┌" : "└");
      for (int x = left + 1; x < right; x++)
        put("─");
      put(y == top ? "┐" : "┘");
    } else {
      put("│");
      move(y, right);
      put("│");
    }
  }
  color(TEXT);
}

static void
two(int n)
{
  if (n < 10)
    put("0");
  number(n);
}

void
title(char *name)
{
  uint seconds = (uint)uptime() / 10;
  clear();
  move(1, 3);
  color(GOLD);
  put(name);
  color(DIM);
  move(1, 64);
  put("up  ");
  two(seconds / 3600);
  put(":");
  two(seconds / 60 % 60);
  put(":");
  two(seconds % 60);
  color(TEXT);
}

void
hints(char *s)
{
  move(24, 3);
  color(DIM);
  put(s);
  color(TEXT);
}

// A lone Escape must not block the next refresh.
static int
readbyte(int ticks)
{
  uchar c;
  for (;;) {
    int n = read(0, &c, 1);
    if (n == 1)
      return c;
    if (n < 0 || ticks == 0)
      return -1;
    pause(1);
    if (ticks > 0)
      ticks--;
  }
}

int
getkey_timeout(int ticks)
{
  int c = readbyte(ticks);
  if (c == 127)
    return BACKSPACE;
  if (c == '\n')
    return ENTER;
  if (c != ESC)
    return c;
  c = readbyte(1);
  if (c != '[' && c != 'O')
    return ESC;
  c = readbyte(1);
  if (c >= 'A' && c <= 'D')
    return UP + c - 'A';
  if (c == 'H' || c == 'F')
    return c == 'H' ? HOME : END;
  if (c >= '1' && c <= '8' && readbyte(1) == '~') {
    int keys[] = {HOME, ESC, DELETE_KEY, END, PGUP, PGDN, HOME, END};
    return keys[c - '1'];
  }
  return ESC;
}

int
getkey(void)
{
  return getkey_timeout(-1);
}

// KALCHEMY[F10] Show the name without letting it overlap the hints.
int
filename(char *name)
{
  int n = 0, full = 0;
  for (;;) {
    clearline(23); // KALCHEMY[F10] Erase the old prompt in memory.
    move(23, 3);
    color(TEXT);
    put("File name  ");
    if (full) {
      move(23, 32);
      color(DANGER);
      put("Name limit is 14 characters");
      color(TEXT);
      move(23, 14);
    }
    name[n] = 0;
    put(name);
    cursor(1);
    flush();
    int key = getkey();
    if (key == ESC || key == CTRL_Q)
      return 0;
    if (key == ENTER && !full && n && strcmp(name, ".") && strcmp(name, ".."))
      return 1;
    if (key == BACKSPACE && n)
      n--;
    full = key >= 33 && key <= 126 && key != '/' && n == DIRSIZ;
    if (key >= 33 && key <= 126 && key != '/' && n < DIRSIZ)
      name[n++] = key;
  }
}
