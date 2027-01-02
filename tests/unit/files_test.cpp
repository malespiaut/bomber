#include "platform/files.h"
#include "check.h"
#include <filesystem>
#include <fstream>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace fs=std::filesystem;

static const std::string FOLDER="files_test.tmp/";

static void Setup(void)
{
	fs::remove_all(FOLDER);
	fs::create_directory(FOLDER);
}

static size_t CountFiles(void)
{
	size_t Count=0;
	for(const auto& Entry: fs::directory_iterator(FOLDER))
		Count+=Entry.exists();
	return Count;
}

static std::string ReadBack(const std::string& Path)
{
	std::string Data;
	CHECK(LoadFileData(Path,Data));
	return Data;
}

static void TestSaveAndLoad(void)
{
	const std::string Data=std::string(10000,'d')+"\r\n"+std::string(1,'\0')+"\x1a\xff";
	CHECK(SaveFileData(FOLDER+"a",Data));
	CHECK(ReadBack(FOLDER+"a")==Data);
	CHECK(SaveFileData(FOLDER+"a","new"));
	CHECK(ReadBack(FOLDER+"a")=="new");
	CHECK(SaveFileData(FOLDER+"a",""));
	CHECK(ReadBack(FOLDER+"a").empty());
	CHECK(CountFiles()==1);
}

//A link to a folder is not that folder
static void TestRemoveFolder(void)
{
	CHECK(MakeFolder(FOLDER+"a")&&!MakeFolder(FOLDER+"a")&&!MakeFolder(FOLDER+"none/b"));
	CHECK(SaveFileData(FOLDER+"a/f","f")&&MakeFolder(FOLDER+"a/b")&&SaveFileData(FOLDER+"a/b/g","g"));
	std::error_code Error;
	fs::create_directory_symlink(fs::absolute(FOLDER+"a"),FOLDER+"link",Error);
	const bool HasLink=fs::is_symlink(fs::symlink_status(FOLDER+"link",Error)); //Windows may not allow it, and old Wine only says that it did
#ifndef _WIN32
	CHECK(HasLink);
#endif
	CHECK(!HasLink||!MakeFolder(FOLDER+"link"));
	CHECK(!IsNameFree(FOLDER+"a")&&!IsNameFree(FOLDER+"a/f")&&IsNameFree(FOLDER+"a/none")&&IsNameFree(FOLDER+"none/a"));
	CHECK(!HasLink||!IsNameFree(FOLDER+"link"));
	RemoveFolder(FOLDER+"link/");
	CHECK(!fs::exists(fs::symlink_status(FOLDER+"link"))&&(ReadBack(FOLDER+"a/b/g")=="g"));
	RemoveFolder(FOLDER+"a/");
	RemoveFolder(FOLDER+"none");
	RemoveFolder("");
	CHECK(CountFiles()==0);
}

static void TestNoFile(void)
{
	std::string Data="before";
	CHECK(!LoadFileData(FOLDER+"none",Data));
	CHECK(Data=="before");
	CHECK(!LoadFileData(FOLDER,Data));
	CHECK(!SaveFileData(FOLDER+"none/a","a"));
}

static void TestLongFile(void)
{
	std::string Data;
	CHECK(SaveFileData(FOLDER+"a",std::string(10000,'d')));
	CHECK(LoadFileData(FOLDER+"a",Data,10000)&&(Data.size()==10000));
	CHECK(!LoadFileData(FOLDER+"a",Data,9999));
	CHECK(!LoadFileData(FOLDER+"a",Data,100)&&(Data.size()<=4096)); //It is not read to the end
}

//Something is in the way of the new file, or of the change of name
static void TestNotReplaced(void)
{
	CHECK(SaveFileData(FOLDER+"a","old"));
	fs::create_directory(FOLDER+"a.tmp");
	CHECK(!SaveFileData(FOLDER+"a","new"));
	CHECK(ReadBack(FOLDER+"a")=="old");
	fs::remove(FOLDER+"a.tmp");

	fs::create_directories(FOLDER+"folder/full");
	CHECK(!SaveFileData(FOLDER+"folder","new"));
	CHECK(CountFiles()==2);
}

