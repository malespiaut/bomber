//Goes through each screen of the menus, in French and in English: all texts fit, and the keyboard
//reaches all controls. A new screen: add it to SCREENS
#include "drawntext.h"
#include "core/keyboard.h"
#include "samplescreen.h"
#include "ui/configsscreen.h"
#include "ui/controlsscreen.h"
#include "ui/controlview.h"
#include "ui/joinscreen.h"
#include "ui/messagesscreen.h"
#include "ui/optionsscreen.h"
#include "ui/pickscreen.h"
#include "ui/playersscreen.h"
#include "ui/questionscreen.h"
#include "ui/rulesscreen.h"
#include "ui/scoresscreen.h"
#include "ui/startscreen.h"
#include "ui/textline.h"
#include <filesystem>
#include <functional>

static struct SampleValues Values;
static Menu TheMenu;
static StartChoice Choice;
static struct PlayersSetup Players;
static bool IsReady;
static struct SETTINGS Options;
static bool IsConfirmed;

static struct Screen MakePlayers(int Min,int Max,const std::string& Name)
{
	struct SETTINGS Settings={};
	Players=ReadPlayers(Settings,Max);
	for(auto& szName: Players.Names)
	{
		CopyText(szName,sizeof(szName),Name.c_str());
	}
	const struct Screen S=MakePlayersScreen(TheMenu,Players,Min,Max,IsReady);
	for(const struct Control& C: S.Controls)
	{
		if(C.Label==LSZ_PLAY)
		{
			C.Act(); //A wrong name gives the text that asks for another one
		}
	}
	CHECK(!Players.Problem.empty());
	return S;
}

static struct Screen MakeOptionsOrNetwork(bool IsNetwork)
{
	Options.ENABLESON=Options.ENUMEVERY=1; //They put others out of sight
	const std::function<void(void)> Nothing=[]{};
	const struct OptionsLinks Links={Nothing,Nothing,Nothing};
	return IsNetwork?MakeNetworkScreen(TheMenu,Options,Options):MakeOptionsScreen(TheMenu,Options,Options,"",Links,IsConfirmed);
}

//Without any file, all are damaged
static struct Screen MakePick(bool IsSkin)
{
	const struct GameFolders Nowhere={"missing/","missing/",""};
	return IsSkin?MakeSkinsScreen(TheMenu,Nowhere,Options):MakeMapsScreen(TheMenu,Nowhere,Options);
}

static const std::string LONG_CONFIG=Repeat("W",BMAX_PATH-5);

static struct Screen MakeConfigs(const char* szProblem)
{
	const struct GameFolders Folders={"","screens_test.tmp/",""};
	MakeFolder(Folders.Saves);
	MakeFolder(Folders.Saves+"configs/");
	CHECK(SaveFileData(ConfigPath(Folders,LONG_CONFIG),""));
	return MakeConfigsScreen(TheMenu,Folders,{},LONG_CONFIG,szProblem);
}

static struct Screen MakeQuestion(const char* szQuestion,const char* szAction)
{
	return MakeQuestionScreen(TheMenu,szQuestion,LONG_CONFIG,szAction,[]{});
}

//One that gets lost, or a file without any
static struct Screen MakeAllScores(const std::string& Data,ScoreOrder Order=ScoreOrder::ByPoints)
{
	const char* const PATH="screens_test.tmp.dat";
	CHECK(SaveFileData(PATH,Data));
	const struct Screen S=MakeAllScoresScreen(TheMenu,PATH,{},Order);
	RemoveFile(PATH);
	return S;
}

static std::string ScoreData(void)
{
	std::string Data;
	CHECK(AddScores(Data,{{"a",1,2,3}}));
	return Data;
}

static char szAddress[BMAX_PATH],szGameName[BMAX_NAME];

static struct Screen MakeJoin(const char* szStatus)
{
	return MakeJoinScreen(TheMenu,szAddress,[]{},[szStatus](void) {return std::string(szStatus);});
}

//With the longest numbers
static struct Screen MakeJoinWith(const char* szFormat)
{
	static char szStatus[BMAX_PATH];
	snprintf(szStatus,sizeof(szStatus),szFormat,UINT16_MAX,UINT16_MAX);
	return MakeJoin(szStatus);
}

