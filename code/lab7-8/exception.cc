// exception.cc 
//	Entry point into the Nachos kernel from user programs.
//	There are two kinds of things that can cause control to
//	transfer back to here from user code:
//
//	syscall -- The user code explicitly requests to call a procedure
//	in the Nachos kernel.  Right now, the only function we support is
//	"Halt".
//
//	exceptions -- The user code does something that the CPU can't handle.
//	For instance, accessing memory that doesn't exist, arithmetic errors,
//	etc.  
//
//	Interrupts (which can also cause control to transfer from user
//	code into the Nachos kernel) are handled elsewhere.
//
// For now, this only handles the Halt() system call.
// Everything else core dumps.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "syscall.h"
#include "openfile.h"
//与userprog/exception.cc相比，lab7-8/exception.cc中的ExceptionHandler函数增加了对Exec、Join、Exit、Yield、Create和Open系统调用的处理。同时，lab7-8/exception.cc中的ExceptionHandler函数还增加了一个AdvancePC函数，用来在处理完系统调用后将程序计数器（PC）和下一条指令的程序计数器（NextPC）都加4，以便继续执行用户程序的下一条指令。
extern void StartProcess(int spaceId);
//为什么是加四呢？因为在MIPS架构中，每条指令占用4个字节，所以每次执行完一条指令后，程序计数器（PC）需要加4才能指向下一条指令的地址。同样地，下一条指令的程序计数器（NextPC）也需要加4，以便正确地指向下一条指令的地址。这样做可以确保用户程序在执行系统调用后能够继续正常执行下一条指令，而不会重复执行系统调用或者跳过某些指令。
void  AdvancePC() { 
    machine->WriteRegister(PCReg, machine->ReadRegister(PCReg) + 4); 
    machine->WriteRegister(NextPCReg, machine->ReadRegister(NextPCReg) + 4); 
} 


//----------------------------------------------------------------------
// ExceptionHandler
// 	Entry point into the Nachos kernel.  Called when a user program
//	is executing, and either does a syscall, or generates an addressing
//	or arithmetic exception.
//
// 	For system calls, the following is the calling convention:
//
// 	system call code -- r2
//		arg1 -- r4
//		arg2 -- r5
//		arg3 -- r6
//		arg4 -- r7
//
//	The result of the system call, if any, must be put back into r2. 
//
// And don't forget to increment the pc before returning. (Or else you'll
// loop making the same system call forever!
//
//	"which" is the kind of exception.  The list of possible exceptions 
//	are in machine.h.
//----------------------------------------------------------------------
// 在此处完成系统调用，$4-$7（4到7号寄存器）传递函数的前四个参数给子程序，参数多于4个时，其余的利用堆栈进行传递

// exception.cc
// 用于启动 Fork 创建的子线程，跳转到用户传入的函数地址执行
// exception.cc
void StartForkedThread(int spaceId)
{
    Thread* current = currentThread;
    
    if (current->space != NULL) {
        current->space->RestoreState();
        
        int funcAddr = current->getForkFuncAddr();
        
        if (funcAddr != -1) {
            machine->WriteRegister(PCReg, funcAddr);
            machine->WriteRegister(NextPCReg, funcAddr + 4);
            
            // 使用 getter 方法
            machine->WriteRegister(StackReg, 
                current->space->getNumPages() * PageSize - 16);
            
            machine->Run();
        }
    }
}