static void TestFileNames(void)
{
	MakeFolder(FOLDER+"new");
	MakeFolder(FOLDER+"new");
	CHECK(fs::is_directory(FOLDER+"new"));
	CHECK(SaveFileData(FOLDER+"a","one")&&SaveFileData(FOLDER+"b","two"));
	CHECK(RenameFile(FOLDER+"a",FOLDER+"b"));
	CHECK(!DoesFileExist(FOLDER+"a")&&(ReadBack(FOLDER+"b")=="one"));
	CHECK(!RenameFile(FOLDER+"a",FOLDER+"b")&&DoesFileExist(FOLDER+"b"));
	RemoveFile(FOLDER+"new"); //Not a file
	RemoveFile(FOLDER+"b");
	RemoveFile(FOLDER+"b");
	CHECK(CountFiles()==1);
	CHECK(OpenFile(FOLDER+"b","rb")==NULL);
}

#ifndef _WIN32
//As on a full disk
static void TestCutWhileWriting(void)
{
	CHECK(SaveFileData(FOLDER+"a","old"));
	signal(SIGXFSZ,SIG_IGN);
	struct rlimit Before;
	getrlimit(RLIMIT_FSIZE,&Before);
	const struct rlimit Small={5000,Before.rlim_max};
	setrlimit(RLIMIT_FSIZE,&Small);
	const bool IsSaved=SaveFileData(FOLDER+"a",std::string(10000,'n'));
	setrlimit(RLIMIT_FSIZE,&Before);
	CHECK(!IsSaved);
	CHECK(ReadBack(FOLDER+"a")=="old");
	CHECK(CountFiles()==1);
}
#endif

using Names=std::vector<std::string>;

static void Make(const std::string& Path)
{
	fs::create_directories(fs::path(Path).parent_path());
	CHECK(SaveFileData(Path,Path));
}

static void TestFolderOf(void)
{
	CHECK(FolderOf("/games/bomber/bomber.exe")=="/games/bomber/");
	CHECK(FolderOf("/games/bomber/")=="/games/bomber/");
	CHECK(FolderOf("/bomber.exe")=="/");
	CHECK(FolderOf("bomber.exe").empty());
#ifdef _WIN32
	CHECK(FolderOf("C:\\games\\bomber.exe")=="C:/games/");
	CHECK(FolderOf("C:\\bomber.exe")=="C:/");
#endif
}

static void TestSkinFile(void)
{
	Make(FOLDER+"game/bonus.wav");
	Make(FOLDER+"game/mort.wav");
	Make(FOLDER+"game/skins/s/bonus.wav");
	GameFolders Folders;
	Folders.Data=FOLDER+"game/";
	CHECK(FindSkinFile(Folders,"bonus.wav")==FOLDER+"game/bonus.wav");

	Folders.Skin=FOLDER+"game/skins/s/";
	CHECK(FindSkinFile(Folders,"bonus.wav")==FOLDER+"game/skins/s/bonus.wav");
	CHECK(FindSkinFile(Folders,"mort.wav")==FOLDER+"game/mort.wav");
	CHECK(FindSkinFile(Folders,"none.wav").empty());
	CHECK(FindSkinFile(Folders,"skins").empty()); //A folder is no file
	Folders.Skin=FOLDER+"deleted/";
	CHECK(FindSkinFile(Folders,"bonus.wav")==FOLDER+"game/bonus.wav");
}

static void TestLists(void)
{
	for(const char* szFile: {"b/f.txt","A/f.txt","c/g.txt",".hidden/f.txt","B2/f.txt","z.txt","Y.txt","x.wav","txt"})
		Make(FOLDER+szFile);
	fs::create_directories(FOLDER+"d/f.txt");
	CHECK((ListFolders(FOLDER)==Names{"A","b","B2","c","d"}));
	CHECK((ListFolders(FOLDER,"f.txt")==Names{"A","b","B2"}));
	CHECK((ListFiles(FOLDER,".txt")==Names{"Y.txt","z.txt"}));
	CHECK((ListFiles(FOLDER)==Names{"txt","x.wav","Y.txt","z.txt"}));
	CHECK(ListFolders(FOLDER+"none/").empty()&&ListFiles(FOLDER+"none/").empty());
}

