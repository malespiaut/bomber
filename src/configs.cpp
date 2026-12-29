#include <windows.h> //First: general.h leaves the conversion of text out
#include "general.h"
#include "configs.h"
#include "platform/files.h"
HANDLE hFindConfig=0;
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
	if(FindFirstConfig(szConfigPath,Config[0]))
	{
		ConfigCount++;
		while((ConfigCount<MAX_CONFIGS)&&FindNextConfig(Config[ConfigCount]))
			ConfigCount++;
	}
	FindConfigClose();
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

static BOOL IsConfigFile(const WIN32_FIND_DATA* pwfd)
{
	return ((pwfd->dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==0)&&(strlen(pwfd->cFileName)<BMAX_PATH);
}

BOOL FindFirstConfig(const char* szConfigPath,char* szFirstConfig)
{
	WIN32_FIND_DATA wfd;
	BOOL rt=TRUE;
	char szSearchDir[MAX_PATH+8]; //Room for the pattern

	strcpy(szSearchDir,szConfigPath);
	if(szSearchDir[strlen(szSearchDir)-1]!='\\')
		strcat(szSearchDir,"\\");
	strcat(szSearchDir,"*.txt");

	if(hFindConfig)
		FindClose(hFindConfig);

	memset(&wfd,0,sizeof(WIN32_FIND_DATA));
	hFindConfig=FindFirstFile(szSearchDir,&wfd);
	if(hFindConfig==INVALID_HANDLE_VALUE)
	{
		hFindConfig=0;
		return FALSE;
	}
	while(!IsConfigFile(&wfd))
	{
		memset(&wfd,0,sizeof(WIN32_FIND_DATA));
		rt=FindNextFile(hFindConfig,&wfd);
		if(rt==0) break;
	}

	if(rt)
		strcpy(szFirstConfig,wfd.cFileName);
	else
		return FALSE;
	return TRUE;
}

BOOL FindNextConfig(char* szNextConfig)
{
	WIN32_FIND_DATA wfd;
	BOOL rt;
	if(hFindConfig==0)
		return FALSE;

	do
	{
		memset(&wfd,0,sizeof(WIN32_FIND_DATA));
		rt=FindNextFile(hFindConfig,&wfd);
		if(rt==0) break;
	}while(!IsConfigFile(&wfd));

	if(rt)
		strcpy(szNextConfig,wfd.cFileName);
	else
		return FALSE;
	return TRUE;
}

void FindConfigClose()
{
	if(hFindConfig)
		FindClose(hFindConfig);
	hFindConfig=0;
	return;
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