void
ExceptionHandler(ExceptionType which)
{
    int type = machine->ReadRegister(2);//这里读取系统调用号，判断是哪个系统调用

    if ((which == SyscallException)) {
        switch(type){
            case SC_Halt:{//如果是Halt系统调用，打印信息并调用interrupt->Halt()来关闭Nachos系统。
                DEBUG('a', "Shutdown, initiated by user program.\n");
                printf("%s Execute system call of Halt()\n",currentThread->getName());//打印执行Halt系统调用的线程的信息
   	            interrupt->Halt();
                break;
            }
            case SC_Exec:{
                printf("%s %d Execute system call of Exec()\n",currentThread->getName(),currentThread->UserProgramID);
                char filename[50]; //用来存储从用户程序传递过来的文件名参数
                int addr=machine->ReadRegister(4);//从寄存器4中读取文件名参数的地址
                int i=0;
                do{
                    machine->ReadMem(addr+i,1,(int*)&filename[i]);
                }while(filename[i++]!='\0');//读出文件名
                printf("Exec(%s):\n",filename);
                OpenFile *executable = fileSystem->Open(filename);//打开可执行文件
                if(executable==NULL){
                    printf("Unable to open file %s\n",filename);
                    return;
                }
                AddrSpace* space=new AddrSpace(executable);//创建地址空间
                delete executable;//关闭文件
                char* forkedThreadName=filename;
                Thread* thread=new Thread(forkedThreadName);//创建线程
                thread->Fork(StartProcess,space->getSpaceID());//开始执行线程
                thread->space=space;//将地址空间与线程关联起来
                thread->UserProgramID=space->getSpaceID();//将地址空间的ID作为线程的用户程序ID
                printf("%s %d Exec %s %d\n",currentThread->getName(),currentThread->UserProgramID,thread->getName(),thread->UserProgramID);
                space->Print();
                machine->WriteRegister(2,space->getSpaceID());
                AdvancePC();
                break;
            }
            case SC_Join:{
                printf("%s %d Execute system call of Join()\n",currentThread->getName(),currentThread->UserProgramID);
                int SpaceID=machine->ReadRegister(4);//读取子进程的ID
                currentThread->Join(SpaceID);//等待子进程结束
                machine->WriteRegister(2,currentThread->waitProcessExitCode);//返回子进程的返回值
                AdvancePC();
                break;
            }
            // exception.cc - SC_Exit case
case SC_Exit:{
    printf("%s %d Execute system call of Exit()\n", 
           currentThread->getName(), currentThread->UserProgramID);
    int status = machine->ReadRegister(4);
    printf("%s %d Exit() with %d\n", 
           currentThread->getName(), currentThread->UserProgramID, status);
    currentThread->setExitStatus(status);
    
    if(status == 99){
        List *terminatedList = scheduler->getTerminatedList();
        scheduler->emptyList(terminatedList);
    }
    
    // 【修复】只有最后一个使用该 space 的线程才删除它
    spaceRefCount[currentThread->UserProgramID]--;  // 新增：引用计数 -1
    printf("%s %d Delete space %d\n", 
           currentThread->getName(), currentThread->UserProgramID, 
           spaceRefCount[currentThread->UserProgramID]);
    if(spaceRefCount[currentThread->UserProgramID] <= 0){
        delete currentThread->space;
        currentThread->space = NULL;
    }
    
    currentThread->Finish();
    AdvancePC();
    break;
}
            case SC_Yield:{
                printf("%s %d Execute system call of Yield()\n",currentThread->getName(),currentThread->UserProgramID);
                currentThread->Yield();
                AdvancePC();
                break;
            }
            case SC_Create:{
                int base=machine->ReadRegister(4);
                int value;
                int count=0;
                char *FileName=new char[128];
                do{
                    machine->ReadMem(base+count,1,&value);
                    FileName[count]=(char)value;
                    count++;
                }while((char)value!='\0'&&count<128);
                int fileDescriptor=OpenForWrite(FileName);
                if(fileDescriptor==-1){
                    printf("create file %s failed!\n",FileName);
                }
                else{
                    printf("create %s succeed!,the file is %d\n",FileName,fileDescriptor);
                }
                Close(fileDescriptor);
                AdvancePC();
                break;
            }
            case SC_Open:{
                int base=machine->ReadRegister(4);
                int value;
                int count=0;
                char *FileName=new char[128];
                do{
                    machine->ReadMem(base+count,1,&value);
                    FileName[count]=(char)value;
                    count++;
                }while((char)value!='\0'&&count<128);
                int fileDescriptor=OpenForReadWrite(FileName,FALSE);
                if(fileDescriptor==-1){
                    printf("Open file %s failed!\n",FileName);
                }
                else{
                    printf("Open file %s succeed!, the file id is %d\n",FileName,fileDescriptor); 
                }
                machine->WriteRegister(2,fileDescriptor);
                AdvancePC();
                break;
            }
            case SC_Write:{
                int base=machine->ReadRegister(4);
                int size=machine->ReadRegister(5);
                int fileId=machine->ReadRegister(6);
                int value;
                int count=0;
                OpenFile *openfile=new OpenFile(fileId);
                ASSERT(openfile != NULL);
                char *buffer=new char[128];
                do{
                    machine->ReadMem(base+count,1,&value);
                    buffer[count]=(char)value;
                    count++;
                }while((char)value!='\0'&&count<size);
                buffer[size]='\0';
                int WritePostion;
                if (fileId==1){
                    WritePostion=0;
                }
                else{
                    WritePostion=openfile->Length();
                }
                int writtenBytes=openfile->WriteAt(buffer,size,WritePostion);
                if(writtenBytes==0){
                    printf("write file failed!\n");
                }
                else{
                    printf("\"%s\" has wrote in file %d succeed!\n",buffer,fileId);
                }
                AdvancePC();
                break;
            }
            case SC_Read:{
                int base=machine->ReadRegister(4);
                int size=machine->ReadRegister(5);
                int fileId=machine->ReadRegister(6);
                OpenFile *openfile=new OpenFile(fileId);
                char buffer[size];
                int readnum=0;
                readnum=openfile->Read(buffer,size);
                for(int i = 0;i < size; i++){
                    if(!machine->WriteMem(base,1,buffer[i])) 
                        printf("This is something wrong.\n"); 
                }
                buffer[size]='\0';
                printf("read succeed!The content is \"%s\",the length is %d\n",buffer,size);
                machine->WriteRegister(2,readnum);
                AdvancePC();
                break;
            }
            case SC_Close:{
                int fileId=machine->ReadRegister(4);
                Close(fileId);
                printf("File %d closed succeed!\n",fileId);
                AdvancePC();
                break;
            }
            // exception.cc - ExceptionHandler 函数中
case SC_Fork: {
    printf("%s %d Execute system call of Fork()\n", 
           currentThread->getName(), currentThread->UserProgramID);
    
    int funcAddr = machine->ReadRegister(4);
    printf("Fork: function address = 0x%x\n", funcAddr);
    
    if (funcAddr < 0 || currentThread->space == NULL) {
        printf("Fork: invalid function address or no address space\n");
        machine->WriteRegister(2, -1);
        AdvancePC();
        break;
    }
    
    // 使用 getter 方法访问 numPages
    int maxAddr = currentThread->space->getNumPages() * PageSize;
    if (funcAddr >= maxAddr) {
        printf("Fork: function address 0x%x out of range (max 0x%x)\n", 
               funcAddr, maxAddr);
        machine->WriteRegister(2, -1);
        AdvancePC();
        break;
    }
    
    // 3. 创建新线程
    char* threadName = new char[32];
    sprintf(threadName, "Forked-%d", currentThread->UserProgramID);
    Thread* newThread = new Thread(threadName);
    
    // 4. 关键：共享当前线程的地址空间
    newThread->space = currentThread->space;
    newThread->UserProgramID = currentThread->UserProgramID;
    newThread->setForkFuncAddr(funcAddr);
     spaceRefCount[currentThread->UserProgramID]++;  // 新增：引用计数 +1

    // 5. 启动新线程
    newThread->Fork(StartForkedThread, newThread->space->getSpaceID());
    
    printf("%s Forked new thread %s to run at 0x%x\n", 
           currentThread->getName(), newThread->getName(), funcAddr);
    
    // 6. 返回 0 表示成功
    machine->WriteRegister(2, 0);
    
    // 7. 更新 PC，防止无限循环调用 Fork
    AdvancePC();
    break;
}
        }
    } else {
	printf("Unexpected user mode exception %d %d\n", which, type);
	ASSERT(FALSE);
    }
}
