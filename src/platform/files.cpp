#include "platform/files.h"
#include "core/settings.h"
#include "core/text.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace fs=std::filesystem;

//A name from another player may be broken: Windows can not convert it, and u8path would throw
static fs::path ToPath(const std::string& Path)
{
#ifdef _WIN32
	const char NO_FILE[]="?"; //Never a name
	return fs::u8path(IsUtf8(Path)?Path:NO_FILE);
#else
	return Path;
#endif
}

std::string FolderOf(const std::string& Path)
{
	const std::string Folder=ToPath(Path).parent_path().generic_u8string();
	return Folder.empty()||(Folder.back()=='/')?Folder:Folder+"/";
}

std::string FindSkinFile(const GameFolders& Folders,const std::string& Name)
{
	if(!Folders.Skin.empty()&&DoesFileExist(Folders.Skin+Name))
		return Folders.Skin+Name;
	return DoesFileExist(Folders.Data+Name)?Folders.Data+Name:"";
}

std::string ChooseSaveFolder(const std::string& Game,const std::string& User)
{
	const std::string Trial=Game+"~write.tmp"; //The system may also refuse for other reasons than the attributes
	FILE* F=OpenFile(Trial,"wb");
	std::error_code Error;
	if(F!=NULL)
	{
		fclose(F);
		RemoveFile(Trial);
		return Game;
	}
	fs::create_directories(ToPath(User),Error);
	return fs::is_directory(ToPath(User),Error)?User:Game;
}

static bool IsBefore(const std::string& A,const std::string& B)
{
	const auto IsLower=[](unsigned char a,unsigned char b) {return tolower(a)<tolower(b);};
	if(std::lexicographical_compare(A.begin(),A.end(),B.begin(),B.end(),IsLower))
		return true;
	if(std::lexicographical_compare(B.begin(),B.end(),A.begin(),A.end(),IsLower))
		return false;
	return A<B;
}

template<class Filter>
static std::vector<std::string> List(const std::string& Folder,Filter IsWanted)
{
	std::vector<std::string> Names;
	std::error_code Error;
	for(fs::directory_iterator Entry(ToPath(Folder),Error),End;!Error&&(Entry!=End);Entry.increment(Error))
	{
		std::string Name;
		try
		{
			Name=Entry->path().filename().u8string();
		}
		catch(const std::exception&) //Windows accepts the half of a letter
		{
			continue;
		}
		if(IsUtf8(Name)&&IsWanted(*Entry,Name))
			Names.push_back(Name);
	}
	std::sort(Names.begin(),Names.end(),IsBefore);
	return Names;
}

std::vector<std::string> ListFolders(const std::string& Folder,const std::string& Needed)
{
	return List(Folder,[&](const fs::directory_entry& Entry,const std::string& Name)
	{
		std::error_code Error;
		return Entry.is_directory(Error)&&(Name[0]!='.')&&(Needed.empty()||DoesFileExist(Folder+Name+"/"+Needed));
	});
}

//As the system compares names when it opens a file
static bool HasExtension(const std::string& Name,const std::string& Extension)
{
	if(Name.size()<Extension.size())
		return false;
	const char* szEnd=Name.c_str()+Name.size()-Extension.size();
#ifdef _WIN32
	return _stricmp(szEnd,Extension.c_str())==0;
#else
	return szEnd==Extension;
#endif
}

std::vector<std::string> ListFiles(const std::string& Folder,const std::string& Extension)
{
	return List(Folder,[&](const fs::directory_entry& Entry,const std::string& Name)
	{
		std::error_code Error;
		return !Entry.is_directory(Error)&&HasExtension(Name,Extension);
	});
}

std::string SkinFolder(const GameFolders& Folders,const std::string& Skin)
{
	return Skin.empty()?"":Folders.Data+"skins/"+Skin+"/";
}

std::string MapPath(const GameFolders& Folders,const std::string& Map)
{
	return Folders.Data+(Map.empty()?"":"maps/"+Map+"/")+"bmap.txt";
}

std::string ConfigPath(const GameFolders& Folders,const std::string& Config)
{
	return Folders.Saves+(Config.empty()?"settings":"configs/"+Config)+".txt";
}

