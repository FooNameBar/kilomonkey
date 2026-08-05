#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>

struct Settings {
    struct termios og_term;
    int rows;
    int cols;
};

struct Settings S;

void disableRawMode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &S.og_term);
}

void enableRawMode(){
    atexit(disableRawMode);
    struct termios raw = S.og_term;

    tcgetattr(STDIN_FILENO, &raw);
    raw.c_oflag &= ~(OPOST);
    raw.c_iflag &= ~(BRKINT | INPCK | ISTRIP | ICRNL | IXON);
    raw.c_lflag &= ~(ISIG | ICANON | ECHO | IEXTEN);
    raw.c_cflag |= ~(CS8);
    raw.c_cc[VTIME] = 1;
    raw.c_cc[VMIN] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void getRowsCols() {
    struct winsize ws;
    ioctl(STDIN_FILENO, TIOCGWINSZ, &ws);
    S.rows = ws.ws_row;
    S.cols = ws.ws_col;
}

void init() {
    tcgetattr(STDIN_FILENO, &S.og_term);
    getRowsCols();
}

int main(){
    init();
    enableRawMode();
    char *hello = "Hello\n";
    char row_buf[100];
    sprintf(row_buf, "Rows: %d\n", S.rows);
    char col_buf[100];
    sprintf(col_buf, "Cols: %d\n", S.cols);
    int c = 0;
    int nread = 0;
    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[35;99H", 8);
    write(STDOUT_FILENO, hello, strlen(hello));
    write(STDOUT_FILENO, row_buf, strlen(row_buf));
    write(STDOUT_FILENO, col_buf, strlen(col_buf));
    while((nread = read(STDOUT_FILENO, &c, 1)) != -1){
        if (c == 'q') {
            break;
        }
    }
    return 0;
}
