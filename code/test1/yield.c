#include "syscall.h"

int main()
{
    int j;
    j=Exec("../test/halt.noff");
    Yield();//这一行可以注释然后就改变了输出顺序
    Exit(3);
    /*not reached*/
}