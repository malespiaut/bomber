#include "platform/files.h"
#include "check.h"
#include <filesystem>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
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

static void TestNoFile(void)
{
	std::string Data="before";
	CHECK(!LoadFileData(FOLDER+"none",Data));
	CHECK(Data=="before");
	CHECK(!LoadFileData(FOLDER,Data));
	CHECK(!SaveFileData(FOLDER+"none/a","a"));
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

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestSaveAndLoad);
	RUN(TestNoFile);
	RUN(TestNotReplaced);
#ifndef _WIN32
	RUN(TestCutWhileWriting);
#endif
	fs::remove_all(FOLDER);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
