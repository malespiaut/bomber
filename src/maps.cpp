#include "general.h"
#include "maps.h"
#include "platform/files.h"
char Map[MAX_MAPS][BMAX_PATH];
int MapCount;

void GetMapName(int c,char* szMapName)
{
	if(c<MapCount)
		strcpy(szMapName,Map[c]);
	return;
}

int EnumMaps(const char* szMapDir)
{
	MapCount=0;
	for(const std::string& Name: ListFolders(szMapDir,"bmap.txt"))
		if((MapCount<MAX_MAPS)&&(Name.size()+strlen("maps//bmap.txt")<BMAX_PATH))
			strcpy(Map[MapCount++],Name.c_str());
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
