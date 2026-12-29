#include "general.h"
#include "debug.h"

#undef PAK_UCL

#ifdef GCOMP_UCL
#define PAK_UCL
#endif

#ifdef PAK_UCL
#include "pucl.h"
#endif

BOOL PAKLoadDLL()
{
#ifdef PAK_UCL
	if(!UCLLoadDLL()) return 0;
#endif
	return TRUE;
}

void PAKFreeDLL()
{
#ifdef PAK_UCL
	UCLFreeDLL();
#endif
	return;
}

BOOL PAKGetFile(const char* ArcName,const char* FileName,const char *Password)
{
#ifdef PAK_UCL
	if(UCLGetFile(ArcName,FileName,Password))
		return TRUE;
#endif
	return 0;
}

BOOL PAKGetOneFile(const char* ArcName,const char* FileName,const char *Password)
{
#ifdef PAK_UCL
	if(UCLGetOneFile(ArcName,FileName,Password))
		return TRUE;
#endif
	return 0;
}

void PAKUnGetFile(const char* FileName)
{
#ifdef PAK_UCL
	UCLUnGetFile(FileName);
#endif
	return;
}
