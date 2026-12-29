#ifndef _CHECK_H_
#define _CHECK_H_
#ifdef _WIN32
#include <windows.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>

//A failed check is reported and the program goes on. A crash also fails the test.
static int NbFailed;
static const char* szOnlyTest; //Given on the command line

#define CHECK(c) {if(!(c)) {printf("%s:%d: failed: %s\n",__FILE__,__LINE__,#c);NbFailed++;}}
#define RUN(test) if((szOnlyTest==NULL)||(strcmp(szOnlyTest,#test)==0)) {printf("%s\n",#test);fflush(stdout);Setup();test();}

#ifdef _WIN32
static LONG WINAPI OnCrash(EXCEPTION_POINTERS* pInfo)
{
	printf("crash, exception %lx\n",pInfo->ExceptionRecord->ExceptionCode);
	fflush(stdout);
	_exit(2);
	return 0;
}
#endif

static void InitChecks(int argc,char** argv)
{
	if(argc>1)
		szOnlyTest=argv[1];
#ifdef _WIN32
	SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
	SetUnhandledExceptionFilter(OnCrash);
#else
	setvbuf(stdout,NULL,_IONBF,0); //A crash loses no text
#endif
}
#endif