struct NamedScreen
{
	const char* szName;
	std::function<struct Screen(Language)> Make; //SetLanguage was called before
};

static const struct NamedScreen SCREENS[]={
	{"sample",[](Language L) {return MakeSample(L,TheMenu,Values);}},
	{"players without names",[](Language) {return MakePlayers(2,4,"");}},
	{"network players with long names",[](Language) {return MakePlayers(1,3,Repeat("W",4*BMAX_NAME));}},
	{"options",[](Language) {return MakeOptionsOrNetwork(false);}},
	{"network options",[](Language) {return MakeOptionsOrNetwork(true);}},
	{"rules",[](Language) {return MakeRulesScreen(TheMenu,Options.GO);}},
	{"no bonuses",[](Language) {return MakeBonusScreen(TheMenu,Options.GO);}},
	{"bonuses",[](Language)
	{
		std::fill(std::begin(Options.GO.BonusRepart),std::end(Options.GO.BonusRepart),255);
		return MakeBonusScreen(TheMenu,Options.GO);
	}},
	{"controls",[](Language)
	{
		memset(&Options.C,FindKey("Right GUI"),sizeof(Options.C)); //All have a warning
		return MakeControlsScreen(TheMenu,Options.C);
	}},
	{"controls of the game",[](Language)
	{
		memset(&Options.C,PLACE_F12,sizeof(Options.C));
		return MakeControlsScreen(TheMenu,Options.C);
	}},
	{"key",[](Language) {return MakeKeyScreen(TheMenu,Options.C,3,NUM_ACTIONS-1);}},
	{"skins",[](Language) {return MakePick(true);}},
	{"maps",[](Language) {return MakePick(false);}},
	{"damaged configuration",[](Language) {return MakeConfigs(LSZ_BADCONFIG);}},
	{"protected configuration",[](Language) {return MakeConfigs(LSZ_CONFIGKEPT);}},
	{"name of a configuration",[](Language) {return MakeConfigNameScreen(TheMenu,{},{},"");}},
	{"renamed configuration",[](Language)
	{
		const struct Screen S=MakeConfigNameScreen(TheMenu,{},{},"..");
		S.Controls[0].Act(); //Shows what is wrong with the name
		return S;
	}},
	{"deleted configuration",[](Language) {return MakeQuestion(LSZ_ASKDELETE,LSZ_DELETE);}},
	{"replaced configuration",[](Language) {return MakeQuestion(LSZ_ASKREPLACE,LSZ_REPLACE);}},
	{"settings that are not saved",[](Language) {return MakeMessageScreen(TheMenu,LSZ_OPTIONS,LSZ_CANTSAVE);}},
	{"old settings",[](Language) {return MakeMessageScreen(TheMenu,LSZ_DEFAULT,LSZ_OLDCONFIG);}},
	{"scores",[](Language) {return MakeScoresScreen(TheMenu,"",{{"a",1,2,3}},{},"");}},
	{"all scores",[](Language) {return MakeAllScores(ScoreData());}},
	{"all scores by yield",[](Language) {return MakeAllScores(ScoreData(),ScoreOrder::ByYield);}},
	{"damaged scores",[](Language) {return MakeAllScores("damaged");}},
	{"no scores",[](Language) {return MakeAllScores("BSCR");}},
	{"deleted scores",[](Language) {return MakeQuestionScreen(TheMenu,LSZ_DELSCF,"",LSZ_DELETE,[]{});}},
	{"messages",[](Language) {return MakeMessagesScreen(TheMenu,Options.TM,Options.TM);}},
	{"new network game",[](Language) {return MakeGameNameScreen(TheMenu,szGameName,IsReady);}},
	{"address of a game",[](Language) {return MakeJoin("");}},
	{"search of a game",[](Language) {return MakeJoin(LSZ_LOOKSFOR);}},
	{"bad address",[](Language) {return MakeJoin(LSZ_BADADDRESS);}},
	{"unknown computer",[](Language) {return MakeJoin(LSZ_NOCOMPUTER);}},
	{"no network",[](Language) {return MakeJoin(LSZ_NONETWORK);}},
	{"no game",[](Language) {return MakeJoin(LSZ_NOANSWER);}},
	{"game of another version",[](Language) {return MakeJoinWith(LSZ_OTHERVERSIONdd);}},
	{"full game",[](Language) {return MakeJoin(LSZ_DP_FULL);}},
	{"game without spectators",[](Language) {return MakeJoin(LSZ_NOSPECTATORS);}},
	{"game with too many spectators",[](Language) {return MakeJoin(LSZ_MANYSPECTATORS);}},
	{"refused for an unknown reason",[](Language) {return MakeJoin(LSZ_DP_CANTJOIN);}},
	{"host who left",[](Language) {return MakeJoin(LSZ_HOSTLEFT);}},
	{"excluded player",[](Language) {return MakeJoin(LSZ_DP_EJECTED);}},
	{"lost connection",[](Language) {return MakeJoin(LSZ_LINELOST);}},
	{"wrong message",[](Language) {return MakeJoin(LSZ_WRONGMESSAGE);}},
	{"host on another port",[](Language) {return MakeJoinWith(LSZ_OTHERPORTd);}},
	{"start",[](Language) {return MakeStartScreen(TheMenu,Choice,"v255.255.255.255",[]{},[]{});}},
};

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Values={};
}