//Rest: what the longest path has beside the name
static std::vector<std::string> ShortEnough(std::vector<std::string> Names,const std::string& Rest)
{
	const auto IsTooLong=[&](const std::string& Name) {return Name.size()+Rest.size()>=BMAX_PATH;};
	Names.erase(std::remove_if(Names.begin(),Names.end(),IsTooLong),Names.end());
	return Names;
}

bool CanBeSkin(const std::string& Name)
{
	return !ShortEnough({Name},"skins//explosion.wav").empty()&&!IsSameName(Name,RECEIVED_SKIN);
}

std::vector<std::string> ListSkins(const GameFolders& Folders)
{
	std::vector<std::string> Names=ListFolders(Folders.Data+"skins/");
	Names.erase(std::remove_if(Names.begin(),Names.end(),[](const std::string& Name) {return !CanBeSkin(Name);}),Names.end());
	return Names;
}

std::vector<std::string> ListMaps(const GameFolders& Folders)
{
	return ShortEnough(ListFolders(Folders.Data+"maps/","bmap.txt"),"maps//bmap.txt");
}

std::vector<std::string> ListConfigs(const GameFolders& Folders)
{
	const std::string EXTENSION=".txt";
	std::vector<std::string> Names=ShortEnough(ListFiles(Folders.Saves+"configs/",EXTENSION),"");
	for(std::string& Name: Names)
	{
		Name.resize(Name.size()-EXTENSION.size());
	}
	return Names;
}

bool DoesFileExist(const std::string& Path)
{
	std::error_code Error;
	return fs::is_regular_file(ToPath(Path),Error);
}

bool IsNameFree(const std::string& Path)
{
	std::error_code Error;
	return fs::symlink_status(ToPath(Path),Error).type()==fs::file_type::not_found;
}

bool IsSameFile(const std::string& A,const std::string& B)
{
	std::error_code Error;
	return fs::equivalent(ToPath(A),ToPath(B),Error)&&!Error;
}

FILE* OpenFile(const std::string& Path,const char* szMode)
{
#ifdef _WIN32
	const std::wstring Mode(szMode,szMode+strlen(szMode));
	return _wfopen(ToPath(Path).c_str(),Mode.c_str());
#else
	return fopen(Path.c_str(),szMode);
#endif
}

bool RenameFile(const std::string& From,const std::string& To)
{
	std::error_code Error;
#ifdef _WIN32
	//When only capitals change, Wine says yes and does nothing
	if((From!=To)&&IsSameFile(From,To))
	{
		const std::string Between=From+".tmp";
		if(!RenameFile(From,Between))
		{
			return false;
		}
		if(RenameFile(Between,To))
		{
			return true;
		}
		RenameFile(Between,From);
		return false;
	}
#endif
	fs::rename(ToPath(From),ToPath(To),Error);
	return !Error;
}

void RemoveFile(const std::string& Path)
{
	std::error_code Error;
	if(DoesFileExist(Path))
	{
		fs::remove(ToPath(Path),Error);
	}
}

bool MakeFolder(const std::string& Path)
{
	std::error_code Error;
	return fs::create_directory(ToPath(Path),Error)&&!Error;
}

void RemoveFolder(const std::string& Path)
{
	std::error_code Error;
	const std::string Name=Path.substr(0,Path.find_last_not_of('/')+1); //With a slash, it would be the folder behind a link
	if(!Name.empty())
	{
		fs::remove_all(ToPath(Name),Error);
	}
}

bool LoadFileData(const std::string& Path,std::string& Data,size_t MaxSize)
{
	FILE* F=OpenFile(Path,"rb");
	if(F==NULL)
		return false;

	Data.clear();
	char Part[4096];
	for(size_t Read=fread(Part,1,sizeof(Part),F);(Read>0)&&(Data.size()<=MaxSize);Read=fread(Part,1,sizeof(Part),F))
		Data.append(Part,Read);
	const bool IsRead=(ferror(F)==0)&&(Data.size()<=MaxSize);
	fclose(F);
	return IsRead;
}

bool SaveFileData(const std::string& Path,const std::string& Data)
{
	const std::string NewPath=Path+".tmp";
	FILE* F=OpenFile(NewPath,"wb");
	if(F==NULL)
		return false;

	const bool IsWritten=fwrite(Data.data(),1,Data.size(),F)==Data.size();
	if((fclose(F)==0)&&IsWritten&&RenameFile(NewPath,Path))
		return true;
	RemoveFile(NewPath);
	return false;
}
