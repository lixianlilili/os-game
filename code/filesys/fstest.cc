// fstest.cc 
//	Simple test routines for the file system.  
//
//	We implement:
//	   Copy -- copy a file from UNIX to Nachos
//	   Print -- cat the contents of a Nachos file 
//	   Perftest -- a stress test for the Nachos file system
//		read and write a really large file in tiny chunks
//		(won't work on baseline system!)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"

#include "utility.h"
#include "filesys.h"
#include "system.h"
#include "thread.h"
#include "disk.h"
#include "stats.h"

#include "directory.h"


#define TransferSize 	10 	// make it small, just to be difficult

//----------------------------------------------------------------------
// Copy
// 	Copy the contents of the UNIX file "from" to the Nachos file "to"
//  ./nachos -cp Unix_file Nachos_file
//----------------------------------------------------------------------

void
Copy(char *from, char *to)
{
    FILE *fp;
    OpenFile* openFile;
    int amountRead, fileLength;
    char *buffer;

// Open UNIX file
    if ((fp = fopen(from, "r")) == NULL) {	 
	printf("Copy: couldn't open input file %s\n", from);
	return;
    }

// Figure out length of UNIX file
    fseek(fp, 0, 2);		
    fileLength = ftell(fp);
    fseek(fp, 0, 0);

// Create a Nachos file of the same length
    DEBUG('f', "Copying file %s, size %d, to file %s\n", from, fileLength, to);
    if (!fileSystem->Create(to, fileLength)) {	 // Create Nachos file
	printf("Copy: couldn't create output file %s\n", to);
	fclose(fp);
	return;
    }
    
    openFile = fileSystem->Open(to);
    ASSERT(openFile != NULL);
    
// Copy the data in TransferSize chunks
    buffer = new char[TransferSize];
    while ((amountRead = fread(buffer, sizeof(char), TransferSize, fp)) > 0)
	openFile->Write(buffer, amountRead);	
    delete [] buffer;

// Close the UNIX and the Nachos files
    delete openFile;
    fclose(fp);
}


//----------------------------------------------------------------------
// Append
// 	Append the contents of the UNIX file "from" to the Nachos file "to".
//        if  "half" is non-zero, start at the middle of file "to" to
//        appending the contents of "from"; Otherwise, do real appneding
//        after the end of file "to".
//
//      If Nachos file "to" does not exist, create the nachos file 
//         "to" with lengh 0, then append the contents of UNIX file 
//         "from" to the end of it.
//----------------------------------------------------------------------

void//from指的是UNIX文件，to指的是Nachos文件，half指的是是否从to文件的中间开始append
Append(char *from, char *to, int half)
{
    FILE *fp;
    OpenFile* openFile;
    int amountRead, fileLength;
    char *buffer;

//  start position for appending
    int start;
//打开UNIX文件
// Open UNIX file
    if ((fp = fopen(from, "r")) == NULL) {	 
	printf("Copy: couldn't open input file %s\n", from);
	return;
    }
//这一段代码的作用是获取UNIX文件的长度，以便后续进行append操作
// Figure out length of UNIX file
    fseek(fp, 0, 2);		
    fileLength = ftell(fp);
    fseek(fp, 0, 0);
//如果UNIX文件的长度为0，则没有内容可以append，直接返回
    if (fileLength == 0) 
    {
	printf("Append: nothing to append from file %s\n", from);
	return;
    }
	 //如果to文件不存在，则创建一个长度为0的to文件，以便后续进行append操作
    if ( (openFile = fileSystem->Open(to)) == NULL)
    {
	// file "to" does not exists, then create one
	if (!fileSystem->Create(to, 0)) 
	{
	    printf("Append: couldn't create the file %s to append\n", to);
	    fclose(fp);
	    return;
	}
	openFile = fileSystem->Open(to);//创建完to文件后再次打开它，以便进行append操作
    }

    ASSERT(openFile != NULL);

    // Expand target file so appending can write past previous EOF
    int oldFileLength = openFile->Length();
    int newFileLength = oldFileLength + fileLength;
    //如果新的文件长度大于旧的文件长度，则需要扩展to文件，以便能够append内容
    if (newFileLength > oldFileLength) {
	char *oldData = NULL;
	if (oldFileLength > 0) {
	    oldData = new char[oldFileLength];
	    openFile->Seek(0);
        //将to文件的内容读到oldData中，以便后续进行append操作
	    int readBack = openFile->Read(oldData, oldFileLength);
	    ASSERT(readBack == oldFileLength);
	}
	delete openFile;
	fileSystem->Remove(to);
	if (!fileSystem->Create(to, newFileLength)) {
	    printf("Append: couldn't resize the file %s for appending\n", to);
	    fclose(fp);
	    delete [] oldData;
	    return;
	}
	openFile = fileSystem->Open(to);
	ASSERT(openFile != NULL);
    //将to文件原有的内容写回到to文件中，以便后续进行append操作
	if (oldFileLength > 0) {
	    int wrote = openFile->Write(oldData, oldFileLength);
	    ASSERT(wrote == oldFileLength);
	}
	delete [] oldData;
    }

    // append from position "start"
    start = oldFileLength;
    if (half) start = oldFileLength / 2;
    //将to文件的指针移动到start位置，以便从start位置开始append内容
    openFile->Seek(start);
    
// Append the data in TransferSize chunks
    buffer = new char[TransferSize];
    while ((amountRead = fread(buffer, sizeof(char), TransferSize, fp)) > 0) 
    {
        int result;
//	printf("start value: %d,  amountRead %d, ", start, amountRead);
//	result = openFile->WriteAt(buffer, amountRead, start);
	result = openFile->Write(buffer, amountRead);
//	printf("result of write: %d\n", result);
	ASSERT(result == amountRead);
//	start += amountRead;
//	ASSERT(start == openFile->Length());
    }
    delete [] buffer;

// Write the inode back to the disk, because we have changed it
// openFile->WriteBack();
//  printf("inodes have been written back\n");
    
// Close the UNIX and the Nachos files
    delete openFile;
    fclose(fp);
}