static void CheckText(const std::string& Text,struct Area A,std::vector<std::string>& Problems)
{
	if(!IsUtf8(Text)||(GetTextWidth(Text)>A.Width)||(GetTextSize().Height>A.Height))
	{
		Problems.push_back("no room for \""+Text+"\"");
	}
}

static bool DoOverlap(struct Area A,struct Area B)
{
	return (A.Left<B.Left+B.Width)&&(B.Left<A.Left+A.Width)&&(A.Top<B.Top+B.Height)&&(B.Top<A.Top+A.Height);
}

//While the other one is selected
static bool IsHiddenBy(const struct Control& C,const struct Control& Other)
{
	return (Other.Type!=ControlType::Text)&&(DoOverlap(C.Place,FrameArea(Other))||DoOverlap(C.Place,MarkerArea(Other)));
}

//The lines of a list and what is typed are not looked at: they can have any length
static void CheckTexts(const struct Control& C,std::vector<std::string>& Problems)
{
	if(!C.Label.empty())
	{
		CheckText(C.Label,LabelArea(C),Problems);
	}
	if((C.Type==ControlType::Text)&&!C.Columns.empty())
	{
		const std::vector<std::string> Cells=SplitCells(C.GetText());
		CHECK(Cells.size()==C.Columns.size());
		for(size_t c=0;c<Cells.size();c++)
		{
			CheckText(Cells[c],CellArea(C,C.Place,c),Problems);
		}
	}
	else if((C.Type==ControlType::Text)&&(CountShown(C)==1))
	{
		CheckText(C.GetText(),ValueArea(C),Problems);
	}
	else if((C.Type==ControlType::Text)&&((int)WrapText(C.GetText(),ValueArea(C).Width).size()>CountShown(C)))
	{
		Problems.push_back("not enough lines for \""+C.GetText()+"\"");
	}
	if(C.Type==ControlType::NumberField)
	{
		CheckText(Repeat("0",C.MaxBytes),ValueArea(C),Problems);
	}
	for(size_t l=0;(C.Type==ControlType::Choice)&&(l<C.Lines.size());l++)
	{
		CheckText(C.Lines[l],ValueArea(C),Problems);
	}
}

