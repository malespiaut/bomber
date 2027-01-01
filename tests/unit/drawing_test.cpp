#include "platform/drawing.h"
#include "check.h"
#include <SDL3/SDL.h>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

static const char FONT_FILE[]=DATA_FOLDER "LiberationSans-Bold.ttf";
static const char FILE_NAME[]="drawing_test.bmp";
static const int SPRITES_SIDE=512;

static constexpr uint32_t Rgb(int Red,int Green,int Blue)
{
	return uint32_t(Red&0xff)|uint32_t(Green&0xff)<<8|uint32_t(Blue&0xff)<<16;
}

static const uint32_t RED=Rgb(200,20,10);
static const uint32_t MAGENTA=Rgb(255,0,255);
static const uint32_t DARK=Rgb(1,2,3);

static void Setup(void)
{
	CHECK(OpenDrawing());
	CHECK(LoadFont(FONT_FILE));
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
}

static uint32_t ColorAt(int X,int Y)
{
	return GetPicture()[Y*PICTURE_WIDTH+X]&0xffffff;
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

//The colour of each pixel is its place, or magenta in the cells of an odd column
static uint32_t FileColor(int X,int Y)
{
	return X/SPRITE_SIZE%2!=0?MAGENTA:Rgb(X/2,Y/2,X%SPRITE_SIZE);
}

static void Append(std::string& Data,uint32_t Value,int Bytes)
{
	for(int b=0;b<Bytes;b++)
	{
		Data+=char(Value>>8*b);
	}
}

struct FileKind
{
	int Bits;
	int Compression; //0 for none
	int FourthByte;
	bool IsTopDown;
};
static const FileKind USUAL={24,0,0,false};

static std::string MakeHeaders(int Side,FileKind Kind,int PaletteSize)
{
	const int FILE_HEADER=14,INFO_HEADER=40;
	std::string Data("BM\0\0\0\0\0\0\0\0",10); //Nobody reads the size of the file
	Append(Data,FILE_HEADER+INFO_HEADER+PaletteSize,4);
	Append(Data,INFO_HEADER,4);
	Append(Data,Side,4);
	Append(Data,Kind.IsTopDown?-Side:Side,4);
	Append(Data,1,2);
	Append(Data,Kind.Bits,2);
	Append(Data,Kind.Compression,4);
	Data.append(20,'\0');
	return Data;
}

static std::string MakeBitmap(int Side,FileKind Kind)
{
	std::string Data=MakeHeaders(Side,Kind,0);
	const size_t Start=Data.size();
	for(int Line=0;Line<Side;Line++)
	{
		const int y=Kind.IsTopDown?Line:Side-1-Line;
		for(int x=0;x<Side;x++)
		{
			const uint32_t C=FileColor(x,y);
			Append(Data,Rgb(C>>16,C>>8,C)|uint32_t(Kind.FourthByte)<<24,Kind.Bits/8);
		}
		Data.resize(Start+(Data.size()-Start+3)/4*4);
	}
	return Data;
}

static void WriteFile(const std::string& Data)
{
	std::ofstream(FILE_NAME,std::ios::binary)<<Data;
}

static void WriteBitmap(int Side)
{
	WriteFile(MakeBitmap(Side,USUAL));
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

//The menus show a skin and keep their own sprites
static void TestTwoSets(void)
{
	WriteBitmap(SPRITES_SIDE);
	CHECK(LoadSpriteFile(FILE_NAME));
	WriteBitmap(1);
	CHECK(LoadSpriteFile(FILE_NAME,SpriteSet::Preview));
	remove(FILE_NAME);
	CHECK(!LoadSpriteFile(FILE_NAME,SpriteSet::Preview));
	DrawSprite(64,96,0,0,ColorKey::Used);
	UseSprites(SpriteSet::Preview);
	DrawSprite(64,96,32,0,ColorKey::Used);
	CHECK((ColorAt(0,0)==FileColor(64,96))&&(ColorAt(32,0)==FileColor(0,0)));
	UseSprites(SpriteSet::Game);
	DrawSprite(64,96,32,0,ColorKey::Used);
	CHECK(ColorAt(32,0)==FileColor(64,96));

	UseSprites(SpriteSet::Preview);
	WriteBitmap(SPRITES_SIDE);
	CHECK(OpenDrawing()&&LoadSpriteFile(FILE_NAME)); //Starts again with the first set
	DrawSprite(64,96,0,0,ColorKey::Used);
	CHECK(ColorAt(0,0)==FileColor(64,96));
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
static void PutNumber(int Place,int32_t Number)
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

	for(const int32_t Side: {2049,20000,0,-2049,std::numeric_limits<int32_t>::max(),std::numeric_limits<int32_t>::min()})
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

static void TestLogo(void)
{
	const int SIDE=2;
	DrawLogo(320,100);
	CHECK(CountAllDrawn()==0);
	WriteBitmap(SIDE);
	CHECK(LoadLogo(FILE_NAME));
	DrawLogo(320,100);
	CHECK((ColorAt(319,100)==FileColor(0,0))&&(ColorAt(320,101)==FileColor(SIDE-1,SIDE-1)));
	CHECK(CountAllDrawn()==SIDE*SIDE);

	//Another one, and none after a bad file
	const int Before=SDL_GetNumAllocations();
	CHECK(LoadLogo(FILE_NAME));
	CHECK(SDL_GetNumAllocations()==Before);
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
	WriteBitmap(PICTURE_HEIGHT+1);
	CHECK(!LoadLogo(FILE_NAME));
	DrawLogo(320,100);
	CHECK(CountAllDrawn()==0);
	remove(FILE_NAME);
	CHECK(!LoadLogo(FILE_NAME));
	CHECK(LoadLogo(DATA_FOLDER "logo.bmp"));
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

//As in a dedicated server
static void TestClosed(void)
{
	CloseDrawing();
	CloseDrawing();
	CHECK(LoadSpriteFile("missing.bmp"));
	CHECK(LoadFont("missing.ttf"));
	CHECK(LoadLogo("missing.bmp"));
	DrawLogo(320,0);
	DrawSprite(0,0,0,0,ColorKey::Used);
	FillArea(0,0,10,10,RED);
	WriteText("text",320,100,RED);
	CHECK(GetPicture()==NULL);
	CHECK(GetTextSize().Height==0);
}

static void TestBitmapFreed(void)
{
	WriteBitmap(1000);
	CHECK(LoadSpriteFile(FILE_NAME));
	const int Before=SDL_GetNumAllocations();
	CHECK(LoadSpriteFile(FILE_NAME));
	CHECK(SDL_GetNumAllocations()==Before);
	remove(FILE_NAME);
}

static int CountWrong(void)
{
	int Nb=0;
	DrawSprite(64,96,100,50,ColorKey::Used);
	for(int y=0;y<SPRITE_SIZE;y++)
	{
		for(int x=0;x<SPRITE_SIZE;x++)
		{
			Nb+=ColorAt(100+x,50+y)!=FileColor(64+x,96+y);
		}
	}
	return Nb;
}

//The fourth byte is no transparency. Painting programs leave anything there
static void TestFileKinds(void)
{
	for(const FileKind Kind: {FileKind{24,0,0,true},FileKind{32,0,0,false},FileKind{32,0,1,false},FileKind{32,0,128,false},FileKind{32,0,255,true}})
	{
		WriteBitmap(1); //Else the picture before would show through
		CHECK(LoadSpriteFile(FILE_NAME)&&(CountWrong()!=0));
		FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
		WriteFile(MakeBitmap(SPRITES_SIDE,Kind));
		CHECK(LoadSpriteFile(FILE_NAME));
		CHECK(CountWrong()==0);
		DrawSprite(32,0,0,0,ColorKey::Used);
		CHECK(ColorAt(0,0)==DARK);
	}

	//Two colours, then two lines of 4 times the second one
	std::string Data=MakeHeaders(4,{8,1,0,false},256*4);
	Append(Data,0,4);
	Append(Data,0xc8140a,4); //Red comes last
	Data.resize(Data.size()+254*4);
	Data+=std::string("\4\1\0\0\4\1\0\0\4\1\0\0\4\1\0\1",16);
	WriteFile(Data);
	CHECK(LoadSpriteFile(FILE_NAME));
	DrawSprite(0,0,0,0,ColorKey::Used);
	CHECK((ColorAt(0,0)==RED)&&(ColorAt(31,31)==RED));
	remove(FILE_NAME);
}

//Of another player: none may write outside of the sprites or end the game
static void TestDamagedFiles(void)
{
	const FileKind KINDS[]={USUAL,{8,1,0,false},{4,2,0,false},{8,0,0,false},{1,0,0,true},{16,3,0,false},{32,3,0,false}};
	uint32_t Dice=1;
	for(int f=0;f<1500;f++)
	{
		const int Side=1+f%40;
		std::string Data=MakeHeaders(Side,KINDS[f%7],f%3*64);
		for(int b=0;b<Side*Side;b++)
		{
			Dice=Dice*1103515245+12345;
			Data+=char(Dice>>16);
		}
		for(int c=0;c<f%4;c++)
		{
			Dice=Dice*1103515245+12345;
			Data[10+(Dice>>16)%44]=char(Dice>>8);
		}
		Data.resize(Data.size()-f%50);
		WriteFile(Data);
		LoadSpriteFile(FILE_NAME);
		DrawSprite(0,0,0,0,ColorKey::Used);
	}
	WriteBitmap(SPRITES_SIDE);
	CHECK(LoadSpriteFile(FILE_NAME)&&(CountWrong()==0));
	remove(FILE_NAME);
}

static void TestFont(void)
{
	CloseDrawing();
	CHECK(OpenDrawing());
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

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestSprite);
	RUN(TestColorKey);
	RUN(TestTwoSets);
	RUN(TestBadSpriteFile);
	RUN(TestHugeSprites);
	RUN(TestStretchedSprites);
	RUN(TestLogo);
	RUN(TestFilledArea);
	RUN(TestText);
	RUN(TestClosed);
	RUN(TestBitmapFreed);
	RUN(TestFont);
	RUN(TestStrangeText);
	RUN(TestFileKinds);
	RUN(TestDamagedFiles);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
