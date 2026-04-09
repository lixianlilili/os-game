// addrspace.cc 
//	Routines to manage address spaces (executing user programs).
//
//	In order to run a user program, you must:
//
//	1. link with the -N -T 0 option 
//	2. run coff2noff to convert the object file to Nachos format
//		(Nachos object code format is essentially just a simpler
//		version of the UNIX executable object code format)
//	3. load the NOFF file into the Nachos file system
//		(if you haven't implemented the file system yet, you
//		don't need to do this last step)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "addrspace.h"
#include "noff.h"
#include "bitmap.h"

//----------------------------------------------------------------------
// SwapHeader
// 	Do little endian to big endian conversion on the bytes in the 
//	object file header, in case the file was generated on a little
//	endian machine, and we're now running on a big endian machine.
//----------------------------------------------------------------------
//与userprog/addrspace.cc相比，lab7-8/addrspace.cc中的SwapHeader函数没有改变，仍然是用来进行字节序转换的。
//字节序转换是指将数据从一种字节序（如小端序）转换为另一种字节序（如大端序）。在计算机系统中，不同的处理器架构可能使用不同的字节序来存储数据。SwapHeader函数通过调用WordToHost函数，将NOFF文件头中的各个字段进行字节序转换，以确保在不同的处理器架构上都能正确解析NOFF文件头的信息。
static void 
SwapHeader (NoffHeader *noffH)
{
	noffH->noffMagic = WordToHost(noffH->noffMagic);
	noffH->code.size = WordToHost(noffH->code.size);
	noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
	noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
	noffH->initData.size = WordToHost(noffH->initData.size);
	noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
	noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
	noffH->uninitData.size = WordToHost(noffH->uninitData.size);
	noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
	noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
// 	Create an address space to run a user program.
//	Load the program from a file "executable", and set everything
//	up so that we can start executing user instructions.
//
//	Assumes that the object code file is in NOFF format.
//
//	First, set up the translation from program memory to physical 
//	memory.  For now, this is really simple (1:1), since we are
//	only uniprogramming, and we have a single unsegmented page table
//
//	"executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------


//与userprog/addrspace.cc相比，lab7-8/addrspace.cc中的AddrSpace构造函数增加了一个参数executable，用来加载用户程序。同时，lab7-8/addrspace.cc中的AddrSpace构造函数还增加了一个spaceID成员变量，用来标识地址空间的ID，以及一个getSpaceID()方法用来获取地址空间的ID。
AddrSpace::AddrSpace(OpenFile *executable)
{
    bool hasAvailablePid=false;
    for(int i=100;i<MAX_USERPROCESSES;i++){
        if(ThreadMap[i]==false){//找到一个可用的pid
            ThreadMap[i]=true;
            spaceID=i;
            allAddrSpaces[spaceID]=this;
            spaceRefCount[spaceID]=1;  // 新增：初始引用计数为 1

            hasAvailablePid=true;
            break;
        }
    }
    if(!hasAvailablePid){
        printf("Too many processes in Nachos!\n"); 
        return; 
    }
    if(bitmap==NULL){
        bitmap=new BitMap(NumPhysPages);//初始化bitmap
    }
    NoffHeader noffH;
    unsigned int i, size;
    //首先把可执行文件的信息读入noffH结构体中，然后根据noffH中的信息计算出需要的内存大小和页数，最后设置页表项，分配物理页框，并将代码段和数据段读入内存。

    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);//把可执行文件的信息读入
    if ((noffH.noffMagic != NOFFMAGIC) && 
		(WordToHost(noffH.noffMagic) == NOFFMAGIC))
    	SwapHeader(&noffH);//如果是小端机器，转换为大端机器
    ASSERT(noffH.noffMagic == NOFFMAGIC);
//计算需要的内存大小和页数
// how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size 
			+ UserStackSize;	// we need to increase the size
						// to leave room for the stack
                        //增加栈的大小，包括代码段，数据段，未初始化数据段和用户栈
    numPages = divRoundUp(size, PageSize);//计算需要的页数
    size = numPages * PageSize;//计算实际需要的内存大小，为页数乘以页大小
//如果需要的页数超过了物理内存的页数，说明程序太大，无法运行
    ASSERT(numPages <= NumPhysPages);		// check we're not trying
						// to run anything too big --
						// at least until we have
						// virtual memory
                        //检查是否超出内存大小
    DEBUG('a', "Initializing address space, num pages %d, size %d\n", 
					numPages, size);
// first, set up the translation 
//这一段代码是设置页表项，分配物理页框，并将代码段和数据段读入内存的过程。首先，创建一个页表，其中包含numPages个页表项。然后，对于每个页表项，设置虚拟页号为i，物理页号为bitmap->Find()找到的空闲页框，valid位为TRUE，use位为FALSE，dirty位为FALSE，readOnly位为FALSE。最后，根据noffH中的信息，将代码段和数据段读入内存。
    pageTable = new TranslationEntry[numPages];//创建页表，其中包含numPages个页表项
    for (i = 0; i < numPages; i++) {
	pageTable[i].virtualPage = i;
	pageTable[i].physicalPage = bitmap->Find();  //找到空的页框
    ASSERT(pageTable[i].physicalPage!=-1); 
	pageTable[i].valid = TRUE;
	pageTable[i].use = FALSE;
	pageTable[i].dirty = FALSE;
	pageTable[i].readOnly = FALSE;  // if the code segment was entirely on 
					// a separate page, we could set its 
					// pages to be read-only
                    //代码段在一个单独的页上，我们可以将其设置为只读
    }
    
// zero out the entire address space, to zero the unitialized data segment 
// and the stack segment
    //bzero(machine->mainMemory, size);//将内存清零

// then, copy in the code and data segments into memory
    if (noffH.code.size > 0) {
        DEBUG('a', "Initializing code segment, at 0x%x, size %d\n", 
			noffH.code.virtualAddr, noffH.code.size);
        int codeInPhysicalAddr=pageTable[noffH.code.virtualAddr/PageSize].physicalPage*PageSize+noffH.code.virtualAddr%PageSize;
        executable->ReadAt(&(machine->mainMemory[codeInPhysicalAddr]),
			noffH.code.size, noffH.code.inFileAddr);//将代码段读入内存
    }
    if (noffH.initData.size > 0) {
        DEBUG('a', "Initializing data segment, at 0x%x, size %d\n", 
			noffH.initData.virtualAddr, noffH.initData.size);
        int initDataInPhysicalAddr=pageTable[noffH.initData.virtualAddr/PageSize].physicalPage*PageSize+noffH.initData.virtualAddr%PageSize;
        executable->ReadAt(&(machine->mainMemory[initDataInPhysicalAddr]),//将数据段读入内存
			noffH.initData.size, noffH.initData.inFileAddr);
    }
    //创建的id
    printf("The process %d has been created successfully!\n",spaceID);


}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
// 	Dealloate an address space.  Nothing for now!
//----------------------------------------------------------------------

