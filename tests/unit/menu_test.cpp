#include "ui/menu.h"
#include "core/keyboard.h"
#include "drawntext.h"
#include "samplescreen.h"
#include "ui/controlview.h"
#include "ui/questionscreen.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <climits>

static struct SampleValues Values;
static Menu TheMenu;

static void Open(const struct Screen& S)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(S);
	CHECK(TheMenu.Step({}));
}

static void Setup(void)
{
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Values={};
	Open(MakeSample(Language::French,TheMenu,Values));
}

static struct Control Part(int Number)
{
	return MakeSample(Language::French,TheMenu,Values).Controls[Number];
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static bool PressPlace(uint8_t Place)
{
	return TheMenu.Step({{WindowEventType::KeyPressed,"",Place}});
}

static bool PressEnter(void)
{
	return TheMenu.Step({{WindowEventType::EnterKey,""}});
}

static void Type(const std::string& Text)
{
	TheMenu.Step({{WindowEventType::Letters,Text}});
}

static void Paste(const std::string& Text)
{
	TheMenu.Step({{WindowEventType::Pasted,Text}});
}

static void EraseLetter(void)
{
	TheMenu.Step({{WindowEventType::EraseKey,""}});
}

static bool UseMouse(WindowEventType Type,int X,int Y,int Number=1)
{
	return TheMenu.Step({{Type,"",Number,X,Y}});
}

static bool Click(int X,int Y,int Number=1)
{
	UseMouse(WindowEventType::MousePressed,X,Y,Number);
	return UseMouse(WindowEventType::MouseReleased,X,Y);
}

static bool ClickOn(struct Area A,int Number=1)
{
	return Click(A.Left+A.Width/2,A.Top+A.Height/2,Number);
}

static bool IsFramed(const struct Control& C)
{
	return ColorAt(C.Place.Left,C.Place.Top-1)==SELECTED_COLOR;
}

//The place of the only framed control. -1 if there is not one
static int FindSelected(void)
{
	int Found=-1;
	for(int c=0;c<=SAMPLE_TITLE_OF_LIST;c++)
	{
		if(IsFramed(Part(c)))
		{
			CHECK(Found<0);
			Found=c;
		}
	}
	return Found;
}

static void SelectPart(int Number)
{
	for(int c=0;(c<=SAMPLE_BACK)&&(FindSelected()!=Number);c++)
	{
		Press(MenuKey::Next);
	}
	CHECK(FindSelected()==Number);
}

static std::vector<uint32_t> Pixels(void)
{
	return std::vector<uint32_t>(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
}

static void TestOrder(void)
{
	for(int Round=0;Round<2;Round++)
	{
		for(int c=0;c<=SAMPLE_BACK;c++)
		{
			CHECK(FindSelected()==c);
			Press(MenuKey::Next);
		}
	}
	for(int c=SAMPLE_BACK;c>=0;c--)
	{
		Press(MenuKey::Previous);
		CHECK(FindSelected()==c);
	}

	//With the arrows alone: a list keeps Up and Down, the others Left and Right
	for(int c=SAMPLE_NAME;c<SAMPLE_SKINS;c++)
	{
		Press(MenuKey::Down);
		CHECK(FindSelected()==c+1);
	}
	for(const int c: {SAMPLE_START,SAMPLE_BACK,SAMPLE_NAME})
	{
		Press(c==SAMPLE_NAME?MenuKey::Down:MenuKey::Right);
		CHECK(FindSelected()==c);
	}
	Press(MenuKey::Up);
	Press(MenuKey::Left,2);
	CHECK(FindSelected()==SAMPLE_SKINS);
}

//What a player with only a keyboard, or only a mouse, can change
static void TestKeyboardAlone(void)
{
	Type("Zoé");
	SelectPart(SAMPLE_BOT);
	PressPlace(PLACE_SPACE);
	SelectPart(SAMPLE_LEVEL);
	Press(MenuKey::Right);
	SelectPart(SAMPLE_BOMBS);
	Press(MenuKey::Right);
	SelectPart(SAMPLE_VOLUME);
	Press(MenuKey::Left);
	SelectPart(SAMPLE_SAVE);
	PressEnter();
	SelectPart(SAMPLE_SKINS);
	Press(MenuKey::Down);
	SelectPart(SAMPLE_START);
	PressEnter();
	CHECK((strcmp(Values.szName,"Zoé")==0)&&(Values.IsBot==0)&&(Values.Level==2)&&(Values.NbBombs==4));
	CHECK((Values.Volume==9425)&&(Values.SavesScores==1)&&(Values.Skin==3)&&(Values.NbStarts==1));
	SelectPart(SAMPLE_BACK);
	CHECK(!PressEnter());
	CHECK(!TheMenu.Step({}));
}

static void TestMouseAlone(void)
{
	ClickOn(Part(SAMPLE_BOT).Place);
	CHECK((Values.IsBot==0)&&(FindSelected()==SAMPLE_BOT));
	ClickOn(MoreArea(Part(SAMPLE_LEVEL)));
	CHECK(Values.Level==2);
	ClickOn(LessArea(Part(SAMPLE_LEVEL)));
	ClickOn(LessArea(Part(SAMPLE_LEVEL)));
	CHECK(Values.Level==0);
	ClickOn(ValueArea(Part(SAMPLE_LEVEL)));
	CHECK(Values.Level==1);
	ClickOn(MoreArea(Part(SAMPLE_BOMBS)));
	ClickOn(MoreArea(Part(SAMPLE_BOMBS)));
	ClickOn(LessArea(Part(SAMPLE_BOMBS)));
	CHECK(Values.NbBombs==4);
	ClickOn(ValueArea(Part(SAMPLE_BOMBS)));
	CHECK(Values.NbBombs==4);
	ClickOn(ValueArea(Part(SAMPLE_VOLUME)));
	CHECK((Values.Volume>9200)&&(Values.Volume<9300));
	ClickOn(LabelArea(Part(SAMPLE_SAVE)));
	CHECK(Values.SavesScores==1);
	ClickOn(ValueArea(Part(SAMPLE_NAME)));
	CHECK((FindSelected()==SAMPLE_NAME)&&(strcmp(Values.szName,"Élodie")==0));

	const struct Area Skins=Part(SAMPLE_SKINS).Place;
	Click(Skins.Left+5,Skins.Top+5*LINE_HEIGHT+8);
	CHECK((Values.Skin==5)&&(Values.NbChosen==0));
	Click(Skins.Left+5,Skins.Top+5*LINE_HEIGHT+8,2);
	CHECK((Values.Skin==5)&&(Values.NbChosen==1));
	Click(Skins.Left+5,Skins.Top+LINE_HEIGHT+8,2); //Another line than the first click
	CHECK((Values.Skin==1)&&(Values.NbChosen==1));

	const std::vector<uint32_t> Before=Pixels();
	ClickOn(Part(SAMPLE_TITLE_OF_LIST).Place);
	Click(1,1);
	Click(-5,500);
	CHECK(Pixels()==Before);
	ClickOn(Part(SAMPLE_START).Place);
	CHECK(Values.NbStarts==1);
	CHECK(!ClickOn(Part(SAMPLE_BACK).Place));
}

static void TestSlider(void)
{
	const struct Area A=ValueArea(Part(SAMPLE_VOLUME));
	UseMouse(WindowEventType::MousePressed,A.Left,A.Top);
	CHECK(Values.Volume==8500);
	UseMouse(WindowEventType::MouseMoved,A.Left+A.Width/2,0); //It may leave the slider
	CHECK((Values.Volume>=9240)&&(Values.Volume<=9260));
	UseMouse(WindowEventType::MouseMoved,10000,0);
	CHECK(Values.Volume==10000);
	UseMouse(WindowEventType::MouseMoved,-10000,0);
	CHECK(Values.Volume==8500);
	UseMouse(WindowEventType::MouseReleased,-10000,0);
	UseMouse(WindowEventType::MouseMoved,A.Left+A.Width/2,A.Top);
	CHECK(Values.Volume==8500);

	Press(MenuKey::Right,100);
	CHECK(Values.Volume==10000);
	Press(MenuKey::Left,100);
	CHECK(Values.Volume==8500);

	//The mouse still holds the slider, but another control is selected
	UseMouse(WindowEventType::MousePressed,A.Left,A.Top);
	Press(MenuKey::Next);
	UseMouse(WindowEventType::MouseMoved,A.Left+50,A.Top);
	UseMouse(WindowEventType::MouseHeld,A.Left+50,A.Top);
	CHECK(Values.Volume==8500);
}

static void TestTextField(void)
{
	Press(MenuKey::End);
	Type("é");
	CHECK(strcmp(Values.szName,"Élodieé")==0);
	EraseLetter();
	Press(MenuKey::Home);
	Press(MenuKey::Delete);
	Paste("\xc3\x89\t\n");
	PressPlace(PLACE_SPACE); //Its letter comes next
	Type(" ");
	Press(MenuKey::Left);
	Press(MenuKey::Right,2);
	EraseLetter();
	CHECK(strcmp(Values.szName,"É odie")==0);

	const std::string LONG=Repeat("é",1000);
	Press(MenuKey::MarkAll);
	Paste(LONG);
	CHECK(std::string(Values.szName)==LONG.substr(0,BMAX_NAME-2));
	Type("日");
	CHECK(std::string(Values.szName)==LONG.substr(0,BMAX_NAME-2));
	Type("a");
	CHECK(std::string(Values.szName)==LONG.substr(0,BMAX_NAME-2)+"a");

	//A click puts the cursor: near the left edge before the first letter in view, far right after the last
	Press(MenuKey::MarkAll);
	Type("abc");
	const struct Area A=ValueArea(Part(SAMPLE_NAME));
	Click(A.Left,A.Top);
	Type("1");
	Click(A.Left+A.Width-1,A.Top);
	Type("2");
	CHECK(strcmp(Values.szName,"1abc2")==0);

	//The first click finds the letter that was drawn there: the start of a long text was in view
	Press(MenuKey::MarkAll);
	Paste("one two three four five six");
	Press(MenuKey::Next);
	Click(A.Left+GetTextWidth("one"),A.Top);
	Type("1");
	CHECK(strcmp(Values.szName,"one1 two three four five six")==0);

	EraseLetter();
	Press(MenuKey::Next);
	Press(MenuKey::Previous);
	Type("new"); //All was marked
	CHECK(strcmp(Values.szName,"new")==0);
	PressEnter();
	CHECK(FindSelected()==SAMPLE_BOT);
	Type("x");
	Paste("x");
	EraseLetter();
	CHECK(strcmp(Values.szName,"new")==0);
}

static void TestNumberField(void)
{
	SelectPart(SAMPLE_BOMBS);
	Type("a2-x5é");
	CHECK(Values.NbBombs==3); //He may not be done
	PressEnter();
	CHECK((Values.NbBombs==25)&&(FindSelected()==SAMPLE_VOLUME));

	//The limits are those of the screen
	for(const std::string& Typed: {"99","256","999999999999999999"})
	{
		SelectPart(SAMPLE_BOMBS);
		Paste(Typed);
		Press(MenuKey::Previous);
		CHECK(Values.NbBombs==50);
	}
	SelectPart(SAMPLE_BOMBS);
	Press(MenuKey::Right,3);
	CHECK(Values.NbBombs==50);
	Type("0");
	ClickOn(Part(SAMPLE_START).Place);
	CHECK((Values.NbBombs==1)&&(Values.NbStarts==1));
	SelectPart(SAMPLE_BOMBS);
	Press(MenuKey::Left,3);
	CHECK(Values.NbBombs==1);

	Type("12");
	Press(MenuKey::Right);
	CHECK(Values.NbBombs==13);
	EraseLetter(); //Nothing stays: the old value counts
	Press(MenuKey::Next);
	CHECK(Values.NbBombs==13);

	//An arrow under the mouse repeats
	const struct Area More=MoreArea(Part(SAMPLE_BOMBS));
	UseMouse(WindowEventType::MousePressed,More.Left,More.Top);
	for(int r=0;r<10;r++)
	{
		UseMouse(WindowEventType::MouseHeld,More.Left,More.Top);
	}
	UseMouse(WindowEventType::MouseHeld,More.Left-10,More.Top);
	UseMouse(WindowEventType::MouseReleased,More.Left,More.Top);
	UseMouse(WindowEventType::MouseHeld,More.Left,More.Top);
	CHECK(Values.NbBombs==24);

	SelectPart(SAMPLE_BOMBS);
	Type("7");
	CHECK(!PressPlace(PLACE_ESCAPE));
	CHECK(Values.NbBombs==24);
}

//The largest and smallest values of the settings
static void TestWideNumbers(void)
{
	uint32_t Large=UINT32_MAX;
	int32_t Small=INT32_MIN;
	struct Screen S;
	S.Controls={MakeNumberField({100,100,200},"",Large),MakeNumberField({100,130,200},"",Small)};
	Open(S);
	Press(MenuKey::Next);
	CHECK(Large==UINT32_MAX); //Nobody changed it
	Press(MenuKey::Left);
	CHECK(Small==-MAX_NUMBER);
	Press(MenuKey::Next);
	Press(MenuKey::Right);
	Type("9999999999");
	Press(MenuKey::Next);
	CHECK(Large==(uint32_t)MAX_NUMBER);

	Press(MenuKey::Previous);
	Small=-5;
	Press(MenuKey::Next);
	Press(MenuKey::End);
	EraseLetter(); //A sign alone is no number: the old value counts
	Press(MenuKey::Next);
	CHECK(Small==-5);
}

static int FirstWithColor(struct Area A,uint32_t Color)
{
	for(int y=A.Top;y<A.Top+A.Height;y++)
	{
		if(ColorAt(A.Left,y)==Color)
		{
			return y-A.Top;
		}
	}
	return -1;
}

//Its line has another ground than the others
static bool IsLineInView(void)
{
	const struct Control List=Part(SAMPLE_SKINS);
	const struct Area Lines=ValueArea(List);
	int NbMarked=0;
	for(int l=0;l<CountShown(List);l++)
	{
		const int Line=Lines.Top+l*LINE_HEIGHT;
		NbMarked+=ColorAt(Lines.Left,Line)!=ColorAt(List.Place.Left+2,List.Place.Top+2);
	}
	return NbMarked==1;
}

static void TestLongList(void)
{
	const struct Control List=Part(SAMPLE_SKINS);
	const int LAST=List.Lines.size()-1;
	CHECK(CountShown(List)==8);
	SelectPart(SAMPLE_SKINS);
	for(int l=3;l<LAST+3;l++)
	{
		Press(MenuKey::Down);
		CHECK((Values.Skin==std::min(l,LAST))&&IsLineInView());
	}
	for(int l=LAST-1;l>-3;l--)
	{
		Press(MenuKey::Up);
		CHECK((Values.Skin==std::max(l,0))&&IsLineInView());
	}
	const struct {MenuKey Key; int Line;} JUMPS[]={{MenuKey::PageDown,8},{MenuKey::PageDown,LAST},{MenuKey::PageUp,LAST-8},
		{MenuKey::End,LAST},{MenuKey::Home,0}};
	for(const auto& J: JUMPS)
	{
		Press(J.Key);
		CHECK((Values.Skin==J.Line)&&IsLineInView());
	}

	//The bar, then the wheel
	const struct Area Bar=BarArea(List);
	CHECK(Bar.Width>0);
	UseMouse(WindowEventType::MousePressed,Bar.Left+2,Bar.Top+Bar.Height-1);
	CHECK((Values.Skin==LAST)&&IsLineInView());
	for(int y=Bar.Height+50;y>-50;y--)
	{
		UseMouse(WindowEventType::MouseMoved,0,Bar.Top+y);
		CHECK(IsLineInView());
	}
	CHECK(Values.Skin==0);
	UseMouse(WindowEventType::MouseReleased,0,0);
	SelectPart(SAMPLE_NAME);
	UseMouse(WindowEventType::WheelTurned,List.Place.Left,List.Place.Top,3);
	CHECK((Values.Skin==3)&&(FindSelected()==SAMPLE_SKINS));
	UseMouse(WindowEventType::WheelTurned,List.Place.Left,List.Place.Top,-100);
	CHECK(Values.Skin==0);
	UseMouse(WindowEventType::WheelTurned,1,1,3);
	CHECK(Values.Skin==0);

	PressEnter();
	CHECK((Values.NbChosen==1)&&(FindSelected()==SAMPLE_SKINS));
}

//Of a list, a click finds the line that is drawn there, also after it moved
static void TestClickInMovedList(void)
{
	const struct Area A=Part(SAMPLE_SKINS).Place;
	SelectPart(SAMPLE_SKINS);
	Press(MenuKey::End);
	Click(A.Left+5,A.Top+3);
	CHECK(Values.Skin==7);
	Click(A.Left+5,A.Top+A.Height-1);
	CHECK(Values.Skin==14);
}

//Each row of pixels belongs to the line that is drawn on it
static void TestClickEachRow(void)
{
	const struct Area A=Part(SAMPLE_SKINS).Place;
	const uint32_t Ground=ColorAt(A.Left+2,A.Top+2);
	int NbChecked=0;
	for(int y=0;y<A.Height;y++)
	{
		Values.Skin=0;
		TheMenu.Step({});
		Click(A.Left+5,A.Top+y);
		NbChecked+=ColorAt(A.Left+4,A.Top+y)!=Ground; //The line under the mouse is marked now
	}
	CHECK(NbChecked>=8*LINE_HEIGHT);
}

static void TestEmptyList(void)
{
	int32_t Line=5,Choice=-3;
	struct Screen S;
	S.Controls={MakeList({100,100,200},4,{},Line),MakeChoice({100,200,200},"",{},Choice)};
	Open(S);
	const struct Area A=S.Controls[0].Place;
	for(const MenuKey Key: {MenuKey::Down,MenuKey::Up,MenuKey::PageDown,MenuKey::End,MenuKey::Home,MenuKey::Next,MenuKey::Right,MenuKey::Left})
	{
		CHECK(Press(Key));
	}
	ClickOn(A);
	Click(A.Left+A.Width-1,A.Top+1,2);
	UseMouse(WindowEventType::WheelTurned,A.Left,A.Top,3);
	PressEnter();
	CHECK((Line==5)&&(Choice==-3));

	//Nothing is selected yet
	Line=-1;
	Choice=-1;
	S.Controls={MakeList({100,100,200},4,{"a","b"},Line),MakeChoice({100,200,200},"",{"a","b"},Choice)};
	Open(S);
	Press(MenuKey::Down);
	CHECK(Line==0);
	Press(MenuKey::Next);
	Press(MenuKey::Right);
	CHECK((Choice>=0)&&(Choice<=1));
}

static void TestChoiceTurns(void)
{
	SelectPart(SAMPLE_LEVEL);
	for(const int Level: {2,3,0,1})
	{
		PressPlace(PLACE_SPACE);
		CHECK(Values.Level==Level);
	}
	Press(MenuKey::Left,2);
	CHECK(Values.Level==3);
	PressEnter();
	CHECK(Values.Level==0);
}

static void TestScreens(void)
{
	SelectPart(SAMPLE_START);
	const std::vector<uint32_t> Before=Pixels();
	struct Screen Above;
	int NbClosed=0;
	Above.Controls={MakeText({10,10,100},"text"),MakeButton({100,100,100},"OK",[&](void) {NbClosed++; TheMenu.Close();})};
	TheMenu.Open(Above);
	TheMenu.Step({});
	CHECK(IsFramed(Above.Controls[1])&&(Pixels()!=Before));
	CHECK(PressPlace(PLACE_ESCAPE)&&(Pixels()==Before));
	TheMenu.Open(Above);
	CHECK(PressEnter()&&(Pixels()==Before)&&(NbClosed==1));

	//Held in the screen below: it does nothing above. The screen comes back as it was
	TheMenu.Open(Above);
	UseMouse(WindowEventType::MouseHeld,150,110);
	UseMouse(WindowEventType::MouseMoved,150,110);
	CHECK(NbClosed==1);
	CHECK(ClickOn(Above.Controls[1].Place)&&(NbClosed==2)&&(Pixels()==Before));

	//What comes after the last screen is lost
	TheMenu.Open(Above);
	CHECK(!TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE},{WindowEventType::KeyPressed,"",PLACE_ESCAPE},{WindowEventType::EnterKey,""}}));
	TheMenu.Open(Above);
	TheMenu.Open(Above);
	CHECK(!TheMenu.Step({{WindowEventType::Closed,""}}));
}

