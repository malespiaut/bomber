//The lists of skins and maps: what they hold, what they show, and what is kept of it
#include "ui/pickscreen.h"
#include "core/keyboard.h"
#include "core/mapfile.h"
#include "drawntext.h"
#include "lstrings.h"
#include "ui/controlview.h"
#include "ui/mappreview.h"
#include "ui/skinpreview.h"
#include <filesystem>

namespace fs=std::filesystem;

static const std::string FOLDER="pickscreen_test.tmp/";
static const std::string GOOD_MAP=Repeat("1"+std::string(19,'x')+"\n",15);
static const int PREVIEW_LEFT=320,PREVIEW_TOP=64;

static Menu TheMenu;
static struct GameFolders Folders;
static struct SETTINGS Settings;
static bool IsSkin;

static void Copy(const std::string& From,const std::string& To)
{
	fs::create_directories(fs::u8path(FOLDER+To).parent_path());
	fs::copy_file(fs::path(DATA_FOLDER)/From,fs::u8path(FOLDER+To));
}

static void Write(const std::string& Path,const std::string& Data)
{
	fs::create_directories(fs::u8path(FOLDER+Path).parent_path());
	CHECK(SaveFileData(FOLDER+Path,Data));
}

static void Setup(void)
{
	fs::remove_all(FOLDER);
	Copy("sprites.bmp","sprites.bmp");
	Copy("bmap.txt","bmap.txt");
	OpenWithFont();
	CHECK(LoadSpriteFile(FOLDER+"sprites.bmp"));
	Folders={FOLDER,FOLDER,""};
	Settings={};
	IsSkin=true;
}

static struct Screen Make(void)
{
	return IsSkin?MakeSkinsScreen(TheMenu,Folders,Settings):MakeMapsScreen(TheMenu,Folders,Settings);
}

static void Open(void)
{
	TheMenu.Step({{WindowEventType::Closed,""}});
	TheMenu.Open(Make());
	CHECK(TheMenu.Step({}));
}

static bool Press(MenuKey Key,int Times=1)
{
	return TheMenu.Step(std::vector<WindowEvent>(Times,{WindowEventType::MenuKey,"",0,0,0,Key}));
}

static bool PressEnter(void)
{
	return TheMenu.Step({{WindowEventType::EnterKey,""}});
}

static bool Click(int X,int Y,int Number=1)
{
	return TheMenu.Step({{WindowEventType::MousePressed,"",Number,X,Y},{WindowEventType::MouseReleased,"",0,X,Y}});
}

