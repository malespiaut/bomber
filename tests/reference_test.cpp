//Runs bomber_reference as ctest does, on references that were changed
#include "general.h"
#include "check.h"
#include "picture.h"
#include <fstream>
#include <sstream>
#include <string>

static const char* const MATCH="match_default.txt";
static const char* const PICTURE="skin_default.png";
static const std::string REFERENCES="..\\tests\\reference\\";

static std::string Folder; //Of this program, with its last backslash
static std::string Output; //Of the last run

static void Setup(void)
{
}

static std::string ReadAll(const std::string& Path)
{
	std::ifstream File(Path.c_str(),std::ios::binary);
	std::ostringstream Data;
	Data<<File.rdbuf();
	return Data.str();
}

static void WriteAll(const std::string& Path,const std::string& Data)
{
	std::ofstream(Path.c_str(),std::ios::binary)<<Data;
}

//Returns the exit code
static int Run(const std::string& Arguments)
{
	//cmd.exe removes the outer quotes
	const std::string Command="\"\""+Folder+"bomber_reference.exe\" "+Arguments+" 2>&1\"";
	char szLine[256];
	FILE* Pipe=_popen(Command.c_str(),"rt");
	Output="";
	if(Pipe==NULL)
		return -1;
	while(fgets(szLine,sizeof(szLine),Pipe)!=NULL)
		Output+=szLine;
	return _pclose(Pipe);
}

//As if the reference held Data
static int Compare(const std::string& File,const std::string& Data)
{
	const std::string Changed=Folder+"reference_test.tmp\\"+File;
	WriteAll(Changed,Data);
	const int Code=Run("\""+Changed+"\" \""+Folder+"reference_test.tmp\"");
	remove(Changed.c_str());
	return Code;
}

static std::string Reference(const std::string& File)
{
	return ReadAll(REFERENCES+File);
}

static bool Says(const std::string& Text)
{
	return Output.find(Text)!=std::string::npos;
}

//The first one after From
static std::string Replace(std::string Text,const std::string& Old,const std::string& New,const std::string& From="")
{
	const size_t Place=Text.find(Old,Text.find(From));
	CHECK(Place!=std::string::npos);
	return Place==std::string::npos?Text:Text.replace(Place,Old.size(),New);
}

static void TestSameMatch(void)
{
	CHECK(Compare(MATCH,Reference(MATCH))==0);
	CHECK(ReadAll(Folder+"reference_test.tmp\\actual_"+MATCH).empty());
}

static void TestChangedBonus(void)
{
	CHECK(Compare(MATCH,Replace(Reference(MATCH),"crate, longer blast","crate, teleport"))==1);
	CHECK(Says("first difference at step 0, 0 ms:"));
	CHECK(Says("crate, longer blast, but the reference has crate, teleport"));
	const std::string Actual=Folder+"reference_test.tmp\\actual_"+MATCH;
	CHECK(ReadAll(Actual)==Reference(MATCH)); //All of it, to look at
	remove(Actual.c_str());
}

static void TestMovedPlayer(void)
{
	CHECK(Compare(MATCH,Replace(Reference(MATCH),"\np1 x=","\np1 x=1","\n@1000\n"))==1);
	CHECK(Says(" ms:\n  p1 x: "));
	CHECK(!Says("step 0,"));
	remove((Folder+"reference_test.tmp\\actual_"+MATCH).c_str());
}

static void TestDamagedMatch(void)
{
	const std::string Data=Reference(MATCH);
	CHECK(Compare(MATCH,"")==2);
	CHECK(Compare(MATCH,Data.substr(0,Data.size()/2))!=0);
	CHECK(Compare(MATCH,Data.substr(0,Data.size()-4))==1); //Without "end"
	CHECK(Compare(MATCH,Replace(Data,"\nend","\n@900000\np1 x=3\nend"))==1);
	remove((Folder+"reference_test.tmp\\actual_"+MATCH).c_str());
	CHECK(Compare("match_nothing.txt",Data)==2);
	CHECK(Says("no match match_nothing"));
}

static int ComparePicture(const struct Picture& P)
{
	const std::string Changed=Folder+"reference_test.tmp\\changed.png";
	WritePicture(P,Changed);
	const std::string Data=ReadAll(Changed);
	remove(Changed.c_str());
	return Compare(PICTURE,Data);
}

static void TestSamePicture(void)
{
	CHECK(Compare(PICTURE,Reference(PICTURE))==0);
	CHECK(ReadAll(Folder+"reference_test.tmp\\actual_"+PICTURE).empty());
	CHECK(ComparePicture(ReadPicture(REFERENCES+PICTURE))==0);
}

static void TestChangedPixel(void)
{
	struct Picture P=ReadPicture(REFERENCES+PICTURE);
	P.Colors[(50*P.Width+100)*3+2]^=1;
	CHECK(ComparePicture(P)==1);
	CHECK(Says("first different pixel: x 100, y 50: #"));
	CHECK(Says("1 pixels differ"));
	const std::string Actual=Folder+"reference_test.tmp\\actual_"+PICTURE;
	CHECK(FindDifference(ReadPicture(Actual),ReadPicture(REFERENCES+PICTURE)).empty());
	remove(Actual.c_str());
}

//The first red player, by one pixel to the right. Its first two lines are empty
static void TestMovedSprite(void)
{
	const int SIDE=32,TOP=4*32;
	struct Picture P=ReadPicture(REFERENCES+PICTURE);
	for(int y=TOP;y<TOP+SIDE;y++)
	{
		unsigned char* const pLine=&P.Colors[y*P.Width*3];
		memmove(pLine+3,pLine,SIDE*3);
	}
	CHECK(ComparePicture(P)==1);
	CHECK(Says("first different pixel: x "));
	CHECK(Says(", y 130: #"));
	remove((Folder+"reference_test.tmp\\actual_"+PICTURE).c_str());
}

static void TestDamagedPicture(void)
{
	const std::string Data=Reference(PICTURE);
	CHECK(Compare(PICTURE,"")==2);
	CHECK(Compare(PICTURE,Data.substr(0,30))==2);
	CHECK(Compare(PICTURE,Data.substr(0,Data.size()/2))==2);
	CHECK(Compare(PICTURE,Reference("board_default.png"))==1);
	CHECK(Says("size 640x288, but the reference has 640x480"));
	remove((Folder+"reference_test.tmp\\actual_"+PICTURE).c_str());
	CHECK(Compare("skin_nothing.png",Data)==2);
	CHECK(Says("no skin nothing"));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	char szProgram[MAX_PATH];
	GetModuleFileName(NULL,szProgram,MAX_PATH);
	Folder=szProgram;
	Folder.resize(Folder.rfind('\\')+1);
	_mkdir((Folder+"reference_test.tmp").c_str());

	RUN(TestSameMatch);
	RUN(TestChangedBonus);
	RUN(TestMovedPlayer);
	RUN(TestDamagedMatch);
	RUN(TestSamePicture);
	RUN(TestChangedPixel);
	RUN(TestMovedSprite);
	RUN(TestDamagedPicture);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
