#include "syscall.h"

int main()
{
    int j;
    int x;
    int fd;
    char buf[16];
    int len;
    int n;
    int i;
    char t;

    j = Exec("../test/halt.noff");
    x = Join(j);
    fd = Open("fileTest.txt");

    len = 0;
    n = x;
    if (n == 0) {
        buf[len++] = '0';
    }
    while (n > 0) {
        buf[len++] = '0' + (n % 10);
        n /= 10;
    }
    for (i = 0; i < len/2; i++) {
        t = buf[i];
        buf[i] = buf[len-1-i];
        buf[len-1-i] = t;
    }

    Write(buf, len, fd);
    Exit(3);
    return 0;
}