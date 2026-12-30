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

//FALSE for a damaged file
BOOL ReadConfigFile(const std::string& Path,struct SETTINGS* pSettings)
{
	std::string Text;
	return LoadFileData(Path,Text)&&SettingsFromText(Text,*pSettings);
}

BOOL WriteConfigFile(const std::string& Path,const struct SETTINGS* pSettings)
{
	return SaveFileData(Path,SettingsToText(*pSettings));
}
