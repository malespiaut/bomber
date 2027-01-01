#ifndef _PLATFORM_DRAWING_H_
#define _PLATFORM_DRAWING_H_
#include <cstdint>
#include <string>

//Everything is drawn on one picture in memory: platform/window.h shows it. Without
//OpenDrawing, as in a dedicated server, the functions below do nothing.
//Colors are 0xBBGGRR
const int PICTURE_WIDTH=640;
const int PICTURE_HEIGHT=480;
const int SPRITE_SIZE=32; //Wide and high

enum class ColorKey
{
	Ignored,
	Used //What is (255, 0, 255) in the sprites stays as it was in the picture
};

enum class SpriteSet
{
	Game,
	Preview //Of a skin that the player looks at in the menus. They keep their own sprites
};

struct TextSize
{
	int Width; //Of a letter, on average
	int Height;
};

bool OpenDrawing(void); //False without enough memory
void CloseDrawing(void);

//A picture of all sprites. Another size than 512x512 is stretched. False for a bad file,
//or one larger than 2048x2048
bool LoadSpriteFile(const std::string& Path,SpriteSet Set=SpriteSet::Game);
void UseSprites(SpriteSet Set); //From now on. At first those of the game

//The name of the game. False for a bad file, or one larger than the picture. Then none is drawn
bool LoadLogo(const std::string& Path);
void DrawLogo(int Middle,int Top);

//For the texts. False for a bad file. Never one of a skin: the library trusts it
bool LoadFont(const std::string& Path);

//FromX, FromY: its place in the sprites. What is outside of the picture is left out, here and below
void DrawSprite(int FromX,int FromY,int X,int Y,ColorKey Key);
void FillArea(int X,int Y,int Width,int Height,uint32_t Color);
//In UTF-8
void WriteText(const std::string& Text,int Middle,int Top,uint32_t Color,int MaxWidth=PICTURE_WIDTH); //Cuts both ends
struct TextSize GetTextSize(void); //0 without a font, here and below
int GetTextWidth(const std::string& Text);

//Line by line from the top. The highest byte of each pixel can hold anything. NULL when closed
const uint32_t* GetPicture(void);
#endif
