//What each way through the start screen leads to
#include "ui/startscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"

static Menu TheMenu;
static StartChoice Choice;
static int NbOptions,NbScores;

const StartChoice NOTHING=StartChoice(-1);

static struct Screen Make(void)
{
	return MakeStartScreen(TheMenu,Choice,"v1.0.2.7",[](void) {NbOptions++;},[](void) {NbScores++;});
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp")&&LoadLogo(DATA_FOLDER "logo.bmp"));
	TheMenu.Step({{WindowEventType::Closed,""}});
	Choice=NOTHING;
	NbOptions=NbScores=0;
	TheMenu.Open(Make());
}

static const struct {const char* const* pLabel; StartChoice Leads;} BUTTONS[]={
	{&LSZ_LOCALGAME,StartChoice::LocalGame},{&LSZ_CREATEGAME,StartChoice::CreateGame},{&LSZ_JOINGAME,StartChoice::JoinGame},
	{&LSZ_DEMO,StartChoice::Demo},{&LSZ_OPTIONS,NOTHING},{&LSZ_SCORES,NOTHING},{&LSZ_QUIT,StartChoice::Quit},
};

//Use: the button with this number. True if the menu is still open
static void CheckButtons(std::function<bool(int)> Use)
{
	const std::vector<Control> Controls=Make().Controls;
	CHECK(Controls.size()==std::size(BUTTONS));
	for(size_t b=0;b<std::size(BUTTONS);b++)
	{
		Setup();
		CHECK(Controls[b].Label==*BUTTONS[b].pLabel);
		CHECK(Use(b)==(BUTTONS[b].Leads==NOTHING));
		CHECK(Choice==BUTTONS[b].Leads);
		CHECK((NbOptions==(BUTTONS[b].pLabel==&LSZ_OPTIONS))&&(NbScores==(BUTTONS[b].pLabel==&LSZ_SCORES)));
	}
}

static void TestKeyboard(void)
{
	CheckButtons([](int Button)
	{
		TheMenu.Step(std::vector<WindowEvent>(Button,{WindowEventType::MenuKey,"",0,0,0,MenuKey::Down}));
		return TheMenu.Step({{WindowEventType::EnterKey,""}});
	});
}

static void TestMouse(void)
{
	CheckButtons([](int Button)
	{
		const struct Area A=Make().Controls[Button].Place;
		return TheMenu.Step({{WindowEventType::MousePressed,"",1,A.Left+A.Width/2,A.Top+A.Height/2}});
	});
}

static void TestLeave(void)
{
	CHECK(!TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&(Choice==NOTHING));
	TheMenu.Open(Make());
	CHECK(!TheMenu.Step({{WindowEventType::Closed,""}})&&(Choice==NOTHING));
}

static void TestDemoStarts(void)
{
	CHECK(TheMenu.Step({},UNUSED_MS-1));
	CHECK(!TheMenu.Step({},1)&&(Choice==StartChoice::Demo));
}

static void TestLogo(void)
{
	TheMenu.Step({});
	const std::vector<uint32_t> With(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	CHECK(!LoadLogo("missing.bmp"));
	TheMenu.Step({}); //The game goes on without it
	int NbLogo=0;
	for(size_t p=0;p<With.size();p++)
	{
		NbLogo+=With[p]!=GetPicture()[p];
	}
	CHECK(NbLogo>2000);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestKeyboard);
	RUN(TestMouse);
	RUN(TestLeave);
	RUN(TestDemoStarts);
	RUN(TestLogo);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