static void TestChoices(void)
{
	GameFolders Folders;
	Folders.Data=FOLDER+"game/";
	Folders.Saves=FOLDER+"user/";
	CHECK(SkinFolder(Folders,"").empty()&&(SkinFolder(Folders,"s")==FOLDER+"game/skins/s/"));
	CHECK((MapPath(Folders,"")==FOLDER+"game/bmap.txt")&&(MapPath(Folders,"m")==FOLDER+"game/maps/m/bmap.txt"));
	CHECK((ConfigPath(Folders,"")==FOLDER+"user/settings.txt")&&(ConfigPath(Folders,"c")==FOLDER+"user/configs/c.txt"));
	CHECK(ListSkins(Folders).empty()&&ListMaps(Folders).empty()&&ListConfigs(Folders).empty());
	fs::create_directories(Folders.Data+"skins/~recv"); //One that is not complete
	CHECK(ListSkins(Folders).empty()&&!CanBeSkin("~RECV")&&CanBeSkin(std::string(107,'s'))&&!CanBeSkin(std::string(108,'s')));

	//The longest path of each still has one byte less than BMAX_PATH
	const std::string Skin(107,'s'),Map(113,'m'),Config(123,'c');
	for(const char* szMore: {"","+"})
	{
		fs::create_directories(Folders.Data+"skins/"+Skin+szMore);
		Make(Folders.Data+"maps/"+Map+szMore+"/bmap.txt");
		Make(Folders.Saves+"configs/"+Config+szMore+".txt");
	}
	fs::create_directories(Folders.Data+"maps/empty");
	Make(Folders.Saves+"configs/old.cfg");
	CHECK((ListSkins(Folders)==Names{Skin})&&(ListMaps(Folders)==Names{Map})&&(ListConfigs(Folders)==Names{Config}));
}

static void TestSameFile(void)
{
	Make(FOLDER+"é.txt");
	Make(FOLDER+"b.txt");
	CHECK(IsSameFile(FOLDER+"é.txt",FOLDER+"é.txt")&&!IsSameFile(FOLDER+"é.txt",FOLDER+"b.txt"));
	CHECK(!IsSameFile(FOLDER+"none",FOLDER+"none"));
#ifdef _WIN32
	CHECK(IsSameFile(FOLDER+"É.TXT",FOLDER+"é.txt"));
#endif
}

static void TestCapitals(void)
{
	Make(FOLDER+"a.txt");
	CHECK(RenameFile(FOLDER+"a.txt",FOLDER+"A.txt")&&(ListFiles(FOLDER)==Names{"A.txt"}));
	CHECK(RenameFile(FOLDER+"A.txt",FOLDER+"A.txt")&&(ListFiles(FOLDER)==Names{"A.txt"}));
}

//No code page of Windows has all these letters
static void TestForeignNames(void)
{
	const std::string Name="é日กא";
	MakeFolder(FOLDER+Name);
	Make(FOLDER+Name+".txt");
	CHECK(fs::is_directory(fs::path(FOLDER)/L"\u00e9\u65e5\u0e01\u05d0"));
	CHECK((ListFolders(FOLDER)==Names{Name})&&(ListFiles(FOLDER)==Names{Name+".txt"}));
	CHECK(RenameFile(FOLDER+Name+".txt",FOLDER+Name+"/a")&&DoesFileExist(FOLDER+Name+"/a"));
	CHECK(FolderOf(FOLDER+Name+"/a")==FOLDER+Name+"/");
	CHECK(ChooseSaveFolder(FOLDER+Name+"/",FOLDER)==FOLDER+Name+"/");
	RemoveFile(FOLDER+Name+"/a");
	CHECK(ListFiles(FOLDER+Name+"/").empty());
#ifndef _WIN32
	Make(FOLDER+"\xe9.txt"); //Not UTF-8
	CHECK(ListFiles(FOLDER).empty());
#endif
}

