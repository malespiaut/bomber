//How a player chooses his keys, and what warns him
#include "ui/controlsscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"
#include "ui/keytext.h"

static Menu TheMenu;
static struct Controls Keys;
static struct Screen Shown; //A copy of what is open: it shows the same keys

static void Open(void)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	Shown=MakeControlsScreen(TheMenu,Keys);
	TheMenu.Open(Shown);
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	SetLanguage(Language::English);
	SetDefaultControls(&Keys);
	Open();
}

static size_t FindPart(const std::string& Label)
{
	for(size_t c=0;c<Shown.Controls.size();c++)
	{
		if(Shown.Controls[c].Label==Label)
		{
			return c;
		}
	}
	printf("no \"%s\"\n",Label.c_str());
	CHECK(false);
	return 0;
}

static bool ClickAt(struct Area A)
{
	const int X=A.Left+A.Width/2,Y=A.Top+A.Height/2;
	return TheMenu.Step({{WindowEventType::MousePressed,"",1,X,Y},{WindowEventType::MouseReleased,"",0,X,Y}});
}

static bool Click(const char* szLabel)
{
	return ClickAt(Shown.Controls[FindPart(szLabel)].Place);
}

static bool Tap(int Place)
{
	return TheMenu.Step({{WindowEventType::KeyPressed,"",Place},{WindowEventType::KeyReleased,"",Place}});
}

static void SelectPlayer(int Player)
{
	Shown.Controls[FindPart(LSZ_KEYSOF)].SetNumber(Player);
}

static std::string KeyShown(const char* szAction)
{
	return Shown.Controls[FindPart(szAction)+1].GetText();
}

static std::string Warning(const char* szAction)
{
	return Shown.Controls[FindPart(szAction)+2].GetText();
}

static bool HasKeys(const struct Controls& Expected)
{
	return memcmp(&Keys,&Expected,sizeof(Keys))==0;
}

static void TestChosen(void)
{
	struct Controls Expected=Keys;
	Expected.Keys[0][0]=FindKey("W");
	Expected.Keys[3][6]=PLACE_RETURN;
	CHECK(KeyShown(LSZ_ACTIONUP)=="E");
	Click(LSZ_ACTIONUP);
	Tap(FindKey("W"));
	CHECK(KeyShown(LSZ_ACTIONUP)=="W");
	SelectPlayer(3);
	CHECK((KeyShown(LSZ_ACTIONUP)=="Up arrow")&&(KeyShown(LSZ_ACTIONFAKE)=="Home"));
	Click(LSZ_ACTIONFAKE);
	Tap(PLACE_RETURN);
	CHECK(KeyShown(LSZ_ACTIONFAKE)=="Enter");
	CHECK(!Click(LSZ_OK)&&HasKeys(Expected));
}

static void TestKept(void)
{
	const struct Controls Before=Keys;
	Click(LSZ_ACTIONUP);
	CHECK(Tap(PLACE_ESCAPE)&&(KeyShown(LSZ_ACTIONUP)=="E"));

	//Without a name in the settings file: it goes on waiting
	Click(LSZ_ACTIONUP);
	for(const int Place: {0,102,256+8,511})
	{
		Tap(Place);
	}
	CHECK(KeyShown(LSZ_ACTIONUP)=="E");
	Tap(FindKey("W"));
	CHECK(KeyShown(LSZ_ACTIONUP)=="W");
	CHECK(!Click(LSZ_CANCEL)&&HasKeys(Before));

	Open();
	Click(LSZ_ACTIONUP);
	Tap(FindKey("W"));
	CHECK(!Tap(PLACE_ESCAPE)&&HasKeys(Before));
}

static void TestWarnings(void)
{
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		SelectPlayer(p);
		for(const char* szAction: {LSZ_ACTIONUP,LSZ_ACTIONDOWN,LSZ_ACTIONLEFT,LSZ_ACTIONRIGHT,LSZ_ACTIONBOMB,LSZ_BONUSREMOTE,LSZ_ACTIONFAKE})
		{
			CHECK(Warning(szAction).empty());
		}
	}
	SelectPlayer(0);
	const struct {const char* szKey; const char* szWarning;} CASES[]={
		{"D","Also: player 1, Down"},{"Delete","Also: player 4, Detonator"},{"F8",LSZ_KEYOFGAME},{"W",""}};
	for(const auto& C: CASES)
	{
		Click(LSZ_ACTIONUP);
		Tap(FindKey(C.szKey));
		CHECK(Warning(LSZ_ACTIONUP)==C.szWarning);
		CHECK(Warning(LSZ_ACTIONDOWN)==(C.szKey==std::string("D")?"Also: player 1, Up":""));
	}

	//Two actions without a key do not share one
	Keys.Keys[0][0]=Keys.Keys[0][1]=0;
	Open();
	CHECK(Warning(LSZ_ACTIONUP).empty()&&KeyShown(LSZ_ACTIONUP).empty());
}

//For all players
static void TestDefaults(void)
{
	const struct Controls Expected=Keys;
	memset(&Keys,FindKey("X"),sizeof(Keys));
	Open();
	CHECK(Click(LSZ_DEFAULT)&&(KeyShown(LSZ_ACTIONUP)=="E"));
	CHECK(!Click(LSZ_OK)&&HasKeys(Expected));
}

static void TestNamesFit(void)
{
	const struct Area Room=ValueArea(Shown.Controls[FindPart(LSZ_ACTIONUP)+1]);
	for(const Language L: {Language::French,Language::English})
	{
		SetLanguage(L);
		for(int p=0;p<256;p++)
		{
			const std::string Text=KeyText(p);
			if(GetTextWidth(Text)>Room.Width)
			{
				printf("no room for \"%s\"\n",Text.c_str());
				CHECK(false);
			}
		}
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestChosen);
	RUN(TestKept);
	RUN(TestWarnings);
	RUN(TestDefaults);
	RUN(TestNamesFit);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