//A screen that a button opens. The controls stay in their place while it runs
static void TestOpenFromButton(void)
{
	struct Screen First;
	First.Controls={MakeButton({100,100,100},"open",[&](void) {TheMenu.Open(MakeSample(Language::French,TheMenu,Values));})};
	Open(First);
	for(int s=0;s<20;s++)
	{
		CHECK(PressEnter()&&(FindSelected()==SAMPLE_NAME));
		CHECK(PressPlace(PLACE_ESCAPE)&&IsFramed(First.Controls[0]));
	}

	//Space also comes as a letter, again and again while it stays down: not for the new screen
	PressPlace(PLACE_SPACE);
	Type(" ");
	Type(" ");
	CHECK((FindSelected()==SAMPLE_NAME)&&(strcmp(Values.szName,"Élodie")==0));
	TheMenu.Step({{WindowEventType::KeyReleased,"",PLACE_SPACE}});
	Type("a");
	PressPlace(PLACE_SPACE);
	Type(" ");
	Type("b");
	CHECK(strcmp(Values.szName,"a b")==0);
}

//Only to read, as while the game waits. Its text can change
static void TestNothingToSelect(void)
{
	std::string Text="one";
	struct Screen S;
	S.Controls={MakeText({100,100,100},[&](void) {return Text;})};
	Open(S);
	const std::vector<uint32_t> Before=Pixels();
	for(const MenuKey Key: {MenuKey::Next,MenuKey::Previous,MenuKey::Down,MenuKey::Delete,MenuKey::Home})
	{
		Press(Key);
	}
	Type("a");
	PressPlace(PLACE_SPACE);
	PressEnter();
	EraseLetter();
	UseMouse(WindowEventType::MousePressed,110,110);
	UseMouse(WindowEventType::MouseHeld,110,110);
	CHECK(Pixels()==Before);
	Text="two";
	CHECK(TheMenu.Step({})&&(Pixels()!=Before));
	CHECK(!PressPlace(PLACE_ESCAPE));
}

