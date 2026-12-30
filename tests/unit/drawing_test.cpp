//DirectDraw in memory, and a real window at the end
#include <windows.h>
#include "platform/drawing.h"
#include "check.h"
#include "softddraw.h"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

extern IDirectDraw7* pDirectDraw;
extern IDirectDrawSurface7* pPicture;
extern IDirectDrawSurface7* pSprites;

static const char FONT_FILE[]=DATA_FOLDER "LiberationSans-Bold.ttf";
static const char FILE_NAME[]="drawing_test.bmp";
static const int SPRITES_SIDE=512;
static const uint32_t RED=RGB(200,20,10);
static const uint32_t MAGENTA=RGB(255,0,255);
static const uint32_t DARK=RGB(1,2,3);

static SoftDDraw Soft;

static void Setup(void)
{
	CloseDrawing();
	pDirectDraw=&Soft;
	CHECK(OpenDrawing(NULL,ScreenMode::Full));
	CHECK(LoadFont(FONT_FILE));
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
}

static uint32_t ColorAt(int X,int Y)
{
	const DWORD Pixel=static_cast<SoftSurface*>(pPicture)->GetColor(X,Y);
	return RGB(Pixel>>16,Pixel>>8,Pixel);
}

//How many pixels of the picture are not DARK, in a part of it
static int CountDrawn(int Left,int Top,int Right,int Bottom)
{
	int Nb=0;
	for(int y=Top;y<Bottom;y++)
	{
		for(int x=Left;x<Right;x++)
		{
			Nb+=ColorAt(x,y)!=DARK;
		}
	}
	return Nb;
}

static int CountAllDrawn(void)
{
	return CountDrawn(0,0,PICTURE_WIDTH,PICTURE_HEIGHT);
}

//24 bits. The colour of each pixel is its place, or magenta in the cells of an odd column
static uint32_t FileColor(int X,int Y)
{
	return X/SPRITE_SIZE%2!=0?MAGENTA:RGB(X/2,Y/2,X%SPRITE_SIZE);
}

static void WriteBitmap(int Side)
{
	BITMAPFILEHEADER File={};
	BITMAPINFOHEADER Info={};
	std::string Bits;
	for(int y=Side-1;y>=0;y--)
	{
		std::string Line;
		for(int x=0;x<Side;x++)
		{
			const uint32_t Color=FileColor(x,y);
			Line+={char(GetBValue(Color)),char(GetGValue(Color)),char(GetRValue(Color))};
		}
		Line.resize((Line.size()+3)/4*4);
		Bits+=Line;
	}
	File.bfType='B'|('M'<<8);
	File.bfOffBits=sizeof(File)+sizeof(Info);
	File.bfSize=File.bfOffBits+Bits.size();
	Info.biSize=sizeof(Info);
	Info.biWidth=Info.biHeight=Side;
	Info.biPlanes=1;
	Info.biBitCount=24;
	std::ofstream Out(FILE_NAME,std::ios::binary);
	Out.write((const char*)&File,sizeof(File));
	Out.write((const char*)&Info,sizeof(Info));
	Out<<Bits;
}

static void TestSprite(void)
{
	WriteBitmap(SPRITES_SIDE);
	CHECK(LoadSpriteFile(FILE_NAME));
	DrawSprite(64,96,100,50,ColorKey::Used);
	int NbWrong=0;
	for(int y=0;y<SPRITE_SIZE;y++)
	{
		for(int x=0;x<SPRITE_SIZE;x++)
		{
			NbWrong+=ColorAt(100+x,50+y)!=FileColor(64+x,96+y);
		}
	}
	CHECK(NbWrong==0);
	CHECK(CountAllDrawn()==SPRITE_SIZE*SPRITE_SIZE);
	remove(FILE_NAME);
}

static void TestColorKey(void)
{
	WriteBitmap(SPRITES_SIDE);
	CHECK(LoadSpriteFile(FILE_NAME));
	DrawSprite(32,0,0,0,ColorKey::Used);
	CHECK(CountAllDrawn()==0);
	DrawSprite(32,0,0,0,ColorKey::Ignored);
	CHECK((ColorAt(0,0)==MAGENTA)&&(ColorAt(31,31)==MAGENTA)&&(CountAllDrawn()==SPRITE_SIZE*SPRITE_SIZE));
	remove(FILE_NAME);
}

