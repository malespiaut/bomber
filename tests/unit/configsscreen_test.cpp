//The configurations: which files each action leaves, what the game hears of it, and that the list shows
//what is in the folder
#include "ui/configsscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"
#include "ui/controlview.h"
#include <filesystem>

namespace fs=std::filesystem;

using Names=std::vector<std::string>;

static const std::string FOLDER="configsscreen_test.tmp/";
static const int YES=1; //The place of the answer in a question

static Menu TheMenu;
static struct GameFolders Folders;
static std::string Calls;
static bool CanUse;

static std::string Read(const std::string& Name)
{
	std::string Data;
	return LoadFileData(ConfigPath(Folders,Name),Data)?Data:"none";
}

static void Write(const std::string& Name,const std::string& Data)
{
	CHECK(SaveFileData(ConfigPath(Folders,Name),Data));
}

static struct ConfigsLinks Links(void)
{
	return {
		[](const std::string& Name)
		{
			Calls+="use "+Name+"\n";
			return CanUse;
		},
		[](const std::string& Name) {return SaveFileData(ConfigPath(Folders,Name),"default");},
		[](const std::string& Old,const std::string& New) {Calls+=Old+" > "+New+"\n";},
	};
}

static struct Screen Make(const std::string& Selected="",const std::string& Problem="")
{
	return MakeConfigsScreen(TheMenu,Folders,Links(),Selected,Problem);
}

static void Open(const std::string& Selected="")
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(Make(Selected));
	CHECK(TheMenu.Step({}));
	Calls.clear();
}

static void Setup(void)
{
	fs::remove_all(FOLDER);
	fs::create_directories(FOLDER+"configs");
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Folders={FOLDER,FOLDER,""};
	CanUse=true;
	Write("a","1");
	Write("b","2");
	Open("a");
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static bool PressEnter(void)
{
	return TheMenu.Step({{WindowEventType::EnterKey,""}});
}

static bool PressEscape(void)
{
	return TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE},{WindowEventType::KeyReleased,"",PLACE_ESCAPE}});
}

static bool Click(int X,int Y,int Number=1)
{
	return TheMenu.Step({{WindowEventType::MousePressed,"",Number,X,Y},{WindowEventType::MouseReleased,"",0,X,Y}});
}

static bool ClickAnswer(int Number)
{
	return Click(AnswerSlot(Number).Left+5,AnswerSlot(Number).Top+5);
}

static bool ClickButton(const char* szLabel)
{
	for(const struct Control& C: Make().Controls)
	{
		if(C.Label==szLabel)
		{
			return Click(C.Place.Left+5,C.Place.Top+5);
		}
	}
	CHECK(false);
	return false;
}

//In the screen for a name
static bool Type(const std::string& Name)
{
	Press(MenuKey::MarkAll);
	Press(MenuKey::Delete);
	return TheMenu.Step({{WindowEventType::Letters,Name}})&&PressEnter();
}