static std::vector<std::string> FindProblems(const struct Screen& S)
{
	std::vector<std::string> Problems;
	CheckText(S.Title,TitleArea(),Problems);
	for(size_t c=0;c<S.Controls.size();c++)
	{
		const struct Control& C=S.Controls[c];
		const struct Area A=C.Place,Frame=FrameArea(C);
		CheckTexts(C,Problems);
		if((MarkerArea(C).Left<0)||(Frame.Left+Frame.Width>PICTURE_WIDTH)||(MarkerArea(C).Top<TitleArea().Top+TitleArea().Height)||(Frame.Top+Frame.Height>PICTURE_HEIGHT))
		{
			Problems.push_back("control "+std::to_string(c)+" leaves the picture");
		}
		for(size_t o=0;o<c;o++)
		{
			if(DoOverlap(A,S.Controls[o].Place))
			{
				Problems.push_back("control "+std::to_string(c)+" covers control "+std::to_string(o));
			}
			else if(IsHiddenBy(C,S.Controls[o])||IsHiddenBy(S.Controls[o],C))
			{
				Problems.push_back("no room for the frame and the player between controls "+std::to_string(o)+" and "+std::to_string(c));
			}
		}
	}

	TheMenu.Open(S);
	for(size_t c=0;c<S.Controls.size();c++)
	{
		if(S.Controls[c].Type==ControlType::Text)
		{
			continue;
		}
		TheMenu.Step({});
		if(ColorAt(S.Controls[c].Place.Left,S.Controls[c].Place.Top-1)!=SELECTED_COLOR)
		{
			Problems.push_back("the keyboard does not reach control "+std::to_string(c));
		}
		TheMenu.Step({{WindowEventType::MenuKey,"",0,0,0,MenuKey::Next}});
	}
	TheMenu.Step({{WindowEventType::Closed,""}});
	return Problems;
}

static void TestAllScreens(void)
{
	for(const Language L: {Language::French,Language::English})
	{
		SetLanguage(L);
		for(const struct NamedScreen& S: SCREENS)
		{
			for(const std::string& Problem: FindProblems(S.Make(L)))
			{
				printf("%s, %s: %s\n",S.szName,L==Language::French?"French":"English",Problem.c_str());
				CHECK(false);
			}
		}
	}
}

//The check itself must see what is wrong
static void TestProblemsFound(void)
{
	const std::string LONG="a text without enough room";
	int32_t Number=0;
	const auto Count=[&](const std::string& Title,const std::vector<Control>& Controls)
	{
		struct Screen S;
		S.Title=Title;
		S.Controls=Controls;
		return FindProblems(S).size();
	};
	CHECK(Count("title",{MakeText({100,100,300},LONG),MakeButton({100,130,300},LONG,[]{})})==0);
	CHECK(Count(Repeat(LONG,3),{})==1);
	CHECK(Count("title",{MakeLongText({100,100,150},2,LONG)})==0);
	for(const struct Control& C: {
		MakeText({100,100,100},LONG),
		MakeLongText({100,100,100},2,Repeat("word ",30)),
		MakeButton({100,100,100},LONG,[]{}),
		MakeCheckBox({100,100,100},LONG,Number),
		MakeSlider({100,100,300,100},LONG,0,1,Number),
		MakeNumberField({100,100,300},"a label without width",Number),
		MakeNumberField({100,100,80},"",Number),
		MakeChoice({100,100,100},"",{"yes",LONG},Number),
		MakeButton({10,100,100},"left",[]{}),
		MakeButton({600,100,100},"right",[]{}),
		MakeButton({100,10,100},"top",[]{}),
		MakeButton({100,470,100},"bottom",[]{})})
	{
		CHECK(Count("title",{C})==1);
	}
	CHECK(Count("title",{MakeButton({100,100,100},"one",[]{}),MakeButton({199,119,100},"two",[]{})})==1);

	//The player and the frame of a selected control hide no neighbour, in any order
	const auto Left=MakeText({100,100,100},"left");
	const auto CountRow=[&](int Free) {return Count("title",{Left,MakeCheckBox({200+Free,100,100},"right",Number)});};
	CHECK((CountRow(0)==1)&&(CountRow(36)==1)&&(CountRow(37)==0));
	CHECK(Count("title",{MakeButton({210,100,100},"right",[]{}),Left})==1);
	CHECK(Count("title",{MakeButton({100,100,100},"left",[]{}),MakeText({203,100,100},"right")})==1);
	CHECK(Count("title",{MakeButton({100,100,100},"left",[]{}),MakeText({205,100,100},"right")})==0);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestAllScreens);
	RUN(TestProblemsFound);

	std::filesystem::remove_all("screens_test.tmp");
	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
