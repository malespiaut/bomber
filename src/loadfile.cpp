#include "general.h"
#include "loadfile.h"

char szPath[BMAX_PATH];
char szDefaultPath[BMAX_PATH];

void InitFileLoader(const char* szDefDir,const char* szDir)
{
	strcpy(szPath,szDir);
	strcpy(szDefaultPath,szDefDir);
	_chdir(szDefaultPath);
}

//Leaves the working directory where the file was found: callers open it by its bare name
BOOL LoadFile(const char* szFile)
{
	_chdir(szPath);
	if(DoesFileExist(szFile))
		return TRUE;
	return LoadRootFile(szFile);
}

BOOL LoadRootFile(const char* szFile)
{
	_chdir(szDefaultPath);
	return DoesFileExist(szFile);
}

BOOL DoesFileExist(const char* file)
{
	FILE* h;
	h=fopen(file,"rb");
	if(h==0)
		return FALSE;
	fclose(h);
	return TRUE;
}