static void TestAltEnter(void)
{
	SelectPart(SAMPLE_START);
	WindowEvent E={WindowEventType::EnterKey,""};
	E.IsAltDown=true;
	TheMenu.Step({E});
	CHECK(Values.NbStarts==0);
	int NbSwitches=0;
	TheMenu.SwitchScreenMode=[&](void) {NbSwitches++;};
	TheMenu.Step({E});
	PressEnter();
	CHECK((Values.NbStarts==1)&&(NbSwitches==1));
	TheMenu.SwitchScreenMode=NULL;
}

//Not drawn, and neither the keys nor the mouse reach it
static void TestHidden(void)
{
	bool IsShown=false;
	int NbPushed=0,Line=0;
	struct Screen S;
	S.Controls={MakeButton({100,100,100},"one",[]{}),MakeButton({100,200,100},"two",[&](void) {NbPushed++;}),
		MakeList({100,250,100},2,{"a","b","c"},Line),MakeButton({100,350,100},"three",[]{})};
	S.Controls[1].IsShown=S.Controls[2].IsShown=[&](void) {return IsShown;};
	struct Screen Without=S;
	Without.Controls.erase(Without.Controls.begin()+1,Without.Controls.begin()+3);
	Open(Without);
	const std::vector<uint32_t> Expected=Pixels();
	Open(S);
	CHECK(Pixels()==Expected);
	Press(MenuKey::Down);
	CHECK(IsFramed(S.Controls[3]));
	ClickOn(S.Controls[1].Place);
	UseMouse(WindowEventType::WheelTurned,110,260);
	CHECK(IsFramed(S.Controls[3])&&(NbPushed==0)&&(Line==0));

	IsShown=true;
	ClickOn(S.Controls[1].Place);
	UseMouse(WindowEventType::WheelTurned,110,260);
	CHECK(IsFramed(S.Controls[2])&&(NbPushed==1)&&(Line==1));
}

