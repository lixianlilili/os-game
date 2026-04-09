// test/fork.c
#include "syscall.h"

void ChildFunction() {
    // 【修复】所有变量声明放在函数开头
    int fd;
    char *msg;
    int len;
    
    fd = Open("fileTest.txt");
    if (fd == -1) {
        Create("fileTest.txt");
        fd = Open("fileTest.txt");
    }
    
    msg = "Child: Hello from forked thread!\n";
    len = 33;
    Write(msg, len, fd);
    
    Close(fd);
    Exit(0);
}

int main() {
    // 【修复】所有变量声明放在函数开头
    int i;
    int fd;
    char *msg1;
    char *msg2;
    char *msg3;
    
    Create("fileTest.txt");
    
    fd = Open("fileTest.txt");
    
    if (fd == -1) {
        Exit(-1);
    }
    
    msg1 = "Parent: Before Fork\n";
    Write(msg1, 20, fd);
    
    Fork(ChildFunction);
    
    msg2 = "Parent: After Fork\n";
    Write(msg2, 19, fd);
    
    
    Yield();
    
    
    msg3 = "Parent: Exiting\n";
    Write(msg3, 16, fd);
    
    Close(fd);
    
    Exit(0);
}