#ifndef _PLATFORM_FILES_H_
#define _PLATFORM_FILES_H_
#include <string>

bool LoadFileData(const std::string& Path,std::string& Data);
//The old file stays whole until the new one is complete
bool SaveFileData(const std::string& Path,const std::string& Data);
#endif