static void TestBadSpriteFile(void)
{
	CHECK(!LoadSpriteFile("missing.bmp"));
	CHECK(!LoadSpriteFile(""));
	std::ofstream(FILE_NAME)<<"no picture";
	CHECK(!LoadSpriteFile(FILE_NAME));
	remove(FILE_NAME);
}

//Of the file made last
static void PutNumber(int Place,LONG Number)
{
	std::fstream File(FILE_NAME,std::ios::binary|std::ios::in|std::ios::out);
	File.seekp(Place);
	File.write((const char*)&Number,sizeof(Number));
}

//A skin of another player: small on the disk, but not in the memory
static void TestHugeSprites(void)
{
	const int WIDTH_PLACE=18,HEIGHT_PLACE=22;
	WriteBitmap(2048);
	CHECK(LoadSpriteFile(FILE_NAME));
	WriteBitmap(2049);
	CHECK(!LoadSpriteFile(FILE_NAME));

	for(const LONG Side: {LONG(2049),LONG(20000),LONG(0),LONG(-2049),LONG_MAX,LONG_MIN})
	{
		WriteBitmap(4);
		PutNumber(HEIGHT_PLACE,Side);
		CHECK(!LoadSpriteFile(FILE_NAME));
		WriteBitmap(4);
		PutNumber(WIDTH_PLACE,Side);
		CHECK(!LoadSpriteFile(FILE_NAME));
	}

	WriteBitmap(4);
	std::filesystem::resize_file(FILE_NAME,17*1024*1024+1);
	CHECK(!LoadSpriteFile(FILE_NAME));
	std::filesystem::resize_file(FILE_NAME,30);
	CHECK(!LoadSpriteFile(FILE_NAME));
	remove(FILE_NAME);
}

static void TestStretchedSprites(void)
{
	WriteBitmap(1);
	CHECK(LoadSpriteFile(FILE_NAME));
	DrawSprite(SPRITES_SIDE-SPRITE_SIZE,SPRITES_SIDE-SPRITE_SIZE,0,0,ColorKey::Used);
	CHECK((ColorAt(0,0)==FileColor(0,0))&&(ColorAt(31,31)==FileColor(0,0)));
	remove(FILE_NAME);
}

static void TestFilledArea(void)
{
	FillArea(10,20,3,2,RED);
	CHECK((ColorAt(10,20)==RED)&&(ColorAt(12,21)==RED)&&(CountAllDrawn()==6));

	//Only the part inside
	FillArea(-5,-5,6,7,RED);
	CHECK((ColorAt(0,1)==RED)&&(CountAllDrawn()==8));
	FillArea(639,478,100,100,RED);
	CHECK((ColorAt(639,479)==RED)&&(CountAllDrawn()==10));

	FillArea(-5,0,5,5,RED);
	FillArea(640,0,5,5,RED);
	FillArea(5,5,0,5,RED);
	FillArea(5,5,5,-1,RED);
	CHECK(CountAllDrawn()==10);
}

static void TestText(void)
{
	const struct TextSize Size=GetTextSize();
	CHECK((Size.Width>0)&&(Size.Height>0));
	WriteText("MMMM",320,100,RED);
	const int Nb=CountAllDrawn();
	CHECK(Nb>0);
	const int Half=4*Size.Width; //More than half of the text
	CHECK(CountDrawn(320-Half,100,320+Half,100+Size.Height)==Nb);
	const int NbLeft=CountDrawn(0,0,320,480);
	CHECK((NbLeft>Nb/3)&&(NbLeft<2*Nb/3)); //In the middle
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);

	WriteText("",320,100,RED);
	CHECK(CountAllDrawn()==0);
	WriteText("MMMMMMMM",320,100,RED,20);
	const int NbShort=CountAllDrawn();
	CHECK((NbShort>0)&&(CountDrawn(310,100,330,100+Size.Height)==NbShort));
}

//Another program may hold the picture
static void TestTextRefused(void)
{
	SoftSurface& Picture=*static_cast<SoftSurface*>(pPicture);
	Picture.hrLock=DDERR_SURFACELOST;
	WriteText("text",320,100,RED);
	CHECK(CountAllDrawn()==0);
	Picture.hrLock=DD_OK;
	WriteText("text",320,100,RED);
	CHECK(CountAllDrawn()>0);
}

