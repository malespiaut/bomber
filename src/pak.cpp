#include "general.h"
#include "debug.h"

#undef PAK_RAR
#undef PAK_ACE
#undef PAK_UCL

//#define PAK_RAR
//#define PAK_ACE

#ifdef GCOMP_UCL
#define PAK_UCL
#endif

#ifdef PAK_UCL
#include "pucl.h"
#endif

#ifdef PAK_RAR
#include "rar.h"
#endif

#ifdef PAK_ACE
#include "ace.h"
#endif

BOOL PAKLoadDLL()
{
#ifdef PAK_UCL
	if(!UCLLoadDLL()) return 0;
#endif
#ifdef PAK_RAR
	if(!RARLoadDLL()) return 0;
#endif
#ifdef PAK_ACE
	if(!ACELoadDLL()) return 0;
#endif
	return TRUE;
}

void PAKFreeDLL()
{
#ifdef PAK_UCL
	UCLFreeDLL();
#endif
#ifdef PAK_RAR
	RARFreeDLL();
#endif
#ifdef PAK_ACE
	ACEFreeDLL();
#endif
	return;
}

BOOL PAKGetFile(const char* ArcName,const char* FileName,const char *Password)
{
#ifdef PAK_UCL
	if(UCLGetFile(ArcName,FileName,Password))
		return TRUE;
#endif
#ifdef PAK_RAR
	if(RARGetFile(ArcName,FileName,Password))
		return TRUE;
#endif
#ifdef PAK_ACE
	if(ACEGetFile(ArcName,FileName,Password))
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
#ifdef PAK_RAR
	if(RARGetOneFile(ArcName,FileName,Password))
		return TRUE;
#endif
#ifdef PAK_ACE
	if(ACEGetOneFile(ArcName,FileName,Password))
		return TRUE;
#endif
	return 0;
}

void PAKUnGetFile(const char* FileName)
{
#ifdef PAK_UCL
	UCLUnGetFile(FileName);
#endif
#ifdef PAK_RAR
	RARUnGetFile(FileName);
#endif
#ifdef PAK_ACE
	ACEUnGetFile(FileName);
#endif
	return;
}
