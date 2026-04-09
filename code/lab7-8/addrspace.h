// addrspace.h 
//	Data structures to keep track of executing user programs 
//	(address spaces).
//
//	For now, we don't keep any information about address spaces.
//	The user level CPU state is saved and restored in the thread
//	executing the user program (see thread.h).
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#ifndef ADDRSPACE_H
#define ADDRSPACE_H

#include "copyright.h"
#include "filesys.h"

#define UserStackSize		1024 	// increase this as necessary!
//与userprog/addrspace.h相比，lab7-8/addrspace.h增加了一个spaceID成员变量，用来标识地址空间的ID，以及一个getSpaceID()方法用来获取地址空间的ID。同时，lab7-8/addrspace.h中的AddrSpace类的构造函数也进行了修改，增加了一个参数executable，用来加载用户程序。
// addrspace.h
class AddrSpace {
  public:
    AddrSpace(OpenFile *executable);
    ~AddrSpace();

    void InitRegisters();
    void SaveState();
    void RestoreState();
    void Print();
    int getSpaceID();
    
    // 添加这个方法
    int getNumPages() { return numPages; }
    
  private:
    TranslationEntry *pageTable;
    unsigned int numPages;
    int spaceID;
};

#endif // ADDRSPACE_H
