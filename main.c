/*** includes ***/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

/*** Error ***/
void panic(char *msg) {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);
  perror(msg);
  exit(1);
}

/*** Global ***/
struct Settings {
  struct termios og_term;
  size_t rows;
  size_t cols;
};

struct Settings S;

/*** Terminal Settings ***/
void disableRawMode() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &S.og_term)) {
    panic("Error: disableRawMode: tcsetattr");
  }
}

void enableRawMode() {
  atexit(disableRawMode);
  struct termios raw = S.og_term;

  if (tcgetattr(STDIN_FILENO, &raw)) {
    panic("Error: enableRawMode: tcgetattr");
  }
  raw.c_oflag &= ~(OPOST);
  raw.c_iflag &= ~(BRKINT | INPCK | ISTRIP | ICRNL | IXON);
  raw.c_lflag &= ~(ISIG | ICANON | ECHO | IEXTEN);
  raw.c_cflag |= ~(CS8);
  raw.c_cc[VTIME] = 1;
  raw.c_cc[VMIN] = 0;
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw)) {
    panic("Error: tcsetattr");
  }
}

/*** Init ***/
void getRowsCols() {
  struct winsize ws;
  if (ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) == 0) {
    S.rows = ws.ws_row;
    S.cols = ws.ws_col;
    return;
  }

  // TODO: calculate row col manually by moving cursor 999;999
  // and getting its position
}

void init() {
  if (tcgetattr(STDIN_FILENO, &S.og_term)) {
    panic("Error: init: tcgetattr");
  }
  enableRawMode();
  getRowsCols();
}

/*** Draw ***/
typedef struct oBuf {
  char *buf;
  size_t len;
} obuf_t;

void obAppend(obuf_t *ob, char *s, size_t len) {
  size_t new_len = ob->len + len;
  if (new_len > S.cols) {
    new_len = S.cols;
  }

  char *temp;
  if (ob->len == 0) {
    temp = malloc(sizeof(char) * new_len);
  } else {
    temp = realloc(ob->buf, sizeof(char) * new_len);
  }
  if (temp == NULL) {
    panic("Error: obAppend: allocation failed");
  }

  strncat(temp, s, new_len - ob->len);

  ob->buf = temp;
  ob->len = new_len;
}

void draw() {
  obuf_t ob = {NULL, 0};

  obAppend(&ob, "\x1b[2J", 4);
  obAppend(&ob, "\x1b[35;99H", 8);
  obAppend(&ob, "Hello\r\n", 7);
  obAppend(&ob, "\x1b[36;99H", 8);
  char temp2[20];
  sprintf(temp2, "Cols: %zu\n", S.cols);
  obAppend(&ob, temp2, strlen(temp2));
  obAppend(&ob, "\x1b[37;99H", 8);
  char temp[20];
  sprintf(temp, "Rows: %zu\n", S.rows);
  obAppend(&ob, temp, strlen(temp));
  obAppend(&ob, "\x1b[38;99H", 8);
  write(STDOUT_FILENO, ob.buf, ob.len);
}

/*** Main ***/
int main() {
  init();
  int c = 0;
  int nread = 0;
  draw();
  while ((nread = read(STDIN_FILENO, &c, 1)) != -1) {
    nread = read(STDIN_FILENO, &c, 1);
    if (c == 'q') {
      break;
    }
  }
  return 0;
}