//Under the controls, over the board
//All that a key does, in the order of the window
static bool TapKey(uint8_t Place,const std::vector<WindowEvent>& Meanwhile={})
{
	std::vector<WindowEvent> Events={{WindowEventType::KeyPressed,"",Place}};
	Events.insert(Events.end(),Meanwhile.begin(),Meanwhile.end());
	Events.push_back({WindowEventType::KeyReleased,"",Place});
	return TheMenu.Step(Events);
}

static void TestTakenKey(void)
{
	const WindowEvent ENTER={WindowEventType::EnterKey,""},DOWN={WindowEventType::MenuKey,"",0,0,0,MenuKey::Down};
	const uint8_t PLACE_DOWN=FindKey("Down"),SHIFT=FindKey("Left Shift");
	std::vector<int> Taken;
	int NbActs=0,NbOpened=0;
	struct Screen Wait;
	Wait.Controls={MakeButton({100,100,100},"back",[&](void) {NbActs++;})};
	Wait.TakeKey=[&](int Place)
	{
		Taken.push_back(Place);
		TheMenu.Close();
	};
	struct Screen Below;
	Below.Controls={MakeButton({100,200,100},"wait",[&](void)
	{
		NbOpened++;
		TheMenu.Open(Wait);
	}),MakeButton({100,240,100},"next",[]{})};
	Open(Below);

	//The key that opens the screen is not the answer, and the answer does not move the menu below
	const std::vector<WindowEvent> SPACE={{WindowEventType::Letters," "}};
	TapKey(PLACE_RETURN,{ENTER});
	CHECK((NbOpened==1)&&Taken.empty());
	TapKey(PLACE_DOWN,{DOWN,DOWN});
	CHECK((Taken==std::vector<int>({PLACE_DOWN}))&&IsFramed(Below.Controls[0]));
	TapKey(PLACE_SPACE,SPACE);
	TapKey(PLACE_SPACE,SPACE);
	TapKey(PLACE_RETURN,{ENTER});
	TapKey(PLACE_RETURN,{ENTER});
	CHECK((NbOpened==3)&&(NbActs==0)&&(Taken==std::vector<int>({PLACE_DOWN,PLACE_SPACE,PLACE_RETURN})));

	//Of two keys the last one, and never one without a place
	TapKey(PLACE_RETURN,{ENTER});
	TapKey(0);
	PressPlace(SHIFT);
	TapKey(FindKey("E"),{{WindowEventType::Letters,"E"}});
	CHECK((Taken.size()==4)&&(Taken.back()==FindKey("E")));

	//Without an answer: Escape, or the mouse
	TapKey(PLACE_RETURN,{ENTER});
	CHECK(TapKey(PLACE_ESCAPE)&&IsFramed(Below.Controls[0]));
	TapKey(PLACE_RETURN,{ENTER});
	ClickOn(Wait.Controls[0].Place);
	CHECK((NbActs==1)&&(Taken.size()==4)&&(NbOpened==6));
}

