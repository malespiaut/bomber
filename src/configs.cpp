#include "general.h"
#include "configs.h"
#include "platform/files.h"

const size_t MAX_CONFIG_BYTES=64*1024; //The game writes less than 10 KB

//FALSE for a damaged file
BOOL ReadConfigFile(const std::string& Path,struct SETTINGS* pSettings)
{
	std::string Text;
	return LoadFileData(Path,Text,MAX_CONFIG_BYTES)&&SettingsFromText(Text,*pSettings);
}

BOOL WriteConfigFile(const std::string& Path,const struct SETTINGS* pSettings)
{
	return SaveFileData(Path,SettingsToText(*pSettings));
}
