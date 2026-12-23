// KALCHEMY[F12] Small text editor. Cursor positions are zero based.
#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"
#include "user/tui.h"

#define LINES  1000
#define COLS   200
#define LIMIT  (32 * 1024)
#define HEIGHT 19
#define WIDTH  69

static char *line[LINES], *path;
static char data[LIMIT + 1];
static int rows, bytes, row, col, top, left, dirty;
static char *message = "";
static char *too_long = "Line limit is 200 characters";
static char *too_many = "Line count limit is 1000";
static char *too_big = "File limit is 32 KiB";

// Insert a row without moving any of the other strings.
static int
addline(int index, char *text)
{
  if (rows == LINES) {
    message = too_many;
    return -1;
  }
  char *s = malloc(COLS + 1);
  if (!s) {
    message = "Out of memory";
    return -1;
  }
  strcpy(s, text);
  memmove(line + index + 1, line + index, (rows - index) * sizeof(char *));
  line[index] = s;
  rows++;
  return 0;
}

static char *
load(void)
{
  struct stat st;
  int part = 0;
  for (char *s = path; *s; s++) {
    part = *s == '/' ? 0 : part + 1;
    if (part > DIRSIZ)
      return "File names are limited to 14 characters";
  }
  int fd = open(path, O_RDONLY);
  if (fd < 0) {
    if (addline(0, "") < 0)
      return message;
    message = "New file";
    return 0;
  }
  if (fstat(fd, &st) < 0 || st.type != T_FILE) {
    close(fd);
    return "Expected a regular file";
  }
  bytes = read(fd, data, sizeof(data));
  close(fd);
  if (bytes < 0)
    return "Read failed";
  if (bytes > LIMIT || st.size > LIMIT)
    return too_big;
  if (bytes != st.size)
    return "Incomplete read";

  // A final newline creates an empty last row.
  int start = 0;
  for (int i = 0; i <= bytes; i++) {
    if (i == bytes || data[i] == '\n') {
      data[i] = 0;
      if (addline(rows, data + start) < 0)
        return message;
      start = i + 1;
    } else if (data[i] != '\t' && data[i] != '\r' &&
               (data[i] < ' ' || data[i] > '~')) {
      return "Only plain ASCII text can be edited";
    } else if (i - start >= COLS) {
      return too_long;
    }
  }
  return 0;
}

static void
save(void)
{
  int n = 0;
  for (int i = 0; i < rows; i++) {
    if (i)
      data[n++] = '\n';
    int len = strlen(line[i]);
    memmove(data + n, line[i], len);
    n += len;
  }
  int fd = open(path, O_CREATE | O_WRONLY | O_TRUNC);
  if (fd < 0) {
    message = "Cannot open file for writing";
    return;
  }
  int written = write(fd, data, n);
  close(fd);
  if (written != n) {
    dirty = 1;
    message = "Write failed. File may be incomplete";
    return;
  }
  dirty = 0;
  message = "Saved";
}

static void
insert(int key)
{
  char *s = line[row];
  int len = strlen(s);
  if (bytes == LIMIT) {
    message = too_big;
    return;
  }
  if (key == ENTER) {
    if (addline(row + 1, s + col) < 0)
      return;
    s[col] = 0;
    row++;
    col = 0;
  } else {
    if (len == COLS) {
      message = too_long;
      return;
    }
    memmove(s + col + 1, s + col, len - col + 1);
    s[col++] = key;
  }
  bytes++;
  dirty = 1;
}

// Backspace and Delete both remove the byte at a chosen position.
static void
erase(int back)
{
  int r = row, c = col;
  if (back && c)
    c--;
  else if (back && r)
    c = strlen(line[--r]);
  else if (back)
    return;
  int len = strlen(line[r]);
  if (c < len) {
    memmove(line[r] + c, line[r] + c + 1, len - c);
  } else {
    if (r + 1 == rows)
      return;
    if (len + strlen(line[r + 1]) > COLS) {
      message = too_long;
      return;
    }
    strcpy(line[r] + len, line[r + 1]);
    free(line[r + 1]);
    memmove(line + r + 1, line + r + 2, (rows - r - 2) * sizeof(char *));
    rows--;
  }
  row = r;
  col = c;
  bytes--;
  dirty = 1;
}

static void
navigate(int k)
{
  switch (k) {
  case UP:
    row--;
    break;
  case DOWN:
    row++;
    break;
  case PGUP:
    row -= HEIGHT;
    break;
  case PGDN:
    row += HEIGHT;
    break;
  case HOME:
    col = 0;
    break;
  case END:
    col = strlen(line[row]);
    break;
  case LEFT:
    if (col)
      col--;
    else if (row)
      col = strlen(line[--row]);
    break;
  case RIGHT:
    if (col < strlen(line[row]))
      col++;
    else if (row + 1 < rows) {
      row++;
      col = 0;
    }
    break;
  }
  if (row < 0)
    row = 0;
  if (row >= rows)
    row = rows - 1;
  if (col > strlen(line[row]))
    col = strlen(line[row]);
}

static void
draw(void)
{
  if (row < top)
    top = row;
  if (row >= top + HEIGHT)
    top = row - HEIGHT + 1;
  if (col < left)
    left = col;
  if (col >= left + WIDTH)
    left = col - WIDTH + 1;

  title("Editor");
  for (int y = 0; y < HEIGHT && top + y < rows; y++) {
    int i = top + y;
    move(y + 3, 3);
    color(DIM);
    number(i + 1);
    move(y + 3, 8);
    put("│ ");
    color(TEXT);
    if (strlen(line[i]) > left)
      field(line[i] + left, WIDTH);
  }
  move(22, 3);
  color(TEAL);
  field(path, 46);
  if (dirty)
    put(" *");
  move(22, 61);
  number(row + 1);
  put(":");
  number(col + 1);
  move(23, 3);
  color(strcmp(message, "Saved") ? GOLD : OK);
  put(message);
  hints("Ctrl-S save  Ctrl-Q quit  Home/End line  PgUp/PgDn page");
  move(3 + row - top, 10 + col - left);
  cursor(1);
  flush();
}

static void
edit(void)
{
  int warn = 0;
  // KALCHEMY[F12] Drain bursts of typing before the next redraw.
  int k = -1;
  for (;;) {
    if (k < 0) {
      draw();
      k = getkey_timeout(10);
      if (k < 0)
        continue;
    }
    if (k == CTRL_Q) {
      if (!dirty || warn)
        return;
      warn = 1;
      k = -1;
      message = "Unsaved changes. Press Ctrl-Q again to discard";
      continue;
    }
    warn = 0;
    message = "";
    if (k == CTRL_S)
      save();
    else if (k == BACKSPACE || k == DELETE_KEY)
      erase(k == BACKSPACE);
    else if (k == ENTER || (k >= ' ' && k <= '~'))
      insert(k);
    else
      navigate(k);
    k = k == CTRL_S ? -1 : getkey_timeout(0);
  }
}

int
main(int argc, char **argv)
{
  static char name[DIRSIZ + 1];
  if (tui_start() < 0)
    exit(1);
  int failed = 0;
  path = argc > 1 ? argv[1] : 0;
  if (!path) {
    title("Editor");
    hints("Enter open or create  Esc cancel");
    flush();
    if (!filename(name))
      goto done;
    path = name;
  }
  char *error = load();
  if (error) {
    title("Editor");
    move(4, 3);
    color(DANGER);
    put(error);
    hints("Press any key to return");
    flush();
    getkey();
    failed = 1;
  } else {
    edit();
  }
done:
  tui_stop();
  exit(failed);
}