static void TestOwnDrawing(void)
{
	const struct Area A={100,100,100};
	struct Screen S;
	S.Controls={MakeButton({A.Left,A.Top,A.Width},"OK",[]{})};
	S.Draw=[&](void) {FillArea(A.Left,A.Top,A.Width,200,DARK);};
	Open(S);
	CHECK((ColorAt(A.Left,A.Top+CONTROL_HEIGHT/2)!=DARK)&&(ColorAt(A.Left,A.Top+199)==DARK));
}

static void TestUnused(void)
{
	int NbTimes=0;
	struct Screen S;
	S.Controls={MakeButton({100,100,100},"OK",[]{})};
	S.Unused=[&](void) {NbTimes++;};
	Open(S);
	TheMenu.Step({},UNUSED_MS-1);
	CHECK(NbTimes==0);
	TheMenu.Step({{WindowEventType::MouseMoved,""}},10); //Now it starts again
	TheMenu.Step({},UNUSED_MS-1);
	CHECK(NbTimes==0);
	TheMenu.Step({},1);
	CHECK(NbTimes==1);
	TheMenu.Step({},UNUSED_MS-1);
	CHECK(NbTimes==1);

	S.Unused=[&](void) {TheMenu.Close();};
	Open(S);
	CHECK(!TheMenu.Step({},UNUSED_MS));
}

