#include <stdio.h>
#include <unistd.h>
#include <termios.h>

void enableRawMode(){
    struct termios test;
    tcgetattr(STDIN_FILENO, &test);
    test.c_lflag &= ~(ECHO | ICANON | ISIG | IEXTEN);
    test.c_iflag &= ~(ISTRIP | BRKINT | ICRNL | IXON);
    test.c_oflag &= ~(OPOST);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &test);
}

int main(){
    enableRawMode();
    int c = 0;
    int nread = 0;
    while((nread = read(STDOUT_FILENO, &c, 1)) != -1){
        if (c == 'q') {
            break;
        }
        printf("%d\n", c);
    }
    return 0;
}