//They fail as any other bad name does, and throw nothing
static void TestBrokenNames(void)
{
	Make(FOLDER+"a");
	for(const char* szName: {"\xe9","\xc3","\xff\xfe","\xed\xa0\x80","\xc0\xaf"})
	{
		const std::string Broken=FOLDER+szName;
		std::string Data;
#ifdef _WIN32
		MakeFolder(Broken);
		CHECK(!RenameFile(FOLDER+"a",Broken)&&!SaveFileData(Broken,"b"));
		CHECK(FolderOf(Broken+"/b").empty());
#else
		CHECK(FolderOf(Broken+"/b")==Broken+"/"); //Any byte is good for the system
#endif
		CHECK(!DoesFileExist(Broken)&&(OpenFile(Broken,"rb")==NULL)&&!LoadFileData(Broken,Data));
		CHECK(!RenameFile(Broken,FOLDER+"b"));
		RemoveFile(Broken);
		CHECK(ListFiles(Broken+"/").empty()&&ListFolders(Broken+"/").empty());
#ifdef _WIN32
		CHECK(ChooseSaveFolder(Broken+"/",Broken+"/")==Broken+"/");
#endif
	}
	CHECK(CountFiles()==1);
#ifdef _WIN32
	std::ofstream(fs::path(FOLDER)/L"\xd800.txt")<<"half of a letter"; //Wine refuses it
	CHECK(ListFiles(FOLDER)==Names{"a"});
#endif
}

//The game puts its own ending behind the name to open the file
static void TestCapitalsInEnding(void)
{
	Make(FOLDER+"lower.txt");
	Make(FOLDER+"UPPER.TXT");
#ifdef _WIN32
	CHECK((ListFiles(FOLDER,".txt")==Names{"lower.txt","UPPER.TXT"}));
#else
	CHECK((ListFiles(FOLDER,".txt")==Names{"lower.txt"}));
#endif
}

//All that comes with the game, on a system where "Skins" is not "skins"
static void TestDataOfGame(void)
{
	GameFolders Folders;
	Folders.Data=DATA_FOLDER;
	CHECK((ListFolders(Folders.Data+"maps/","bmap.txt")==Names{"circus","oldmap"}));

	const Names Skins=ListFolders(Folders.Data+"skins/");
	CHECK(Skins.size()>=10);
	for(const std::string& Skin: Skins)
	{
		Folders.Skin=Folders.Data+"skins/"+Skin+"/";
		CHECK(FindSkinFile(Folders,"sprites.bmp")==Folders.Skin+"sprites.bmp");
		for(const char* szFile: {"sprites.bmp","bomber.wav","bonus.wav","explosion.wav","mort.wav",
			"suicide.wav","teleport.wav","vache.wav","beep.wav"})
			CHECK(!ReadBack(FindSkinFile(Folders,szFile)).empty());
	}
}

static void TestSaveFolder(void)
{
	const std::string Game=FOLDER+"game/",User=FOLDER+"user/Bomber/";
	fs::create_directory(Game);
	CHECK(ChooseSaveFolder(Game,User)==Game);
	CHECK(fs::is_empty(Game)&&!fs::exists(User));

	CHECK(ChooseSaveFolder(FOLDER+"none/",User)==User);
	CHECK(fs::is_directory(User));
	Make(FOLDER+"file");
	CHECK(ChooseSaveFolder(FOLDER+"none/",FOLDER+"file/a/")==FOLDER+"none/");
#ifndef _WIN32
	if(geteuid()==0) //May write everywhere
		return;
	fs::permissions(Game,fs::perms::owner_read|fs::perms::owner_exec);
	CHECK(ChooseSaveFolder(Game,User)==User);
	fs::permissions(Game,fs::perms::owner_all);
#endif
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestSaveAndLoad);
	RUN(TestRemoveFolder);
	RUN(TestNoFile);
	RUN(TestLongFile);
	RUN(TestNotReplaced);
	RUN(TestFileNames);
	RUN(TestFolderOf);
	RUN(TestSkinFile);
	RUN(TestLists);
	RUN(TestChoices);
	RUN(TestSameFile);
	RUN(TestCapitals);
	RUN(TestForeignNames);
	RUN(TestBrokenNames);
	RUN(TestCapitalsInEnding);
	RUN(TestDataOfGame);
	RUN(TestSaveFolder);
#ifndef _WIN32
	RUN(TestCutWhileWriting);
#endif
	fs::remove_all(FOLDER);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