//As in a dedicated server
static void TestClosed(void)
{
	CloseDrawing();
	CloseDrawing();
	CHECK(LoadSpriteFile("missing.bmp"));
	CHECK(LoadFont("missing.ttf"));
	DrawSprite(0,0,0,0,ColorKey::Used);
	FillArea(0,0,10,10,RED);
	WriteText("text",320,100,RED);
	ShowPicture(Pace::OfScreen);
	CHECK(GetTextSize().Height==0);
}

class NoScreen: public SoftDDraw
{
	STDMETHODIMP SetDisplayMode(DWORD,DWORD,DWORD,DWORD,DWORD) {return DDERR_UNSUPPORTEDMODE;}
};

static void TestNoFullScreen(void)
{
	static NoScreen Refuses;
	CloseDrawing();
	pDirectDraw=&Refuses;
	CHECK(!OpenDrawing(NULL,ScreenMode::Full));
	CHECK(pDirectDraw==NULL);
}

static FakeDDraw Fake;

static void OpenFake(int BitCount,int Pitch,HWND hWindow=NULL,ScreenMode Mode=ScreenMode::Window)
{
	CloseDrawing();
	Fake.Surface.Init(PICTURE_WIDTH,PICTURE_HEIGHT+SPRITE_SIZE,BitCount,Pitch); //Enough lines for the sprites
	Fake.Caps.clear();
	pDirectDraw=&Fake;
	CHECK(OpenDrawing(hWindow,Mode));
}

static void TestPicturesInMemory(void)
{
	OpenFake(32,PICTURE_WIDTH*4);
	CHECK(Fake.Caps.size()==2); //The picture and the sprites
	for(const DWORD Caps: Fake.Caps)
	{
		CHECK(Caps==(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_SYSTEMMEMORY));
	}
}

//Windows takes the size of the screen back when another program comes to the front
static void TestFullScreenAgain(void)
{
	const HWND hGame=CreateWindow("STATIC","",WS_POPUP|WS_VISIBLE,0,0,100,100,NULL,NULL,NULL,NULL);
	const HWND hOther=CreateWindow("STATIC","",WS_POPUP|WS_VISIBLE,0,0,100,100,NULL,NULL,NULL,NULL);
	SetForegroundWindow(hGame);
	OpenFake(32,PICTURE_WIDTH*4,hGame,ScreenMode::Full);
	Fake.NbFullScreens=0;
	ShowPicture(Pace::Free);
	SetForegroundWindow(hOther);
	ShowPicture(Pace::Free);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==0);
	SetForegroundWindow(hGame);
	ShowPicture(Pace::Free);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==1);

	//A window leaves the screen as it is
	OpenFake(32,PICTURE_WIDTH*4,hGame,ScreenMode::Window);
	SetForegroundWindow(hOther);
	ShowPicture(Pace::Free);
	SetForegroundWindow(hGame);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==1);
	CloseDrawing();
	DestroyWindow(hOther);
	DestroyWindow(hGame);
}

static void TestSpriteBits(void)
{
	const int PITCH=PICTURE_WIDTH*4+32;
	const std::vector<BYTE>& Bits=Fake.Surface.Bits;
	WriteBitmap(1);

	OpenFake(32,PITCH);
	CHECK(LoadSpriteFile(FILE_NAME));
	const BYTE* pLastLine=&Bits[(SPRITES_SIDE-1)*PITCH];
	CHECK((Bits[3]==0)&&(Bits[2]==0xff));
	CHECK((pLastLine[SPRITES_SIDE*4-1]==0)&&(pLastLine[SPRITES_SIDE*4+3]==0xff));

	//A window on a 16-bit screen
	OpenFake(16,PICTURE_WIDTH*2);
	CHECK(LoadSpriteFile(FILE_NAME));
	CHECK(Bits==std::vector<BYTE>(Bits.size(),0xff));
	CHECK(LoadFont(FONT_FILE));
	WriteText("text",320,100,RGB(0,0,255));
	const WORD* const pPixels=(const WORD*)&Bits[0];
	CHECK(std::count(pPixels,pPixels+PICTURE_WIDTH*PICTURE_HEIGHT,WORD(0x001f))>0);

	OpenFake(32,PITCH);
	Fake.Surface.hrLock=DDERR_SURFACELOST;
	LoadSpriteFile(FILE_NAME);
	CHECK(Bits[3]==0xff);
	remove(FILE_NAME);
}

