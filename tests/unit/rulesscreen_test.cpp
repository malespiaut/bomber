//What each rule and each chance of a bonus changes, their limits and their total
#include "ui/rulesscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"

static Menu TheMenu;
static struct GameOptions Rules;
static bool IsBonus;

static struct Screen Make(void)
{
	return IsBonus?MakeBonusScreen(TheMenu,Rules):MakeRulesScreen(TheMenu,Rules);
}

static void Open(bool Bonus)
{
	IsBonus=Bonus;
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(Make());
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	SetLanguage(Language::English);
	SetDefaultGameOptions(&Rules);
	Open(false);
}

static struct Control Part(const std::string& Label)
{
	static struct Screen Held; //Its controls use values that go away with it
	Held=Make();
	for(const struct Control& C: Held.Controls)
	{
		if(C.Label==Label)
		{
			return C;
		}
	}
	printf("no \"%s\"\n",Label.c_str());
	CHECK(false);
	return Held.Controls[0];
}

static bool Click(struct Area A)
{
	const int X=A.Left+A.Width/2,Y=A.Top+A.Height/2;
	return TheMenu.Step({{WindowEventType::MousePressed,"",1,X,Y},{WindowEventType::MouseReleased,"",0,X,Y}});
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static void Type(const char* szLabel,const std::string& Number)
{
	Click(ValueArea(Part(szLabel)));
	TheMenu.Step({{WindowEventType::Letters,Number}});
}

static bool IsSame(const struct GameOptions& A,const struct GameOptions& B)
{
	return memcmp(&A,&B,sizeof(A))==0;
}

//Typed: what the player writes. Expected: the rule that changes, with its new value
template<class T> static void CheckNumber(const char* szLabel,const std::string& Typed,T GameOptions::*pRule,T Value)
{
	Setup();
	struct GameOptions Expected=Rules;
	Expected.*pRule=Value;
	Type(szLabel,Typed);
	CHECK(Click(Part(LSZ_OK).Place)==false);
	CHECK(IsSame(Rules,Expected));
}

static void TestNumbers(void)
{
	CheckNumber<uint8_t>(LSZ_STARTBOMBS,"3",&GameOptions::NBBOMB,3);
	CheckNumber<uint8_t>(LSZ_STARTMINES,"2",&GameOptions::NBMINE,2);
	CheckNumber<uint8_t>(LSZ_STARTREACH,"5",&GameOptions::NBBLAST,5);
	CheckNumber<uint8_t>(LSZ_MOSTBOMBS,"12",&GameOptions::SIMULBOMB,12);
	CheckNumber<uint8_t>(LSZ_CRATES,"80",&GameOptions::BLOC_COND,80);
	CheckNumber<uint8_t>(LSZ_KILLPOINTS,"4",&GameOptions::MORTPNT,4);
	CheckNumber<uint8_t>(LSZ_SUICIDEPOINTS,"0",&GameOptions::AKPNT,0);
	CheckNumber<uint32_t>(LSZ_REVERSEDTIME,"20",&GameOptions::REV_TOUT,20000);
	CheckNumber<uint32_t>(LSZ_FUSETIME,"30",&GameOptions::MCH_TOUT,30000);
	CheckNumber<uint32_t>(LSZ_SUDDENDEATHTIME,"60",&GameOptions::SDDEATH_TOUT,60000);
}

static void TestLimits(void)
{
	CheckNumber<uint8_t>(LSZ_STARTBOMBS,"99",&GameOptions::NBBOMB,10); //The most at once
	CheckNumber<uint8_t>(LSZ_STARTMINES,"999",&GameOptions::NBMINE,8);
	CheckNumber<uint8_t>(LSZ_STARTREACH,"0",&GameOptions::NBBLAST,1);
	CheckNumber<uint8_t>(LSZ_CRATES,"999",&GameOptions::BLOC_COND,100);
	CheckNumber<uint32_t>(LSZ_SUDDENDEATHTIME,"9999999",&GameOptions::SDDEATH_TOUT,1000000);
	CheckNumber<uint32_t>(LSZ_REVERSEDTIME,"9999999",&GameOptions::REV_TOUT,UINT32_MAX);

	//A time of a file, with a part of a second, stays
	Rules.REV_TOUT=1500;
	Open(false);
	CHECK(!Click(Part(LSZ_OK).Place)&&(Rules.REV_TOUT==1500));
}

static void TestBoxes(void)
{
	const struct {const char* szLabel; int32_t GameOptions::*pRule;} BOXES[]={
		{LSZ_NUCLEARTAKES,&GameOptions::RETNUCL},{LSZ_NUCLEARREMOVES,&GameOptions::DISPRETNUCL},{LSZ_NORMALENDS,&GameOptions::CANREV}};
	for(const auto& B: BOXES)
	{
		Setup();
		struct GameOptions Expected=Rules;
		Expected.*B.pRule=Expected.*B.pRule==0;
		Click(Part(B.szLabel).Place);
		CHECK(!Click(Part(LSZ_OK).Place)&&IsSame(Rules,Expected));
	}
	Setup();
	Click(LessArea(Part(LSZ_BOTLEVEL)));
	CHECK(!Click(Part(LSZ_OK).Place)&&(Rules.BOTLEVEL==2));
}

static std::string Total(void)
{
	return Make().Controls.back().GetText();
}

//In the order of the screen
static const uint8_t BONUSES[]={0,3,4,5,6,7,8,9,10,11,12,14,15,16};

static void TestChances(void)
{
	Open(true);
	for(size_t b=0;b<std::size(BONUSES);b++)
	{
		TheMenu.Step({{WindowEventType::Letters,std::to_string(b+1)}});
		Press(MenuKey::Next);
	}
	CHECK(!TheMenu.Step({{WindowEventType::EnterKey,""}}));
	for(size_t b=0;b<std::size(BONUSES);b++)
	{
		CHECK(Rules.BonusRepart[BONUSES[b]]==b+1);
	}
	CHECK(Total().find("Total: 105.")==0);
}

//The menu shows it after each change, before OK
static void TestTotal(void)
{
	IsBonus=true;
	const struct Screen S=Make();
	const auto TotalNow=S.Controls.back().GetText;
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(S);
	CHECK(TotalNow().find("Total: 422.")==0);
	Press(MenuKey::Right);
	CHECK(TotalNow().find("Total: 423.")==0);
	TheMenu.Step({{WindowEventType::Letters,"999"}});
	Press(MenuKey::Next);
	CHECK(TotalNow().find("Total: 527.")==0); //255 at most
	for(size_t b=0;b<std::size(BONUSES);b++)
	{
		Type(S.Controls[b].Label.c_str(),"0");
	}
	Press(MenuKey::Next);
	CHECK(TotalNow()==LSZ_CHANCETOTALZERO);
	CHECK(Rules.BonusRepart[0]==150);
}

//The chances are a part of the rules: they count when both screens end with OK
static void TestBothScreens(void)
{
	const struct GameOptions Before=Rules;
	const struct Area BonusButton=Part(LSZ_BONUSCHANCES).Place,Ok=Part(LSZ_OK).Place,Cancel=Part(LSZ_CANCEL).Place;
	const auto AddChance=[](void) {Press(MenuKey::Right);};
	Click(BonusButton);
	AddChance();
	CHECK(TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}}));
	CHECK(!Click(Ok)&&IsSame(Rules,Before));

	Open(false);
	Click(BonusButton);
	AddChance();
	CHECK(Click(Ok));
	CHECK(!Click(Cancel)&&IsSame(Rules,Before));

	Open(false);
	Click(BonusButton);
	AddChance();
	CHECK(Click(Ok)&&!Click(Ok)&&(Rules.BonusRepart[0]==151));
}

//Each screen has its own. The teams are on the screen of the players
static void TestDefaults(void)
{
	Rules.NBMINE=3;
	Rules.REV_TOUT=1000;
	Rules.CANREV=1;
	Rules.TEAM1=RED_TEAM;
	Rules.BonusRepart[3]=7;
	struct GameOptions Expected;
	SetDefaultGameOptions(&Expected);
	Expected.TEAM1=RED_TEAM;
	Expected.BonusRepart[3]=7;
	Open(false);
	CHECK(Click(Part(LSZ_DEFAULT).Place)&&!Click(Part(LSZ_OK).Place));
	CHECK(IsSame(Rules,Expected));
	Expected.BonusRepart[3]=50;
	Open(true);
	CHECK(Click(Part(LSZ_DEFAULT).Place)&&!Click(Part(LSZ_OK).Place));
	CHECK(IsSame(Rules,Expected));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestNumbers);
	RUN(TestLimits);
	RUN(TestBoxes);
	RUN(TestChances);
	RUN(TestTotal);
	RUN(TestBothScreens);
	RUN(TestDefaults);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
