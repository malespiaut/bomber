//Which key each message belongs to, how long it can be, and what stays of it
#include "ui/messagesscreen.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "lstrings.h"

static Menu TheMenu;
static struct TextMessages Messages,Defaults;

static void Open(void)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(MakeMessagesScreen(TheMenu,Messages,Defaults));
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Messages={};
	Defaults={};
	strcpy(Defaults.F3TxtMsg,"default");
	Open();
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static bool Type(const std::string& Text)
{
	return TheMenu.Step({{WindowEventType::Letters,Text}});
}

static bool PressSpace(void)
{
	return TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_SPACE},{WindowEventType::KeyReleased,"",PLACE_SPACE}});
}

static const char* const ALL[]={Messages.F1TxtMsg,Messages.F2TxtMsg,Messages.F3TxtMsg,Messages.F4TxtMsg,Messages.F5TxtMsg,Messages.F6TxtMsg,Messages.F7TxtMsg,Messages.F8TxtMsg};

static void TestEachKey(void)
{
	for(int m=1;m<=8;m++)
	{
		Type("message "+std::to_string(m));
		Press(MenuKey::Next);
		CHECK(ALL[m-1][0]=='\0'); //Not before OK
	}
	CHECK(!PressSpace());
	for(int m=1;m<=8;m++)
	{
		CHECK(ALL[m-1]=="message "+std::to_string(m));
	}
}

static void TestLongest(void)
{
	const int OK=8;
	for(const std::string& Letter: {std::string("a"),std::string("é"),std::string("日"),std::string("😀")})
	{
		Messages={};
		Open();
		Type(Repeat(Letter,200));
		Press(MenuKey::Next,OK);
		CHECK(!PressSpace()&&(Messages.F1TxtMsg==Repeat(Letter,(BMAX_PATH-1)/Letter.size()))&&(Messages.F2TxtMsg[0]=='\0'));
	}
}

static void TestDropped(void)
{
	strcpy(Messages.F1TxtMsg,"old");
	Open();
	Type("new");
	CHECK(!TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&(strcmp(Messages.F1TxtMsg,"old")==0));
	Open();
	Type("new");
	Press(MenuKey::Previous,2);
	CHECK(!PressSpace()&&(strcmp(Messages.F1TxtMsg,"old")==0)); //Cancel
	Open();
	Press(MenuKey::Previous);
	CHECK(PressSpace()); //The default ones
	Press(MenuKey::Previous,2);
	CHECK(!PressSpace()&&(Messages.F1TxtMsg[0]=='\0')&&(strcmp(Messages.F3TxtMsg,"default")==0));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestEachKey);
	RUN(TestLongest);
	RUN(TestDropped);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
