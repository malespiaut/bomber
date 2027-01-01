//What each option changes, what it leads to, and what stays after OK, Cancel and the default values
#include "ui/optionsscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"

static Menu TheMenu;
static struct SETTINGS Settings,Defaults;
static struct OptionsLinks Links;
static std::string Opened; //By the links
static bool IsConfirmed,IsNetwork;

static struct Screen Make(void)
{
	return IsNetwork?MakeNetworkScreen(TheMenu,Settings,Defaults):MakeOptionsScreen(TheMenu,Settings,Defaults,"mine",Links,IsConfirmed);
}

static void Open(void)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(Make());
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Settings={};
	LimitSettings(&Settings);
	strcpy(Settings.szLanguage,"system");
	strcpy(Settings.Nom[0],"Zoé");
	Settings.ENABLESON=Settings.ENUMEVERY=1; //All options are in sight
	Defaults=Settings;
	Opened="";
	Links={[]{Opened+="skins ";},[]{Opened+="maps ";},[]{Opened+="configs ";}};
	IsConfirmed=IsNetwork=false;
	Open();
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

static bool PressEscape(void)
{
	return TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}});
}

static int Find(const std::string& Label)
{
	const std::vector<Control> Controls=Make().Controls;
	for(size_t c=0;c<Controls.size();c++)
	{
		if(Controls[c].Label==Label)
		{
			return c;
		}
	}
	printf("no \"%s\"\n",Label.c_str());
	CHECK(false);
	return 0;
}

static struct Control Part(const std::string& Label)
{
	static struct Screen Held; //Its controls can use values that go away with it
	Held=Make();
	return Held.Controls[Find(Label)];
}

struct Box
{
	const char* const* pLabel;
	int32_t SETTINGS::*pValue;
	bool IsReversed;
};

static const struct Box BOXES[]={
	{&LSZ_FULLSCREEN,&SETTINGS::DBGMODE,true},{&LSZ_VSYNC,&SETTINGS::VSYNC,false},{&LSZ_SOUND,&SETTINGS::ENABLESON,false},
	{&LSZ_STEREO,&SETTINGS::HISOUND,false},{&LSZ_TEAMBOMBS,&SETTINGS::BOMBTCOLOR,false},{&LSZ_TEAMPLAYERS,&SETTINGS::PLAYERTCOLOR,false},
};

static const struct Box NETWORK_BOXES[]={
	{&LSZ_SPECTATORS,&SETTINGS::ALLOWSPECTATORS,false},{&LSZ_NEXTHOST,&SETTINGS::MIGRATEHOST,false},{&LSZ_SHOWPING,&SETTINGS::SHOWPING,false},
	{&LSZ_SENDSKINS,&SETTINGS::TELSVR,false},{&LSZ_GETSKINS,&SETTINGS::TELCLNT,false},{&LSZ_HOSTSKIN,&SETTINGS::LOADSKIN,false},
	{&LSZ_DPPROTOCOL,&SETTINGS::USEDPPROTO,false},{&LSZ_ASYNCSEARCH,&SETTINGS::ASYNCENUM,false},{&LSZ_REPEATSEARCH,&SETTINGS::ENUMEVERY,false},
};

static bool IsSame(const struct SETTINGS& A,const struct SETTINGS& B)
{
	return SettingsToText(A)==SettingsToText(B);
}

//Each box changes its own option and nothing else
template<size_t Count> static void CheckBoxes(const struct Box (&Boxes)[Count],bool IsOnNetwork)
{
	for(const struct Box& B: Boxes)
	{
		for(const int Old: {0,1})
		{
			Setup();
			IsNetwork=IsOnNetwork;
			Settings.*B.pValue=Old;
			Open();
			struct SETTINGS Expected=Settings;
			CHECK((Part(*B.pLabel).GetNumber()!=0)==((Old!=0)!=B.IsReversed));
			Click(Part(*B.pLabel).Place);
			CHECK(!Click(Part(LSZ_OK).Place));
			Expected.*B.pValue=!Old;
			CHECK(IsSame(Settings,Expected));
			CHECK(IsConfirmed==!IsOnNetwork);
		}
	}
}

static void TestBoxes(void)
{
	CheckBoxes(BOXES,false);
	CheckBoxes(NETWORK_BOXES,true);
}

static void TestLanguage(void)
{
	for(const char* szLanguage: {"fr","en","system"})
	{
		Click(MoreArea(Part(LSZ_LANGUAGE)));
		CHECK(strcmp(Settings.szLanguage,szLanguage)==0);
	}
	strcpy(Settings.szLanguage,"de"); //From a file
	CHECK(Part(LSZ_LANGUAGE).GetNumber()==0);
}

//Numbers go back into their limits
static void TestNumbers(void)
{
	Press(MenuKey::Next,8); //The rounds of a map
	TheMenu.Step({{WindowEventType::Letters,"250"}});
	Press(MenuKey::Next);
	CHECK(Settings.MAPDELAY==99);
	const struct Area Volume=Part(LSZ_VOLUME).Place;
	Click({Volume.Left+Volume.Width-1,Volume.Top,1,Volume.Height});
	CHECK(Settings.Volume==MAX_VOLUME);
	Press(MenuKey::Left,30);
	CHECK(Settings.Volume==MIN_VOLUME);

	IsNetwork=true;
	Open();
	Click(ValueArea(Part(LSZ_BLOCKSIZE)));
	TheMenu.Step({{WindowEventType::Letters,"1"}});
	Click(ValueArea(Part(LSZ_SEARCHTIME)));
	TheMenu.Step({{WindowEventType::Letters,"999999999"}});
	Click(LessArea(Part(LSZ_CONNECTION)));
	CHECK(!Click(Part(LSZ_OK).Place));
	CHECK((Settings.FILE_BLOCK_SIZE==MIN_FILE_BLOCK)&&(Settings.TEVERY==99999)&&(Settings.NET_TOUT==4));
}