static bool ClickLine(int Line,int Number=1)
{
	const struct Area A=ValueArea(Make().Controls[0]);
	return Click(A.Left+5,A.Top+Line*LINE_HEIGHT+5,Number);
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

static const char* Value(void)
{
	return IsSkin?Settings.szSelSkin:Settings.szSelMap;
}

using Pixels=std::vector<uint32_t>;

static Pixels Part(int Left,int Top,int Width,int Height)
{
	Pixels P;
	for(int y=Top;y<Top+Height;y++)
	{
		for(int x=Left;x<Left+Width;x++)
		{
			P.push_back(ColorAt(x,y));
		}
	}
	return P;
}

static Pixels Preview(void)
{
	return IsSkin?Part(PREVIEW_LEFT,PREVIEW_TOP,8*32,9*32):Part(PREVIEW_LEFT,PREVIEW_TOP,PREVIEW_WIDTH,PREVIEW_HEIGHT);
}

//The line under the list has letters
static bool IsProblemShown(void)
{
	const struct Area A=Make().Controls[1].Place;
	const Pixels P=Part(A.Left,A.Top,A.Width,A.Height);
	return std::count(P.begin(),P.end(),0u)>300;
}

static Pixels ExpectedSkin(const std::string& File)
{
	CHECK(LoadSpriteFile(FOLDER+File,SpriteSet::Preview));
	DrawSkinPreview();
	return Preview();
}

static void TestSkinPreview(void)
{
	Copy("skins/mario/sprites.bmp","skins/mario/sprites.bmp");
	Copy("skins/sonic/sprites.bmp","skins/sonic/sprites.bmp");
	Write("skins/only_sounds/bonus.wav","x");
	const Pixels Default=ExpectedSkin("sprites.bmp"),Mario=ExpectedSkin("skins/mario/sprites.bmp"),Sonic=ExpectedSkin("skins/sonic/sprites.bmp");
	CHECK((Default!=Mario)&&(Mario!=Sonic));

	Open();
	CHECK((Preview()==Default)&&!IsProblemShown());
	const Pixels Corner=Part(0,0,32,32);
	Press(MenuKey::Down);
	CHECK((Preview()==Mario)&&!IsProblemShown());
	CHECK(Part(0,0,32,32)==Corner); //The menu keeps its look
	Press(MenuKey::Down);
	CHECK((Preview()==Default)&&!IsProblemShown());
	ClickLine(3);
	CHECK((Preview()==Sonic)&&(Value()[0]=='\0'));

	//Read once, not for each picture
	fs::remove_all(FOLDER+"skins");
	TheMenu.Step({});
	CHECK(Preview()==Sonic);
	CHECK(!ClickButton(LSZ_OK)&&(strcmp(Value(),"sonic")==0));
}

//Every kind of sprite is in it
static void TestPreviewHoldsAll(void)
{
	const int SIDE=512;
	const std::string Good=[] {std::string Data; CHECK(LoadFileData(FOLDER+"sprites.bmp",Data)); return Data;}();
	const Pixels Before=ExpectedSkin("sprites.bmp");
	const uint32_t Start=uint8_t(Good[10])|uint8_t(Good[11])<<8;
	const int Bits=uint8_t(Good[28]),LineBytes=(SIDE*Bits/8+3)/4*4;
	//Wall, bombs, blasts, crates, bonuses, players who live and die
	for(const auto& At: {std::pair<int,int>{0,0},{0,1},{0,3},{0,4},{5,4},{2,6},{5,7},{5,8},{0,14},{5,14}})
	{
		std::string Data=Good;
		for(int y=0;y<32;y++)
		{
			const int Line=SIDE-1-(At.second*32+y);
			for(int b=0;b<32*Bits/8;b++)
			{
				char& Byte=Data[Start+Line*LineBytes+At.first*32*Bits/8+b];
				Byte=char(~Byte);
			}
		}
		Write("changed.bmp",Data);
		CHECK(ExpectedSkin("changed.bmp")!=Before);
	}
}

static void TestMapPreview(void)
{
	IsSkin=false;
	Write("maps/a/bmap.txt",GOOD_MAP);
	struct MapPlan Plan;
	CHECK(ReadMap(GOOD_MAP,Plan));
	DrawMapPreview(Plan,PREVIEW_LEFT,PREVIEW_TOP);
	const Pixels Good=Preview();
	DrawMapPreview(DefaultMap(),PREVIEW_LEFT,PREVIEW_TOP);
	const Pixels Default=Preview();

	Open();
	CHECK((Preview()==Default)&&!IsProblemShown());
	Press(MenuKey::Down);
	CHECK((Preview()==Good)&&!IsProblemShown());
	CHECK(!PressEnter()&&(strcmp(Value(),"a")==0)&&(Settings.szSelSkin[0]=='\0'));
}

static void TestDamaged(void)
{
	const Pixels Default=ExpectedSkin("sprites.bmp");
	std::string Sprites;
	CHECK(LoadFileData(FOLDER+"sprites.bmp",Sprites));
	std::string Huge=Sprites;
	Huge[20]=Huge[24]=1; //65536 more in each direction
	Write("skins/1/sprites.bmp","");
	Write("skins/2/sprites.bmp","no picture");
	Write("skins/3/sprites.bmp",Sprites.substr(0,Sprites.size()/2));
	Write("skins/4/sprites.bmp",Huge);
	Write("skins/5/sprites.bmp",Sprites);
	fs::resize_file(FOLDER+"skins/5/sprites.bmp",20*1024*1024);
	Open();
	for(int s=1;s<=5;s++)
	{
		Press(MenuKey::Down);
		CHECK(IsProblemShown()&&(Preview()==Default));
	}
	Press(MenuKey::Home);
	CHECK(!IsProblemShown());

	//Not the pictures of the skin before. IsProblemShown loads the default ones: only after the look at them
	Copy("skins/mario/sprites.bmp","skins/0/sprites.bmp");
	const Pixels Mario=ExpectedSkin("skins/0/sprites.bmp");
	Open();
	Press(MenuKey::Down);
	CHECK((Mario!=Default)&&(Preview()==Mario));
	Press(MenuKey::Down);
	CHECK((Preview()==Default)&&IsProblemShown());

	IsSkin=false;
	Write("maps/1/bmap.txt","");
	Write("maps/2/bmap.txt",GOOD_MAP.substr(0,200));
	Write("maps/3/bmap.txt",std::string(400,'\1'));
	Write("maps/4/bmap.txt",GOOD_MAP+";"+std::string(MAX_MAP_BYTES,'c'));
	DrawMapPreview(DefaultMap(),PREVIEW_LEFT,PREVIEW_TOP);
	const Pixels DefaultPlan=Preview();
	Open();
	for(int m=1;m<=4;m++)
	{
		Press(MenuKey::Down);
		CHECK(IsProblemShown()&&(Preview()==DefaultPlan));
	}
	CHECK(!PressEnter()&&(strcmp(Value(),"4")==0)); //The player can repair it
}

//In the folders, and nothing else
static void TestLists(void)
{
	const std::string Long(100,'W');
	for(const bool IsSkinNow: {true,false})
	{
		IsSkin=IsSkinNow;
		CHECK(Make().Controls[0].Lines==std::vector<std::string>{LSZ_DEFAULT});
		Open();
		CHECK(Press(MenuKey::End,3));
		CHECK(!PressEnter()&&(Value()[0]=='\0'));

		const std::string Folder=IsSkin?"skins/":"maps/",File=IsSkin?"/sprites.bmp":"/bmap.txt";
		for(int n=0;n<300;n++)
		{
			fs::create_directories(FOLDER+Folder+"n"+std::to_string(1000+n));
			if(!IsSkin)
			{
				Write(Folder+"n"+std::to_string(1000+n)+File,GOOD_MAP);
			}
		}
		Write(Folder+Long+File,GOOD_MAP);
		Write(Folder+"éł日"+File,GOOD_MAP);
		Write(Folder+"a_file","x");
		const std::vector<std::string> Lines=Make().Controls[0].Lines;
		CHECK((Lines.size()==303)&&(Lines[1]=="n1000")&&(Lines[300]=="n1299")&&(Lines[301]==Long)&&(Lines[302]=="éł日"));

		Open();
		Press(MenuKey::End);
		CHECK(!PressEnter()&&(strcmp(Value(),"éł日")==0));
		Open(); //At the present one
		Press(MenuKey::Up);
		CHECK(!PressEnter()&&(Value()==Long));
	}
}

static void TestKeptOrNot(void)
{
	IsSkin=false;
	for(const char* szMap: {"a","b","c"})
	{
		Write(std::string("maps/")+szMap+"/bmap.txt",GOOD_MAP);
	}
	strcpy(Settings.szSelMap,"b");
	Open();
	ClickLine(1);
	CHECK(!ClickButton(LSZ_CANCEL)&&(strcmp(Value(),"b")==0));
	Open();
	Press(MenuKey::Down);
	CHECK(!TheMenu.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&(strcmp(Value(),"b")==0));
	Open();
	ClickLine(3);
	CHECK(!ClickLine(3,2)&&(strcmp(Value(),"c")==0)); //A double click
	Open();
	CHECK(ClickButton(LSZ_DEFAULT)&&(strcmp(Value(),"c")==0));
	CHECK(!ClickButton(LSZ_OK)&&(Value()[0]=='\0'));

	strcpy(Settings.szSelMap,"gone");
	Open();
	CHECK(!PressEnter()&&(Value()[0]=='\0'));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestSkinPreview);
	RUN(TestPreviewHoldsAll);
	RUN(TestMapPreview);
	RUN(TestDamaged);
	RUN(TestLists);
	RUN(TestKeptOrNot);

	CloseDrawing();
	fs::remove_all(FOLDER);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