//----------------------------------------------------------------------
// NAppend
// 	NAppend is the same as Append except that the "from" file is a
//         Nachos file instead of a UNIX file. It appends the contents
//         of Nachos file "from" to the end of Nachos file "to".

//      If Nachos file "to" does not exist, create the nachos file 
//         "to" with lengh 0, then append the contents of UNIX file 
//         "from" to the end of it.
//----------------------------------------------------------------------
//from指的是Nachos文件，to指的是Nachos文件
void
NAppend(char *from, char *to)
{
    OpenFile* openFileFrom;
    OpenFile* openFileTo;
    int amountRead, fileLength;
    char *buffer;

    //  start position for appending
    int start;
    //这里的作用是检查from和to是否是同一个文件，如果是同一个文件，则不进行nappend操作，直接返回
    if (!strncmp(from, to, FileNameMaxLen))
    {
	//  "from" should be the same as "to"
	printf("NAppend: should be different files\n");
	return;
    }
//打开from文件，如果from文件不存在，则无法进行nappend操作，直接返回
    if ( (openFileFrom = fileSystem->Open(from)) == NULL)
    {
	// file "from" does not exits, give up
	printf("NAppend:  file %s does not exist\n", from);
	return;
    }
//获取from文件的长度，如果from文件的长度为0，则没有内容可以append，直接返回
    fileLength = openFileFrom->Length();
    if (fileLength == 0) 
    {
	printf("NAppend: nothing to append from file %s\n", from);
	return;
    }
	 //打开to文件，如果to文件不存在，则创建一个长度为0的to文件，以便后续进行append操作
    if ( (openFileTo = fileSystem->Open(to)) == NULL)
    {
	// file "to" does not exits, then create one
	if (!fileSystem->Create(to, 0)) 
	{
	    printf("Append: couldn't create the file %s to append\n", to);
	    delete openFileFrom;
	    return;
	}
	openFileTo = fileSystem->Open(to);
    }

    ASSERT(openFileTo != NULL);
//这一段代码的作用是获取to文件的长度，以便后续进行append操作，如果新的文件长度大于旧的文件长度，则需要扩展to文件，以便能够append内容
    // Expand target file so appending can write past EOF
    int oldToLength = openFileTo->Length();
    int newToLength = oldToLength + fileLength;
    if (newToLength > oldToLength) {
	char *oldData = NULL;
	if (oldToLength > 0) {
	    oldData = new char[oldToLength];
	    openFileTo->Seek(0);
	    int readBack = openFileTo->Read(oldData, oldToLength);
	    ASSERT(readBack == oldToLength);
	}
	delete openFileTo;
	fileSystem->Remove(to);
	if (!fileSystem->Create(to, newToLength)) {
	    printf("NAppend: couldn't resize the file %s for appending\n", to);
	    delete openFileFrom;
	    delete [] oldData;
	    return;
	}
	openFileTo = fileSystem->Open(to);
	ASSERT(openFileTo != NULL);
	if (oldToLength > 0) {
	    int wrote = openFileTo->Write(oldData, oldToLength);
	    ASSERT(wrote == oldToLength);
	}
	delete [] oldData;
    }

    ASSERT(openFileTo != NULL);
    // append from position "start"
    start = oldToLength;
    openFileTo->Seek(start);
    
// Append the data in TransferSize chunks
    buffer = new char[TransferSize];
    openFileFrom->Seek(0);
    while ( (amountRead = openFileFrom->Read(buffer, TransferSize)) > 0) 
    {
        int result;
//	printf("start value: %d,  amountRead %d, ", start, amountRead);
//	result = openFile->WriteAt(buffer, amountRead, start);
	result = openFileTo->Write(buffer, amountRead);
//	printf("result of write: %d\n", result);
	ASSERT(result == amountRead);
//	start += amountRead;
//	ASSERT(start == openFile->Length());
    }
    delete [] buffer;

// Write the inode back to the disk, because we have changed it
// openFileTo->WriteBack();
// printf("inodes have been written back\n");
    
// Close both Nachos files
    delete openFileTo;
    delete openFileFrom;
}




