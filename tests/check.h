#ifndef _CHECK_H_
#define _CHECK_H_
//A failed check is reported and the program goes on. A crash also fails the test.
static int NbFailed;

#define CHECK(c) {if(!(c)) {printf("%s:%d: failed: %s\n",__FILE__,__LINE__,#c);NbFailed++;}}
#define RUN(test) {printf("%s\n",#test);fflush(stdout);Setup();test();}

static LONG WINAPI OnCrash(EXCEPTION_POINTERS* pInfo)
{
	printf("crash, exception %lx\n",pInfo->ExceptionRecord->ExceptionCode);
	fflush(stdout);
	_exit(2);
	return 0;
}

static void InitChecks(void)
{
	SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
	SetUnhandledExceptionFilter(OnCrash);
}
#endif
