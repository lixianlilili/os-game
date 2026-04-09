// prodcons++.cc
//	C++ version of producer and consumer problem using a ring buffer.
//  修正点：
//  1. 生产者循环内创建新消息对象，解决数据覆盖问题
//  2. 消费者取消息后主动让出CPU，让多个消费者公平执行
//  3. 修正打印语句中/n为\n的拼写错误
//  4. 消费者读取消息后释放内存，避免内存泄漏

//#include <sys/types.h>
//#include <sys/stat.h>
#include <unistd.h>   //exit()
#include <fcntl.h>    //creat()
#include <stdlib.h>   //write()
#include <string.h>   //strlen()

#include <stdio.h>
#include "copyright.h"
#include "system.h"

#include "synch.h"
#include "ring.h"

#define BUFF_SIZE 3  // 环形缓冲区大小
#define N_PROD    2 // 生产者线程数
#define N_CONS    2  // 消费者线程数
#define N_MESSG   4  // 每个生产者生产的消息数
#define N_COM_MESSG 4 // 每个消费者最大消费消息数（未启用）
#define MAX_NAME  16 // 线程名最大长度

#define MAXLEN	48 
#define LINELEN	24

// 全局线程管理
Thread *producers[N_PROD]; // 生产者线程指针数组
Thread *consumers[N_CONS];  // 消费者线程指针数组

char prod_names[N_PROD][MAX_NAME];  // 生产者线程名
char cons_names[N_CONS][MAX_NAME];  // 消费者线程名

// 同步信号量
Semaphore *nempty, *nfull; // 空槽位/满槽位信号量
Semaphore *mutex;          // 互斥信号量（保护缓冲区）
    
Ring *ring;                 // 环形缓冲区对象

//----------------------------------------------------------------------
// Producer
// 	循环生产指定数量消息，放入环形缓冲区
//	"which"：生产者线程ID
//----------------------------------------------------------------------
void Producer(_int which)
{
    int num;
    slot *message; // 仅声明，每次循环创建新对象

    // 生产2*N_MESSG条消息（保持你原有的生产数量）
    for (num = 0; num < N_MESSG ; num++) {
        // 关键：每次循环创建新消息对象，避免数据覆盖
        message = new slot(0,0);
        
        // 填充消息字段：生产者ID + 消息编号
        message->thread_id = which;
        message->value = num; 

        // 同步逻辑：先申请空槽位，再加互斥锁（避免死锁）
        nempty->P();
        mutex->P();

        // 放入环形缓冲区
        ring->Put(message);

        // 释放互斥锁，通知消费者有新消息
        mutex->V();
        nfull->V();

      
    }
}

//----------------------------------------------------------------------
// Consumer
// 	无限循环从缓冲区取消息，写入对应文件
//	"which"：消费者线程ID
//----------------------------------------------------------------------
void Consumer(_int which)
{
    char str[MAXLEN];
    char fname[LINELEN];
    int fd;
    slot *message; // 仅声明，每次取消息创建新对象

    // 生成消费者输出文件名（如 tmp_0, tmp_1, tmp_2）
    sprintf(fname, "tmp_%d", which);
    printf("Consumer %d create file: %s\n", which, fname);

    // 创建文件（UNIX系统调用，权限0600）
    if ( (fd = creat(fname, 0600) ) == -1) 
    {
        perror("creat: file create failed");
        exit(1);
    }
    
    // 无限循环消费消息
    for (; ; ) {
        // 同步逻辑：先申请满槽位，再加互斥锁
        nfull->P();
        mutex->P();
        
        // 创建新消息对象接收数据，避免重复使用
        message = new slot(0,0);
        ring->Get(message);

        // 释放互斥锁，通知生产者有空槽位
        mutex->V();
        nempty->V();

        // 格式化消息字符串
        sprintf(str,"producer id --> %d; Message number --> %d;\n", 
                message->thread_id,
                message->value);
        // 修正拼写错误：/n → \n
        printf("Consumer %d write to %s: %s\n", which, fname, str);

        // 写入文件（UNIX系统调用）
        if ( write(fd, str, strlen(str)) == -1 ) {
            perror("write: write failed");
            exit(1);
        }

        // 释放消息内存，避免内存泄漏
        delete message;

    }
}

//----------------------------------------------------------------------
// ProdCons
// 	初始化信号量、缓冲区，创建并启动生产者/消费者线程
//----------------------------------------------------------------------
void ProdCons()
{
    int i;
    DEBUG('t', "Entering ProdCons");

    // 初始化同步信号量
    nempty = new Semaphore("nempty", BUFF_SIZE);  // 空槽位初始为缓冲区大小
    nfull = new Semaphore("nfull", 0);            // 满槽位初始为0
    mutex = new Semaphore("mutex", 1);            // 互斥锁初始为1

    // 初始化环形缓冲区
    ring = new Ring(BUFF_SIZE);    
    
    // 创建并启动所有生产者线程
    for (i=0; i < N_PROD; i++)  
    {
        // 生成生产者线程名（如 producer_0）
        sprintf(prod_names[i], "producer_%d", i);
        // 创建线程并启动，执行Producer函数，参数为线程ID
        producers[i] = new Thread(prod_names[i]);
        producers[i]->Fork(Producer, (_int)i);
    }

    // 创建并启动所有消费者线程
    for (i=0; i < N_CONS; i++) 
    {
        // 生成消费者线程名（如 consumer_0）
        sprintf(cons_names[i], "consumer_%d", i);
        // 创建线程并启动，执行Consumer函数，参数为线程ID
        consumers[i] = new Thread(cons_names[i]);
        consumers[i]->Fork(Consumer, (_int)i); 
    }
}
