#include "general.h"
#include "skins.h"
#include "platform/files.h"
char Skin[MAX_SKINS][BMAX_PATH];
int SkinCount;

void GetSkinName(int c,char* szSkinName)
{
	if(c<SkinCount)
		strcpy(szSkinName,Skin[c]);
	return;
}

int EnumSkins(const char* szSkinDir)
{
	SkinCount=0;
	for(const std::string& Name: ListFolders(szSkinDir))
		if((SkinCount<MAX_SKINS)&&(Name.size()+strlen("skins//explosion.wav")<BMAX_PATH)) //Its longest file
			strcpy(Skin[SkinCount++],Name.c_str());
	return SkinCount;
}

int GetSkinCount()
{
	return SkinCount;
}

BOOL DoesSkinExist(const char* szSkin)
{
	if(strlen(szSkin)==0) return TRUE;
	for(int c=0;c<SkinCount;c++)
		if(strcmp(Skin[c],szSkin)==0)
			return TRUE;
	return 0;
}
