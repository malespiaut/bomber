#include "general.h"
#include "configs.h"
#include "platform/files.h"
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