static void TestWindowClosed(void)
{
	const struct Screen Sample=MakeSample(Language::French,TheMenu,Values);
	Menu M;
	M.Open(Sample);
	M.Open(Sample);
	CHECK(M.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&!M.IsWindowClosed());
	CHECK(!M.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&!M.IsWindowClosed());
	M.Open(Sample);
	CHECK(!M.Step({{WindowEventType::Closed,""}})&&M.IsWindowClosed());
}

//The value that is drawn is the one that counts
static void TestDrawn(void)
{
	for(int c=SAMPLE_NAME;c<=SAMPLE_SKINS;c++)
	{
		const std::vector<uint32_t> Before=Pixels();
		Values={"a",0,1,3,9,8600,5};
		TheMenu.Step({});
		const struct Area A=Part(c).Place;
		CHECK(Pixels()!=Before);
		int NbChanged=0;
		for(int y=A.Top;y<A.Top+A.Height;y++)
		{
			for(int x=A.Left;x<A.Left+A.Width;x++)
			{
				NbChanged+=GetPicture()[y*PICTURE_WIDTH+x]!=Before[y*PICTURE_WIDTH+x];
			}
		}
		CHECK((NbChanged>0)||(c==SAMPLE_NAME)); //That one is being typed
		Values={};
		TheMenu.Step({});
	}
	struct Area Bar=BarArea(Part(SAMPLE_SKINS));
	Bar.Left+=Bar.Width/2;
	const uint32_t Ground=ColorAt(Bar.Left,Bar.Top+2);
	Values.Skin=0;
	TheMenu.Step({});
	CHECK(abs(FirstWithColor(Bar,Ground)-THUMB_SIZE)<=1); //The edge of the thumb can have the same colour
}

