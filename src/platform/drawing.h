#ifndef _PLATFORM_DRAWING_H_
#define _PLATFORM_DRAWING_H_
#include <cstdint>
#include <string>

//Everything is drawn on one picture in memory. Without OpenDrawing, as in a dedicated
//server, the functions below do nothing
const int PICTURE_WIDTH=640;
const int PICTURE_HEIGHT=480;
const int SPRITE_SIZE=32; //Wide and high

enum class ScreenMode
{
	Window,
	Full
};

enum class ColorKey
{
	Ignored,
	Used //What is (255, 0, 255) in the sprites stays as it was in the picture
};

enum class Pace
{
	Free,
	OfScreen //Waits until the screen has shown the last picture
};

struct TextSize
{
	int Width; //Of a letter, on average
	int Height;
};

//Window: its handle. False if it can not draw
bool OpenDrawing(void* Window,ScreenMode Mode);
void CloseDrawing(void);

//A picture of all sprites. Another size than 512x512 is stretched. False for a bad file,
//or one larger than 2048x2048
bool LoadSpriteFile(const std::string& Path);

//For the texts. False for a bad file. Never one of a skin: the library trusts it
bool LoadFont(const std::string& Path);

//FromX, FromY: its place in the sprites. It must fit in the picture
void DrawSprite(int FromX,int FromY,int X,int Y,ColorKey Key);

//Colors are 0xBBGGRR. What is outside of the picture is left out
void FillArea(int X,int Y,int Width,int Height,uint32_t Color);
//In UTF-8
void WriteText(const std::string& Text,int Middle,int Top,uint32_t Color,int MaxWidth=PICTURE_WIDTH); //Cuts both ends
struct TextSize GetTextSize(void); //0 without a font

void ShowPicture(Pace Speed);
#endif
