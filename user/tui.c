// KALCHEMY[F8] Compose a frame, then send it in one write.
#include "kernel/types.h"
#include "user/user.h"
#include "user/tui.h"
#include "kernel/fs.h" // KALCHEMY[F10]

static char frame[12288];
static int used;

static void
byte(char ch)
{
  if (used < sizeof(frame))
    frame[used++] = ch;
}

void
put(char *s)
{
  while (*s)
    byte(*s++);
}

// Clip untrusted file names and text. Never replay embedded escapes.
void
field(char *s, int width)
{
  while (width-- > 0 && *s) {
    byte(*s >= ' ' && *s <= '~' ? *s : ' ');
    s++;
  }
}

void
number(uint64 n)
{
  char digits[20];
  int i = 0;
  do {
    digits[i++] = '0' + n % 10;
  } while ((n /= 10));
  while (i)
    byte(digits[--i]);
}

void
move(int row, int col)
{
  put("\033[");
  number(row);
  byte(';');
  number(col);
  byte('H');
}

void
cursor(int show)
{
  put(show ? "\033[?25h" : "\033[?25l");
}

void
color(int c)
{
  if (c == TEXT)
    put("\033[39m");
  else {
    put("\033[38;5;");
    number(c);
    byte('m');
  }
}

void
reverse(int on)
{
  put(on ? "\033[7m" : "\033[27m");
}

void
clear(void)
{
  used = 0;
  // KALCHEMY[F8] Terminals with synchronized updates paint on flush.
  put("\033[0m\033[?2026h\033[?25l\033[2J\033[H");
}

void
flush(void)
{
  put("\033[?2026l"); // KALCHEMY[F8]
  write(1, frame, used);
  used = 0;
}

int
tui_start(void)
{
  return consmode(RAW | NONBLOCK);
}

void
tui_stop(void)
{
  clear();
  cursor(1);
  flush();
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
    byte('0');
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
  byte(':');
  two(seconds / 60 % 60);
  byte(':');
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
    move(23, 3);
    put("\033[KFile name  ");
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
