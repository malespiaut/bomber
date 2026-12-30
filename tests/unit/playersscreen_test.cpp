//What the player chooses, what is kept of it, and what he must change
#include "ui/playersscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"

static Menu TheMenu;
static struct SETTINGS Settings;
static struct PlayersSetup Players;
static bool IsReady;

//The controls of a player. Those of the first one come after the number of players
enum PlayerPart
{
	PART_NAME,
	PART_KIND,
	PART_TEAM,
	NUM_PARTS
};

static void Open(int Min,int Max)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	IsReady=false;
	TheMenu.Open(MakePlayersScreen(TheMenu,Players,Min,Max,IsReady));
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Settings={};
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		sprintf(Settings.Nom[p],"name %d",p+1);
	}
	Players=ReadPlayers(Settings,4);
	Open(2,4);
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static bool Click(int X,int Y)
{
	return TheMenu.Step({{WindowEventType::MousePressed,"",1,X,Y},{WindowEventType::MouseReleased,"",0,X,Y}});
}

static struct Control Part(int Player,PlayerPart Which)
{
	return MakePlayersScreen(TheMenu,Players,2,4,IsReady).Controls[1+Player*NUM_PARTS+Which];
}

static bool ClickButton(const char* szLabel)
{
	for(const struct Control& C: MakePlayersScreen(TheMenu,Players,2,4,IsReady).Controls)
	{
		if(C.Label==szLabel)
		{
			return Click(C.Place.Left+C.Place.Width/2,C.Place.Top+C.Place.Height/2);
		}
	}
	CHECK(false);
	return false;
}

static void SetName(int Player,const std::string& Name)
{
	CopyText(Players.Names[Player],sizeof(Players.Names[Player]),Name.c_str());
}

static void TestKeyboard(void)
{
	Press(MenuKey::Next);
	Press(MenuKey::End);
	TheMenu.Step({{WindowEventType::Letters,"é"}});
	Press(MenuKey::Next);
	Press(MenuKey::Right);
	Press(MenuKey::Next);
	Press(MenuKey::Right,2);
	CHECK(strcmp(Players.Names[0],"name 1é")==0);
	CHECK((Players.AreBots[0]==1)&&(Players.Teams[0]==BLUE_TEAM));
	Press(MenuKey::Previous,3);
	Press(MenuKey::Left,2);
	CHECK(Players.Count==2);

	//The players 3 and 4 are out of sight now
	Press(MenuKey::Next,2*NUM_PARTS+1);
	TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_SPACE}});
	CHECK(Players.SavesScores==1);
	Press(MenuKey::Next);
	CHECK(!TheMenu.Step({{WindowEventType::EnterKey,""}})&&IsReady);
}

static void TestMouse(void)
{
	const struct Area Kind=MoreArea(Part(3,PART_KIND)),Team=MoreArea(Part(3,PART_TEAM));
	Click(Kind.Left+1,Kind.Top+1);
	Click(Team.Left+1,Team.Top+1);
	CHECK((Players.AreBots[3]==1)&&(Players.Teams[3]==RED_TEAM));
	CHECK(!ClickButton(LSZ_PLAY)&&IsReady);
	Open(2,4);
	CHECK(!ClickButton(LSZ_BACK)&&!IsReady);
}

static void TestCounts(void)
{
	Players.Count=4;
	Open(1,3);
	CHECK(Players.Count==3);
	Press(MenuKey::Left,5);
	CHECK(Players.Count==1);
	Press(MenuKey::Right,5);
	CHECK(Players.Count==3);
	Players.Count=1;
	Open(2,4);
	CHECK(Players.Count==2);
}

static void CheckProblem(int Player,const std::string& Name,const std::string& Expected)
{
	Setup();
	SetName(Player,Name);
	CHECK(ClickButton(LSZ_PLAY)==!Expected.empty());
	CHECK(IsReady==Expected.empty());
	if(Players.Problem!=Expected)
	{
		printf("\"%s\"\n",Players.Problem.c_str());
		CHECK(false);
	}
}

static void TestNames(void)
{
	SetLanguage(Language::English);
	const std::string LONGEST=Repeat("é",(BMAX_NAME-1)/2)+"a";
	CheckProblem(0,LONGEST,"");
	CheckProblem(0,"name 2","");
	CheckProblem(1,"","Player 2: write a name.");
	CheckProblem(3,"   ","Player 4: write a name.");
	CheckProblem(2,LONGEST+"b","Player 3: this name is too long. Letters to remove: 1");
	CheckProblem(2,LONGEST+"éé","Player 3: this name is too long. Letters to remove: 2");

	//The text goes away with the next change
	Press(MenuKey::Previous,1+2*NUM_PARTS);
	Press(MenuKey::End);
	CHECK(!Players.Problem.empty());
	TheMenu.Step({{WindowEventType::EraseKey,""}});
	CHECK(Players.Problem.empty());
	TheMenu.Step({{WindowEventType::EraseKey,""}});
	CHECK(!ClickButton(LSZ_PLAY)&&IsReady);

	//Nobody sees the name of a player who does not play
	Setup();
	SetName(3,"");
	Players.Count=3;
	CHECK(!ClickButton(LSZ_PLAY)&&IsReady);
}

static void TestKept(void)
{
	Settings.GO.TEAM1=NUM_TEAMS+1; //From a file
	Settings.GO.TEAM4=RED_TEAM;
	Settings.IsIA[1]=7;
	Players=ReadPlayers(Settings,3);
	CHECK((Players.Teams[0]==VOID_TEAM)&&(Players.Teams[3]==RED_TEAM)&&(Players.AreBots[1]==1));

	SetName(0,"new");
	SetName(1," ");
	SetName(2,Repeat("a",BMAX_NAME));
	Players.SavesScores=1;
	KeepPlayers(Players,Settings);
	CHECK(strcmp(Settings.Nom[0],"new")==0);
	CHECK((strcmp(Settings.Nom[1],"name 2")==0)&&(strcmp(Settings.Nom[2],"name 3")==0));
	CHECK((Settings.IsIA[1]==1)&&(Settings.SAVESCORES==1)&&(Settings.GO.TEAM4==RED_TEAM));
	CHECK(!Settings.GO.TEAMPLAY); //The only one in a team does not play

	Players.Count=4;
	KeepPlayers(Players,Settings);
	CHECK(Settings.GO.TEAMPLAY);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestKeyboard);
	RUN(TestMouse);
	RUN(TestCounts);
	RUN(TestNames);
	RUN(TestKept);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
