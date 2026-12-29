#ifndef _CONFIGS_H_
#define _CONFIGS_H_
BOOL FindFirstConfig(const char*,char*);
BOOL FindNextConfig(char*);
void FindConfigClose(void);
BOOL DoesConfigExist(const char*);
int GetConfigCount(void);
int EnumConfigs(const char*);
void GetConfigName(int,char*);
BOOL ReadConfigFile(const std::string&,struct SETTINGS*);
BOOL WriteConfigFile(const std::string&,const struct SETTINGS*);
#endif