//In a window that is larger than the picture
static void TestInWindow(void)
{
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	int NbWindows=0;
	SDL_Window** const pWindows=SDL_GetWindows(&NbWindows);
	CHECK((NbWindows==1)&&SDL_SetWindowSize(pWindows[0],1400,960)); //Bands of 60 pixels on the sides
	for(const int Number: {SAMPLE_BOT,SAMPLE_BACK})
	{
		const struct Area A=Part(Number).Place;
		SDL_Event E={};
		E.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
		E.button.windowID=SDL_GetWindowID(pWindows[0]);
		E.button.button=SDL_BUTTON_LEFT;
		E.button.x=60+2*(A.Left+1);
		E.button.y=2*(A.Top+1);
		CHECK(SDL_PushEvent(&E));
	}
	SDL_free(pWindows);
	CHECK(RunMenu(TheMenu)); //Until the button closes the screen
	CHECK(Values.IsBot==0);
	CHECK(!TheMenu.Step({}));
	CloseGameWindow();
}

static int CountDifferent(struct Area A,const std::vector<uint32_t>& Before)
{
	int Nb=0;
	for(int y=A.Top;y<A.Top+A.Height;y++)
	{
		for(int x=A.Left;x<A.Left+A.Width;x++)
		{
			Nb+=ColorAt(x,y)!=(Before[y*PICTURE_WIDTH+x]&0xffffff);
		}
	}
	return Nb;
}

//In as many lines as it needs, none of them outside of its place
static void TestLongText(void)
{
	const int NUM_LINES=4,NUM_FULL=3;
	const auto MakeWith=[](const std::string& Text)
	{
		struct Screen S;
		S.Controls={MakeLongText({100,100,100},NUM_LINES,Text)};
		return S;
	};
	Open(MakeWith(""));
	const std::vector<uint32_t> Before=Pixels();
	const auto CountInLine=[&](int Line) {return CountDifferent({100,100+Line*LINE_HEIGHT,100,LINE_HEIGHT},Before);};
	Open(MakeWith("WWWWWWW WWWWWWW WWWWWWW"));
	int NbInLines=0;
	for(int l=0;l<NUM_LINES;l++)
	{
		CHECK((CountInLine(l)>0)==(l<NUM_FULL));
		NbInLines+=CountInLine(l);
	}
	CHECK(CountDifferent({0,0,PICTURE_WIDTH,PICTURE_HEIGHT},Before)==NbInLines);
	Open(MakeWith(Repeat("WWWWWWW ",20))); //What has no room is left out
	CHECK(CountDifferent({0,100+NUM_LINES*LINE_HEIGHT,PICTURE_WIDTH,100},Before)==0);
}

//The same columns in the head and in the list. What is too long stays in its column
static void TestColumns(void)
{
	const int LEFT=100,TOP=100,FIRST=80,SECOND=150,NUM_LINES=4;
	CHECK((SplitCells("a\t\tb")==std::vector<std::string>{"a","","b"})&&(SplitCells("").size()==1));
	int Line=-1;
	const auto MakeWith=[&](const std::string& Head,const std::vector<std::string>& Lines)
	{
		struct Screen S;
		S.Controls={MakeText({LEFT,TOP,200},Head),MakeList({LEFT,TOP+CONTROL_HEIGHT,200},NUM_LINES,Lines,Line)};
		for(struct Control& C: S.Controls)
		{
			C.Columns={FIRST,SECOND};
		}
		return S;
	};
	Open(MakeWith("",{}));
	const std::vector<uint32_t> Before=Pixels();
	const int LIST_TOP=TOP+CONTROL_HEIGHT+2;
	for(const std::string& Letter: {std::string("1"),std::string("W")})
	{
		const std::string Long=Repeat(Letter,40),Row=Letter+"\t"+Letter,LongRow=Long+"\t"+Long;
		Open(MakeWith(Row+"\tno column",{Row,LongRow,Letter}));
		const int Rows[]={TOP,LIST_TOP,LIST_TOP+LINE_HEIGHT,LIST_TOP+2*LINE_HEIGHT};
		for(int r=0;r<4;r++)
		{
			const bool IsLong=r==2,HasSecond=r<3;
			const auto Count=[&](int From,int To) {return CountDifferent({LEFT+From,Rows[r],To-From,LINE_HEIGHT},Before);};
			CHECK(Count(0,20)>0);
			CHECK((Count(25,FIRST)>0)==IsLong);
			CHECK(Count(FIRST,FIRST+4)==0);
			CHECK((Count(FIRST+4,SECOND-20)>0)==IsLong);
			CHECK((Count(SECOND-20,SECOND)>0)==HasSecond);
			CHECK(Count(SECOND,200)==0);
		}
	}
}

