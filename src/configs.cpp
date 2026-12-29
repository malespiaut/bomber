#include <windows.h> //First: general.h leaves the conversion of text out
#include "general.h"
#include "configs.h"
#include "platform/files.h"
char Config[MAX_CONFIGS][BMAX_PATH];
int ConfigCount;

void GetConfigName(int c,char* szConfigName)
{
	if(c<ConfigCount)
		strcpy(szConfigName,Config[c]);
	return;
}

int EnumConfigs(const char* szConfigPath)
{
	ConfigCount=0;
	for(const std::string& Name: ListFiles(szConfigPath,".txt"))
		if((ConfigCount<MAX_CONFIGS)&&(Name.size()<BMAX_PATH))
			strcpy(Config[ConfigCount++],Name.c_str());
	return ConfigCount;
}

int GetConfigCount()
{
	return ConfigCount;
}

BOOL DoesConfigExist(const char* szConfig)
{
	if(strlen(szConfig)==0) return 0;
	for(int c=0;c<ConfigCount;c++)
		if(strcmp(Config[c],szConfig)==0)
			return TRUE;
	return 0;
}

//Between the characters of Windows and those of a file. Empty if the text is not valid
static std::string ConvertText(const std::string& Text,UINT From,DWORD dwCheck,UINT To)
{
	std::wstring Wide(Text.size(),L'\0'); //Never longer
	Wide.resize(MultiByteToWideChar(From,dwCheck,Text.data(),Text.size(),&Wide[0],Wide.size()));
	std::string Converted(4*Wide.size(),'\0');
	Converted.resize(WideCharToMultiByte(To,0,Wide.data(),Wide.size(),&Converted[0],Converted.size(),NULL,NULL));
	return Converted;
}

//FALSE for a damaged file
BOOL ReadConfigFile(const std::string& Path,struct SETTINGS* pSettings)
{
	std::string Text;
	return LoadFileData(Path,Text)&&SettingsFromText(ConvertText(Text,CP_UTF8,MB_ERR_INVALID_CHARS,CP_ACP),*pSettings);
}

BOOL WriteConfigFile(const std::string& Path,const struct SETTINGS* pSettings)
{
	return SaveFileData(Path,ConvertText(SettingsToText(*pSettings),CP_ACP,0,CP_UTF8));
}
