//What the tables of scores show, and that nothing is deleted without a question
#include "ui/scoresscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"
#include "platform/files.h"
#include <filesystem>

namespace fs=std::filesystem;

static const char* const FOLDER="scoresscreen_test.tmp";
static const std::string PATH=std::string(FOLDER)+"/Scores.dat";
const int BACK=0,ORDER=1,ERASE=2; //Answers of the table
const int CANCEL=0,YES=1; //Of a question
static Menu TheMenu;
static struct GameRules Rules;

static void Save(const std::vector<SavedScore>& Scores)
{
	std::string Data;
	CHECK(AddScores(Data,Scores)&&SaveFileData(PATH,Data));
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	TheMenu.Step({{WindowEventType::Closed,""}});
	fs::remove_all(FOLDER);
	MakeFolder(FOLDER);
	Rules={};
	Rules.KillPoints=3;
	Rules.SuicidePoints=2;
}

static bool ClickAnswer(int Number)
{
	const struct Slot At=AnswerSlot(Number);
	return TheMenu.Step({{WindowEventType::MousePressed,"",1,At.Left+5,At.Top+5},{WindowEventType::MouseReleased,"",0,At.Left+5,At.Top+5}});
}

static std::vector<uint32_t> Pixels(void)
{
	TheMenu.Step({});
	return std::vector<uint32_t>(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
}

static std::vector<uint32_t> PixelsOf(const struct Screen& S)
{
	Menu Other;
	Other.Open(S);
	Other.Step({});
	return std::vector<uint32_t>(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
}

//The same picture as this screen
static bool IsShown(const struct Screen& S)
{
	const std::vector<uint32_t> Now=Pixels();
	return Now==PixelsOf(S);
}

static std::vector<std::string> LinesOf(ScoreOrder Order)
{
	return MakeAllScoresScreen(TheMenu,PATH,Rules,Order).Controls[0].Lines;
}

static void TestTable(void)
{
	Save({{"Ann",1,2,7},{"Émilie\t\n",0xffffffff,1,20},{"Bob",5,1,1}});
	const std::vector<std::string> ByPoints={"1: Bob\t13\t1\t5\t1","2: Ann\t-1\t7\t1\t2","3: Émilie  \t-5\t20\t4294967295\t1"};
	CHECK(LinesOf(ScoreOrder::ByPoints)==ByPoints);
	const std::vector<std::string> ByYield={"1: Bob\t13\t1\t5\t1","2: Ann\t-1\t7\t1\t2","3: Émilie  \t-5\t20\t4294967295\t1"};
	CHECK(LinesOf(ScoreOrder::ByYield)==ByYield);
	Save({{"long",10,0,10},{"short",5,0,1}});
	CHECK((LinesOf(ScoreOrder::ByPoints)[0].find("long")!=std::string::npos)&&(LinesOf(ScoreOrder::ByYield)[0].find("short")!=std::string::npos));
	CHECK(SplitCells(LSZ_SCOREHEAD).size()==SplitCells(ByPoints[0]).size());
}

static void TestOrders(void)
{
	Save({{"long",10,0,10},{"short",5,0,1}});
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	const std::vector<uint32_t> First=Pixels();
	CHECK(ClickAnswer(ORDER)&&IsShown(MakeAllScoresScreen(TheMenu,PATH,Rules,ScoreOrder::ByYield)));
	CHECK(ClickAnswer(ORDER)&&(Pixels()==First));
	CHECK(!ClickAnswer(BACK));
}

static void TestDelete(void)
{
	Save({{"Ann",1,2,7}});
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	CHECK(ClickAnswer(ERASE)&&ClickAnswer(CANCEL));
	const std::vector<uint32_t> Table=Pixels();
	CHECK(ClickAnswer(ERASE)&&(Pixels()!=Table));
	CHECK(ClickAnswer(CANCEL)&&(Pixels()==Table)&&DoesFileExist(PATH));
	CHECK(ClickAnswer(ERASE)&&TheMenu.Step({{WindowEventType::EnterKey,""}})&&(Pixels()==Table)); //Cancel is selected
	CHECK(ClickAnswer(ERASE)&&!ClickAnswer(YES)&&!DoesFileExist(PATH));
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	CHECK(!TheMenu.Step({{WindowEventType::EnterKey,""}})); //Only a message
}

static void TestDamaged(void)
{
	CHECK(SaveFileData(PATH,"damaged"));
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	CHECK(!TheMenu.Step({{WindowEventType::EnterKey,""}})&&DoesFileExist(PATH));
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	CHECK(!ClickAnswer(YES)&&!DoesFileExist(PATH));
}

//Linux asks for rights on the folder, Windows on the file
static void SetRights(fs::perms Rights)
{
#ifdef _WIN32
	fs::permissions(PATH,Rights);
#else
	fs::permissions(FOLDER,Rights);
#endif
}

static void TestNotDeleted(void)
{
	Save({{"Ann",1,2,7}});
	TheMenu.Open(MakeAllScoresScreen(TheMenu,PATH,Rules));
	SetRights(fs::perms::owner_read|fs::perms::owner_exec);
	const bool IsOpen=ClickAnswer(ERASE)&&ClickAnswer(YES);
	CHECK(IsOpen==DoesFileExist(PATH)); //A message tells it. The administrator may do all
	CHECK(!IsOpen||!TheMenu.Step({{WindowEventType::EnterKey,""}}));
	SetRights(fs::perms::owner_all);
}

//All lines come into view, and the numbers stay under their head
static void TestLongTable(void)
{
	std::vector<SavedScore> Scores;
	for(int s=0;s<100;s++)
	{
		struct SavedScore Score={"",uint32_t(1000-s),0,1};
		snprintf(Score.Name,sizeof(Score.Name),"player %d",s);
		Scores.push_back(Score);
	}
	Save(Scores);
	const struct Screen S=MakeAllScoresScreen(TheMenu,PATH,Rules);
	const struct Area Text=ValueArea(S.Controls[0]);
	CHECK(S.Controls[0].Place.Left+S.Controls[0].Columns.back()<Text.Left+Text.Width); //Beside the bar
	TheMenu.Open(S);
	const std::vector<uint32_t> Top=Pixels();
	TheMenu.Step({{WindowEventType::MenuKey,"",0,0,0,MenuKey::End}});
	CHECK(Pixels()!=Top);
	TheMenu.Step({{WindowEventType::MenuKey,"",0,0,0,MenuKey::Home}});
	CHECK(Pixels()==Top);
	TheMenu.Step({{WindowEventType::WheelTurned,"",50,300,200}});
	CHECK(Pixels()!=Top);
	CHECK(!TheMenu.Step({{WindowEventType::EnterKey,""}}));
}

static void TestAfterMatch(void)
{
	Save({{"Ann",1,2,7},{"Bob",5,1,1}});
	const struct Screen S=MakeScoresScreen(TheMenu,"title",{{"Cid",1,0,1}},Rules,PATH);
	CHECK((S.Title=="title")&&(S.Controls[0].Lines==std::vector<std::string>{"1: Cid\t3\t1\t1\t0"}));
	TheMenu.Open(S);
	CHECK(IsShown(S));
	CHECK(ClickAnswer(1)&&IsShown(MakeAllScoresScreen(TheMenu,PATH,Rules)));
	CHECK(ClickAnswer(BACK)&&!IsShown(MakeAllScoresScreen(TheMenu,PATH,Rules)));
	CHECK(!TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}}));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestTable);
	RUN(TestOrders);
	RUN(TestDelete);
	RUN(TestDamaged);
	RUN(TestNotDeleted);
	RUN(TestLongTable);
	RUN(TestAfterMatch);

	fs::remove_all(FOLDER);
	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