//----------------------------------------------------------------------
// Print
// 	Print the contents of the Nachos file "name".
//----------------------------------------------------------------------

void
Print(char *name)
{
    OpenFile *openFile;    
    int i, amountRead;
    char *buffer;

    if ((openFile = fileSystem->Open(name)) == NULL) {
	printf("Print: unable to open file %s\n", name);
	return;
    }
    
    buffer = new char[TransferSize];
    while ((amountRead = openFile->Read(buffer, TransferSize)) > 0)
	for (i = 0; i < amountRead; i++)
	    printf("%c", buffer[i]);
    delete [] buffer;

    delete openFile;		// close the Nachos file
    return;
}

//----------------------------------------------------------------------
// PerformanceTest
// 	Stress the Nachos file system by creating a large file, writing
//	it out a bit at a time, reading it back a bit at a time, and then
//	deleting the file.
//
//	Implemented as three separate routines:
//	  FileWrite -- write the file
//	  FileRead -- read the file
//	  PerformanceTest -- overall control, and print out performance #'s
//----------------------------------------------------------------------

#define FileName 	"TestFile"
#define Contents 	"1234567890"
#define ContentSize 	strlen(Contents)
#define FileSize 	((int)(ContentSize * 5000))

static void 
FileWrite()
{
    OpenFile *openFile;    
    int i, numBytes;

    printf("Sequential write of %d byte file, in %d byte chunks\n", 
	FileSize, ContentSize);
    if (!fileSystem->Create(FileName, 0)) {
      printf("Perf test: can't create %s\n", FileName);
      return;
    }
    openFile = fileSystem->Open(FileName);
    if (openFile == NULL) {
	printf("Perf test: unable to open %s\n", FileName);
	return;
    }
    for (i = 0; i < FileSize; i += ContentSize) {
        numBytes = openFile->Write(Contents, ContentSize);
	if (numBytes < 10) {
	    printf("Perf test: unable to write %s\n", FileName);
	    delete openFile;
	    return;
	}
    }
    delete openFile;	// close file
}

static void 
FileRead()
{
    OpenFile *openFile;    
    char *buffer = new char[ContentSize];
    int i, numBytes;

    printf("Sequential read of %d byte file, in %d byte chunks\n", 
	FileSize, ContentSize);

    if ((openFile = fileSystem->Open(FileName)) == NULL) {
	printf("Perf test: unable to open file %s\n", FileName);
	delete [] buffer;
	return;
    }
    for (i = 0; i < FileSize; i += ContentSize) {
        numBytes = openFile->Read(buffer, ContentSize);
	if ((numBytes < 10) || strncmp(buffer, Contents, ContentSize)) {
	    printf("Perf test: unable to read %s\n", FileName);
	    delete openFile;
	    delete [] buffer;
	    return;
	}
    }
    delete [] buffer;
    delete openFile;	// close file
}

void
PerformanceTest()
{
    printf("Starting file system performance test:\n");
    stats->Print();
    FileWrite();
    FileRead();
    if (!fileSystem->Remove(FileName)) {
      printf("Perf test: unable to remove %s\n", FileName);
      return;
    }
    stats->Print();
}