//The picture is the one of a list that opens now
static bool IsList(const std::string& Selected,const std::string& Problem="")
{
	TheMenu.Step({});
	const std::vector<uint32_t> Seen(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	Menu Other;
	Other.Open(Make(Selected,Problem));
	Other.Step({});
	return std::equal(Seen.begin(),Seen.end(),GetPicture());
}

static bool HasConfigs(const Names& Wanted)
{
	return ListConfigs(Folders)==Wanted;
}

static void TestUse(void)
{
	CHECK(!PressEnter()&&(Calls=="use a\n"));
	Open("a");
	CHECK(Press(MenuKey::Down)&&!ClickAnswer(0)&&(Calls=="use b\n"));
	Open("gone"); //Then the default one
	CHECK(IsList("")&&!PressEnter()&&(Calls=="use \n"));
	Open("a");
	const struct Area A=ValueArea(Make().Controls[0]);
	CHECK(Click(A.Left+5,A.Top+2*LINE_HEIGHT+5)&&!Click(A.Left+5,A.Top+2*LINE_HEIGHT+5,2)&&(Calls=="use b\n"));
	for(bool IsEscape: {true,false})
	{
		Open("b");
		CHECK(!(IsEscape?PressEscape():ClickAnswer(1))&&Calls.empty());
	}

	CanUse=false;
	Open("a");
	fs::remove(ConfigPath(Folders,"b"));
	CHECK(PressEnter()&&IsList("a",LSZ_BADCONFIG));
	CHECK(Press(MenuKey::Up)&&!IsList("",LSZ_BADCONFIG)); //The message is only for that one
}

static void TestNew(void)
{
	CHECK(ClickButton(LSZ_NEW)&&PressEnter());
	CHECK(HasConfigs({"a","b",LSZ_NEWCONFIG})&&(Read(LSZ_NEWCONFIG)=="default")&&IsList(LSZ_NEWCONFIG)&&Calls.empty());
	CHECK(ClickButton(LSZ_NEW)&&Type("é日")&&HasConfigs({"a","b",LSZ_NEWCONFIG,"é日"})&&IsList("é日"));
	for(bool IsEscape: {true,false})
	{
		CHECK(ClickButton(LSZ_NEW)&&(IsEscape?PressEscape():ClickAnswer(1))&&(ListConfigs(Folders).size()==4)&&!PressEscape());
		Open();
	}
}

static void TestLongName(void)
{
	for(const std::string& Letter: {std::string("n"),std::string("é"),std::string("日")})
	{
		const std::string Longest=Repeat(Letter,(BMAX_PATH-5)/Letter.size());
		CHECK(ClickButton(LSZ_NEW)&&Type(Repeat(Letter,2*BMAX_PATH))&&(Read(Longest)=="default"));
		CHECK(IsList(Longest));
		CHECK(ClickButton(LSZ_DELETE)&&ClickAnswer(YES)&&HasConfigs({"a","b"}));
	}
}

static void TestBadName(void)
{
	for(const char* szBad: {"",".","..","../x","a/x","a\\x","c:x","con","NUL.x","com1","x.","x "})
	{
		CHECK(ClickButton(LSZ_NEW)&&Type(szBad)&&HasConfigs({"a","b"})&&!DoesFileExist(FOLDER+"x.txt"));
		CHECK(PressEscape()&&!PressEscape()); //It was still the screen of the name
		Open("a");
	}
}

static void TestReplace(void)
{
	//Capitals do not make another name, and the old one stays
	for(const char* szSame: {"b","B"})
	{
		Write("b","2");
		Open("a");
		CHECK(ClickButton(LSZ_NEW)&&Type(szSame)&&(Read("b")=="2"));
		CHECK(PressEnter()&&(Read("b")=="2")); //Cancel is selected. It leads back to the name
		CHECK(ClickAnswer(0)&&ClickAnswer(YES)&&(Read("b")=="default")&&HasConfigs({"a","b"}));
		CHECK((Calls=="b > \n")&&IsList("b"));
	}
}

static void TestRename(void)
{
	CHECK(ClickButton(LSZ_RENAME)&&Type("c")&&HasConfigs({"b","c"})&&(Read("c")=="1"));
	CHECK((Calls=="a > c\n")&&IsList("c"));
	Calls.clear();
	CHECK(ClickButton(LSZ_RENAME)&&Type("C")&&HasConfigs({"b","C"})&&(Calls=="c > C\n")&&IsList("C"));

	Calls.clear();
	CHECK(ClickButton(LSZ_RENAME)&&Type("B")&&HasConfigs({"b","C"})&&ClickAnswer(YES));
	CHECK(HasConfigs({"b"})&&(Read("b")=="1")&&(Calls=="b > \nC > b\n")&&IsList("b"));
}

//Linux accepts two files that differ only in capitals. The player loses only the one that the question names
static void TestTwins(void)
{
#ifndef _WIN32
	for(const char* szOld: {"Night","night"})
	{
		const std::string Old=szOld,Other=Old=="Night"?"night":"Night";
		Write(Old,"old");
		Write(Other,"other");
		Open(Old);
		CHECK(ClickButton(LSZ_RENAME)&&PressEnter()&&(Read(Old)=="old")&&(Read(Other)=="other")&&IsList(Old)); //The same name
		Calls.clear();
		CHECK(ClickButton(LSZ_RENAME)&&Type(Other)&&(Read(Old)=="old")&&(Read(Other)=="other"));
		CHECK(ClickAnswer(YES)&&(Read(Old)=="none")&&(Read(Other)=="old"));
		CHECK((Calls==Other+" > \n"+Old+" > "+Other+"\n")&&IsList(Other));

		//A third way to write it
		Write(Old,"old");
		Open(Old);
		CHECK(ClickButton(LSZ_RENAME)&&Type("NIGHT")&&(Read(Old)=="old")&&ClickAnswer(YES)&&HasConfigs({"a","b",Other})&&(Read(Other)=="old"));

		//A new one
		Write(Old,"old");
		Open();
		CHECK(ClickButton(LSZ_NEW)&&Type(Other)&&ClickAnswer(YES)&&(Read(Old)=="old")&&(Read(Other)=="default"));
	}
#endif
}

static void TestDelete(void)
{
	CHECK(ClickButton(LSZ_DELETE)&&PressEnter()&&HasConfigs({"a","b"})&&IsList("a")==false);
	Open("a");
	CHECK(ClickButton(LSZ_DELETE)&&PressEscape()&&HasConfigs({"a","b"})&&Calls.empty());
	CHECK(ClickButton(LSZ_DELETE)&&ClickAnswer(YES)&&HasConfigs({"b"})&&(Calls=="a > \n")&&IsList(""));

	//Not the default one: both buttons are out of sight
	Write("","settings");
	CHECK(ClickButton(LSZ_DELETE)&&ClickAnswer(YES)==false);
	CHECK(Read("")=="settings");
	Open();
	CHECK(ClickButton(LSZ_RENAME)&&!PressEscape());
}

//Folders in place of the files stop each action, on all systems
static void TestFailure(void)
{
	fs::create_directories(FOLDER+"configs/c.txt/full");
	CHECK(ClickButton(LSZ_NEW)&&Type("c")&&HasConfigs({"a","b"})&&IsList("",LSZ_CONFIGKEPT));
	Open("a");
	CHECK(ClickButton(LSZ_RENAME)&&Type("c")&&HasConfigs({"a","b"})&&IsList("a",LSZ_CONFIGKEPT)&&Calls.empty());

	//Gone since the list was made
	CHECK(ClickButton(LSZ_RENAME));
	fs::remove(ConfigPath(Folders,"a"));
	CHECK(Type("d")&&HasConfigs({"b"})&&IsList("",LSZ_CONFIGKEPT)&&Calls.empty());
}

//Linux asks for rights on the folder, Windows on the file
static void TestProtected(void)
{
	const fs::path Kept=fs::u8path(FOLDER)/"configs";
	const fs::perms Before=fs::status(Kept).permissions();
	const auto SetRights=[&](bool IsProtected)
	{
#ifdef _WIN32
		fs::permissions(Kept/"a.txt",IsProtected?fs::perms::owner_read:fs::perms::owner_all);
#endif
		fs::permissions(Kept,IsProtected?fs::perms::owner_read|fs::perms::owner_exec:Before);
	};
	SetRights(true);
	FILE* F=OpenFile(FOLDER+"configs/trial","wb");
	if(F!=NULL) //The administrator may do all
	{
		fclose(F);
		SetRights(false);
		return;
	}
	CHECK(ClickButton(LSZ_DELETE)&&ClickAnswer(YES)&&HasConfigs({"a","b"})&&IsList("a",LSZ_CONFIGKEPT)&&Calls.empty());
	CHECK(ClickButton(LSZ_NEW)&&Type("c")&&HasConfigs({"a","b"})&&IsList("",LSZ_CONFIGKEPT));
	SetRights(false);
}

static void TestManyAndNone(void)
{
	fs::remove_all(FOLDER+"configs");
	Open("a");
	CHECK(IsList("")&&!PressEnter()&&(Calls=="use \n"));
	fs::create_directories(FOLDER+"configs");
	for(int c=100;c<400;c++)
	{
		Write(std::to_string(c),"");
	}
	Open("250");
	CHECK(Press(MenuKey::End)&&!PressEnter()&&(Calls=="use 399\n"));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestUse);
	RUN(TestNew);
	RUN(TestLongName);
	RUN(TestBadName);
	RUN(TestReplace);
	RUN(TestRename);
	RUN(TestTwins);
	RUN(TestDelete);
	RUN(TestFailure);
	RUN(TestProtected);
	RUN(TestManyAndNone);

	CloseDrawing();
	fs::remove_all(FOLDER);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
