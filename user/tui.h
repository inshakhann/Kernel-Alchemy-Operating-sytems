// KALCHEMY[F8] 80 by 24, one-based coordinates.
#include "kernel/param.h"

enum { TEXT, GOLD = 178, TEAL = 73, DIM = 244, DANGER = 167, OK = 108 };
enum {
  BACKSPACE = 8,
  ENTER = 13,
  CTRL_Q = 17,
  CTRL_S = 19,
  ESC = 27,
  UP = 256,
  DOWN,
  RIGHT,
  LEFT,
  HOME,
  END,
  DELETE_KEY,
  PGUP,
  PGDN
};

int tui_start(void);
void tui_stop(void);
void clear(void);
void clearline(int); // KALCHEMY[F8]
void move(int, int);
void cursor(int);
void color(int);
void reverse(int);
void put(char *);
void field(char *, int);
void number(uint64);
void box(int, int, int, int);
void title(char *);
void hints(char *);
void flush(void);
int getkey(void);
int getkey_timeout(int);

// KALCHEMY[F10] Read one xv6 file name.
int filename(char *);
