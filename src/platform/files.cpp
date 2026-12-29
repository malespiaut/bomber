#include "platform/files.h"
#include <cstdio>
#include <filesystem>

namespace fs=std::filesystem;

bool LoadFileData(const std::string& Path,std::string& Data)
{
	FILE* F=fopen(Path.c_str(),"rb");
	if(F==NULL)
		return false;

	Data.clear();
	char Part[4096];
	for(size_t Read=fread(Part,1,sizeof(Part),F);Read>0;Read=fread(Part,1,sizeof(Part),F))
		Data.append(Part,Read);
	const bool IsRead=ferror(F)==0;
	fclose(F);
	return IsRead;
}

bool SaveFileData(const std::string& Path,const std::string& Data)
{
	const std::string NewPath=Path+".tmp";
	FILE* F=fopen(NewPath.c_str(),"wb");
	if(F==NULL)
		return false;

	const bool IsWritten=fwrite(Data.data(),1,Data.size(),F)==Data.size();
	std::error_code Error;
	if((fclose(F)==0)&&IsWritten)
	{
		fs::rename(NewPath,Path,Error);
		if(!Error)
			return true;
	}
	fs::remove(NewPath,Error);
	return false;
}