static void TestOutOfSight(void)
{
	Click(Part(LSZ_SOUND).Place);
	CHECK(!IsInView(Part(LSZ_STEREO))&&!IsInView(Part(LSZ_VOLUME))&&IsInView(Part(LSZ_VSYNC)));
	IsNetwork=true;
	Settings.ENUMEVERY=0;
	CHECK(!IsInView(Part(LSZ_SEARCHTIME)));
}

static void TestLinks(void)
{
	CHECK(Make().Title.find("mine")!=std::string::npos);
	for(const char* szLabel: {LSZ_SKINS,LSZ_MAPS,LSZ_CONFIGS})
	{
		CHECK(Click(Part(szLabel).Place));
	}
	CHECK(Opened=="skins maps configs ");
}

//With OK on both screens, or not at all: whoever opens the options gives them back too
static void TestOtherScreens(void)
{
	Settings.GO.SIMULBOMB=2;
	CHECK(Click(Part(LSZ_RULES).Place));
	Press(MenuKey::Right);
	CHECK(Click(Part(LSZ_OK).Place)&&(Settings.GO.NBBOMB==1));
	CHECK(Click(Part(LSZ_CONTROLS).Place));
	CHECK(Click(Part(LSZ_DEFAULT).Place)&&(Settings.C.Keys[0][0]==0)&&Click(Part(LSZ_OK).Place));
	CHECK(Settings.C.Keys[0][0]!=0);
	strcpy(Defaults.TM.F8TxtMsg,"default");
	Open();
	CHECK(Click(Part(LSZ_MESSAGES).Place)&&TheMenu.Step({{WindowEventType::Letters,"hello"}})&&Click(Part(LSZ_OK).Place));
	CHECK((strcmp(Settings.TM.F1TxtMsg,"hello")==0)&&(Settings.TM.F8TxtMsg[0]=='\0'));
	CHECK(Click(Part(LSZ_MESSAGES).Place)&&Click(Part(LSZ_DEFAULT).Place)&&Click(Part(LSZ_OK).Place));
	CHECK(strcmp(Settings.TM.F8TxtMsg,"default")==0);
	CHECK(!Click(Part(LSZ_OK).Place)&&IsConfirmed);
}

//Its values come to the settings with OK only, and leave the others alone
static void TestNetwork(void)
{
	CHECK(Click(Part(LSZ_NETWORK).Place));
	const struct SETTINGS Before=Settings;
	Press(MenuKey::Previous);
	TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_SPACE}}); //The default values
	Press(MenuKey::Next);
	TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_SPACE}}); //The first option
	CHECK(PressEscape()&&IsSame(Settings,Before));

	CHECK(Click(Part(LSZ_NETWORK).Place));
	TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_SPACE}});
	Settings.DBGMODE=!Settings.DBGMODE; //Alt+Enter
	Press(MenuKey::Previous,3);
	CHECK(TheMenu.Step({{WindowEventType::EnterKey,""}}));
	CHECK((Settings.ALLOWSPECTATORS!=Before.ALLOWSPECTATORS)&&(Settings.DBGMODE!=Before.DBGMODE));
	CHECK(!IsConfirmed);
}

static void TestCancelled(void)
{
	CHECK(!PressEscape()&&!IsConfirmed);
	Open();
	CHECK(!Click(Part(LSZ_CANCEL).Place)&&!IsConfirmed);
	Open();
	CHECK(!TheMenu.Step({{WindowEventType::Closed,""}})&&!IsConfirmed);
}

//Only what the screen shows
static void TestDefaults(void)
{
	for(const bool Network: {false,true})
	{
		Setup();
		IsNetwork=Network;
		struct SETTINGS Expected=Settings;
		Settings.GO.NBMINE=Expected.GO.NBMINE=3;
		strcpy(Settings.Nom[0],"other");
		strcpy(Expected.Nom[0],"other");
		for(const struct Box& B: BOXES)
		{
			Settings.*B.pValue=1;
			if(Network)
			{
				Expected.*B.pValue=1;
			}
		}
		for(const struct Box& B: NETWORK_BOXES)
		{
			Settings.*B.pValue=0;
			if(!Network)
			{
				Expected.*B.pValue=0;
			}
		}
		Settings.MAPDELAY=Network?0:5;
		Settings.Volume=Network?Expected.Volume:9000;
		Settings.TEVERY=Network?600:Expected.TEVERY;
		strcpy(Settings.szLanguage,Network?"system":"en");
		Open();
		CHECK(!IsSame(Settings,Expected));
		CHECK(Click(Part(LSZ_DEFAULT).Place));
		CHECK(!Click(Part(LSZ_OK).Place));
		CHECK(IsSame(Settings,Expected));
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestBoxes);
	RUN(TestLanguage);
	RUN(TestNumbers);
	RUN(TestOutOfSight);
	RUN(TestLinks);
	RUN(TestOtherScreens);
	RUN(TestNetwork);
	RUN(TestCancelled);
	RUN(TestDefaults);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
