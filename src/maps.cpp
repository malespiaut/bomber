#include "general.h"
#include "maps.h"
#include "loadfile.h"
HANDLE hFindMap=0;
char Map[MAX_MAPS][BMAX_PATH];
int MapCount;
char szMapDir[MAX_PATH];

void GetMapName(int c,char* szMapName)
{
	if(c<MapCount)
		strcpy(szMapName,Map[c]);
	return;
}

int EnumMaps(const char* szMD)
{
	MapCount=0;
	strcpy(szMapDir,szMD);
	if(FindFirstMap(szMapDir,Map[0]))
	{
		MapCount++;
		while((MapCount<MAX_MAPS-1)&&FindNextMap(Map[MapCount++]));
		MapCount--;
	}
	FindMapClose();
	return MapCount;
}

int GetMapCount()
{
	return MapCount;
}

BOOL DoesMapExist(const char* szMap)
{
	if(strlen(szMap)==0) return TRUE;
	for(int c=0;c<MapCount;c++)
		if(strcmp(Map[c],szMap)==0)
			return TRUE;
	return 0;
}

//A folder that contains BMap.txt
static BOOL IsMapDir(const WIN32_FIND_DATA* pwfd)
{
	if(((pwfd->dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==0)||(pwfd->cFileName[0]=='.'))
		return FALSE;
	char sd[BMAX_PATH];
	if(strlen(pwfd->cFileName)+strlen("Maps\\\\BMap.txt")>=BMAX_PATH)
		return FALSE;
	sprintf(sd,"Maps\\%s\\BMap.txt",pwfd->cFileName);
	return DoesFileExist(sd);
}

BOOL FindFirstMap(const char* szDir,char* szFirstMapDir)
{
	WIN32_FIND_DATA wfd;
	char szSearchDir[MAX_PATH+8]; //Room for the pattern

	strcpy(szSearchDir,szDir);
	if(szSearchDir[strlen(szSearchDir)-1]!='\\')
		strcat(szSearchDir,"\\");
	strcat(szSearchDir,"*.*");

	if(hFindMap)
		FindClose(hFindMap);
	memset(&wfd,0,sizeof(WIN32_FIND_DATA));
	hFindMap=FindFirstFile(szSearchDir,&wfd);
	if(hFindMap==INVALID_HANDLE_VALUE)
	{
		hFindMap=0;
		return FALSE;
	}

	if(!IsMapDir(&wfd))
		return FindNextMap(szFirstMapDir);
	strcpy(szFirstMapDir,wfd.cFileName);
	return TRUE;
}

BOOL FindNextMap(char* szNextMapDir)
{
	WIN32_FIND_DATA wfd;
	if(hFindMap==0)
		return FALSE;

	do
	{
		memset(&wfd,0,sizeof(WIN32_FIND_DATA));
		if(!FindNextFile(hFindMap,&wfd))
			return FALSE;
	}
	while(!IsMapDir(&wfd));
	strcpy(szNextMapDir,wfd.cFileName);
	return TRUE;
}

void FindMapClose()
{
	if(hFindMap)
		FindClose(hFindMap);
	hFindMap=0;
	return;
}