AddrSpace::~AddrSpace()
{
   delete [] pageTable;
}

//----------------------------------------------------------------------
// AddrSpace::InitRegisters
// 	Set the initial values for the user-level register set.
//
// 	We write these directly into the "machine" registers, so
//	that we can immediately jump to user code.  Note that these
//	will be saved/restored into the currentThread->userRegisters
//	when this thread is context switched out.
//----------------------------------------------------------------------

// addrspace.cc
void AddrSpace::InitRegisters()
{
    int i;
    
    // 只清零通用寄存器，不覆盖 PC（Fork 可能已设置）
    for (i = 0; i < NumTotalRegs; i++) {
        if (i != PCReg && i != NextPCReg && i != StackReg) {
            machine->WriteRegister(i, 0);
        }
    }
    
    // 设置栈寄存器
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    
    // PC 和 NextPC 仅在为 0 时设置默认值（Exec 启动）
    // Fork 启动时已由 StartForkedThread 设置
    if (machine->ReadRegister(PCReg) == 0) {
        machine->WriteRegister(PCReg, 0);
        machine->WriteRegister(NextPCReg, 4);
    }
}

//----------------------------------------------------------------------
// AddrSpace::SaveState
// 	On a context switch, save any machine state, specific
//	to this address space, that needs saving.
//
//	For now, nothing!
//----------------------------------------------------------------------

void AddrSpace::SaveState() 
{}

//----------------------------------------------------------------------
// AddrSpace::RestoreState
// 	On a context switch, restore the machine state so that
//	this address space can run.
//
//      For now, tell the machine where to find the page table.
//----------------------------------------------------------------------

void AddrSpace::RestoreState() 
{
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
}
//这一部分代码是AddrSpace类的Print方法和getSpaceID方法。Print方法用于打印地址空间的信息，包括页表的内容。getSpaceID方法用于获取地址空间的ID。
void AddrSpace::Print()
{

    printf("page table dump:  %d pages  in total\n", numPages);  
    printf("=============================\n");  
    printf("\tVirtPage, \tPhysPage\n"); 
    for (int i=0; i < numPages;  i++) { 
        printf("\t %d, \t\t%d\n", pageTable[i].virtualPage, pageTable[i].physicalPage); 
    } 
    printf("============================================\n\n"); 
}

int AddrSpace::getSpaceID(){
    return spaceID;
}