static size_t GetFreeAddresses(void)
{
	size_t Free=0;
	MEMORY_BASIC_INFORMATION Info;
	for(char* ptr=0;VirtualQuery(ptr,&Info,sizeof(Info))!=0;ptr+=Info.RegionSize)
	{
		if(Info.State==MEM_FREE)
		{
			Free+=Info.RegionSize;
		}
	}
	return Free;
}

static void TestBitmapFreed(void)
{
	WriteBitmap(1000); //3 MB
	CHECK(LoadSpriteFile(FILE_NAME));
	const size_t Before=GetFreeAddresses();
	for(int b=0;b<20;b++)
	{
		CHECK(LoadSpriteFile(FILE_NAME));
	}
	CHECK(GetFreeAddresses()+10000000>Before);
	remove(FILE_NAME);
}

static void TestFont(void)
{
	CloseDrawing();
	pDirectDraw=&Soft;
	CHECK(OpenDrawing(NULL,ScreenMode::Full));
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
	std::ofstream(FILE_NAME)<<"no font";
	CHECK(!LoadFont("missing.ttf")&&!LoadFont("")&&!LoadFont(FILE_NAME));
	remove(FILE_NAME);
	WriteText("text",320,100,RED);
	CHECK((GetTextSize().Height==0)&&(CountAllDrawn()==0));
	CHECK(LoadFont(FONT_FILE)&&LoadFont(FONT_FILE));
	WriteText("text",320,100,RED);
	CHECK((GetTextSize().Height>0)&&(CountAllDrawn()>0));
}

//A message of another player can hold anything
static void TestStrangeText(void)
{
	WriteText("\xff\xfe t\xe9xt \xc3",320,100,RED);
	WriteText(std::string("a\0b\n\t\x01",6),320,150,RED);
	WriteText(std::string(5000,'W'),320,200,RED);
	CHECK((ColorAt(0,205)!=ColorAt(1,205))||(CountDrawn(0,200,PICTURE_WIDTH,220)>1000));
	WriteText("text",-1000000,0,RED);
	WriteText("text",320,1000000,RED);
}

//The real DirectDraw. The picture must fill the window, wherever it is
static void TestRealWindow(void)
{
	CloseDrawing();
	const HWND hWindow=CreateWindow("STATIC","",WS_POPUP,1,2,100,100,NULL,NULL,NULL,NULL);
	CHECK(OpenDrawing(hWindow,ScreenMode::Window));
	//The screen of the tests is as small as the picture: nothing may be outside
	SetWindowPos(hWindow,NULL,0,0,0,0,SWP_NOSIZE|SWP_NOZORDER);
	RECT Inside;
	GetClientRect(hWindow,&Inside);
	CHECK((Inside.right==PICTURE_WIDTH)&&(Inside.bottom==PICTURE_HEIGHT));

	WriteBitmap(SPRITES_SIDE);
	CHECK(LoadSpriteFile(FILE_NAME));
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,RED);
	DrawSprite(32,0,0,0,ColorKey::Used);
	DrawSprite(32,0,PICTURE_WIDTH-SPRITE_SIZE,PICTURE_HEIGHT-SPRITE_SIZE,ColorKey::Ignored);
	ShowPicture(Pace::Free);
	const HDC hDC=GetDC(hWindow);
	CHECK((GetPixel(hDC,0,0)==RED)&&(GetPixel(hDC,607,479)==RED));
	CHECK((GetPixel(hDC,608,448)==MAGENTA)&&(GetPixel(hDC,639,479)==MAGENTA));
	ReleaseDC(hWindow,hDC);
	ShowPicture(Pace::OfScreen);
	CloseDrawing();
	DestroyWindow(hWindow);
	remove(FILE_NAME);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	CoInitialize(NULL);

	RUN(TestSprite);
	RUN(TestColorKey);
	RUN(TestBadSpriteFile);
	RUN(TestHugeSprites);
	RUN(TestStretchedSprites);
	RUN(TestFilledArea);
	RUN(TestText);
	RUN(TestTextRefused);
	RUN(TestClosed);
	RUN(TestNoFullScreen);
	RUN(TestPicturesInMemory);
	RUN(TestFullScreenAgain);
	RUN(TestSpriteBits);
	RUN(TestBitmapFreed);
	RUN(TestFont);
	RUN(TestStrangeText);
	RUN(TestRealWindow);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