static void TestMessage(void)
{
	const struct Screen S=MakeMessageScreen(TheMenu,"title","text");
	Open(S);
	CHECK(!PressEnter());
	Open(S);
	CHECK(!PressPlace(PLACE_ESCAPE));
	Open(S);
	CHECK(!ClickOn(S.Controls[1].Place));
}

static void PushEvent(Uint32 Type,SDL_Keycode Key=SDLK_UNKNOWN)
{
	SDL_Event E={};
	E.type=Type;
	if(Key!=SDLK_UNKNOWN)
	{
		E.key.key=Key;
	}
	CHECK(SDL_PushEvent(&E));
}

//A button can run a menu of its own, which hides the pointer at its end
static void TestPointerAfterMenu(void)
{
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
	CHECK(OpenGameWindow("Bomber",ScreenMode::Full,Pace::Free));
	Menu Inner,Outer;
	struct Screen First,Second;
	Second.Controls={MakeButton({100,100,100},"",[&](void) {Inner.Close();})};
	First.Controls={MakeButton({100,100,100},"",[&](void)
	{
		PushEvent(SDL_EVENT_KEY_DOWN,SDLK_RETURN);
		Inner.Open(Second);
		CHECK(RunMenu(Inner)&&!SDL_CursorVisible());
	})};
	int NbDrawn=0;
	bool IsShown=false;
	First.Draw=[&](void)
	{
		IsShown=SDL_CursorVisible();
		if(++NbDrawn==2)
		{
			PushEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED);
		}
	};
	PushEvent(SDL_EVENT_KEY_DOWN,SDLK_RETURN);
	Outer.Open(First);
	CHECK(!RunMenu(Outer)&&IsShown);
	CloseGameWindow();
}

//Not by a colour alone: a player stands on the left of the selected control
static void TestMarker(void)
{
	const struct Area Name=Part(SAMPLE_NAME).Place,Start=Part(SAMPLE_START).Place;
	const struct Area LeftOfName={Name.Left-34,Name.Top,24,CONTROL_HEIGHT},LeftOfStart={Start.Left-34,Start.Top,24,CONTROL_HEIGHT};
	const std::vector<uint32_t> Before=Pixels();
	SelectPart(SAMPLE_START);
	CHECK((CountDifferent(LeftOfName,Before)>200)&&(CountDifferent(LeftOfStart,Before)>200));

	//Nothing outside of these places changes
	int NbInside=0;
	for(const int Number: {SAMPLE_NAME,SAMPLE_START})
	{
		NbInside+=CountDifferent(FrameArea(Part(Number)),Before)+CountDifferent(MarkerArea(Part(Number)),Before);
	}
	CHECK(CountDifferent({0,0,PICTURE_WIDTH,PICTURE_HEIGHT},Before)==NbInside);
}

static void TestThumb(void)
{
	for(const int Max: {1,7,14,1500})
	{
		for(int n=0;n<=Max;n+=std::max(Max/50,1))
		{
			const int At=ThumbPlace(1510,n,Max)+THUMB_SIZE/2;
			CHECK(ThumbNumber(1510,At,Max)==n);
		}
	}
	CHECK((ThumbPlace(100,5,0)==0)&&(ThumbNumber(100,50,0)==0));
	CHECK((ThumbPlace(100,-5,10)==0)&&(ThumbPlace(100,50,10)==90));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestOrder);
	RUN(TestKeyboardAlone);
	RUN(TestMouseAlone);
	RUN(TestSlider);
	RUN(TestTextField);
	RUN(TestNumberField);
	RUN(TestWideNumbers);
	RUN(TestLongList);
	RUN(TestClickInMovedList);
	RUN(TestClickEachRow);
	RUN(TestEmptyList);
	RUN(TestChoiceTurns);
	RUN(TestScreens);
	RUN(TestOpenFromButton);
	RUN(TestNothingToSelect);
	RUN(TestAltEnter);
	RUN(TestHidden);
	RUN(TestTakenKey);
	RUN(TestOwnDrawing);
	RUN(TestUnused);
	RUN(TestWindowClosed);
	RUN(TestDrawn);
	RUN(TestMarker);
	RUN(TestThumb);
	RUN(TestLongText);
	RUN(TestColumns);
	RUN(TestMessage);
	RUN(TestInWindow);
	RUN(TestPointerAfterMenu);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
