//Looks for what a test drew on the picture
#ifndef _DRAWNTEXT_H_
#define _DRAWNTEXT_H_
#include "core/settings.h"
#include "platform/drawing.h"
#include "check.h"
#include <string>

static const uint32_t DARK=0x030201;

static void Erase(void)
{
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,DARK);
}

static void OpenWithFont(void)
{
	CHECK(OpenDrawing()&&LoadFont(DATA_FOLDER "LiberationSans-Bold.ttf"));
	Erase();
}

static uint32_t ColorAt(int X,int Y)
{
	return GetPicture()[Y*PICTURE_WIDTH+X]&0xffffff;
}

static std::string Repeat(const std::string& Letter,int Count)
{
	std::string Text;
	for(int l=0;l<Count;l++)
	{
		Text+=Letter;
	}
	return Text;
}

//The longest names that fit in the memory of the game
static const std::string LONG_NAMES[]={
	Repeat("W",BMAX_NAME-1),
	Repeat("É",(BMAX_NAME-1)/2),
	Repeat("@",BMAX_NAME-1),
	Repeat("—",(BMAX_NAME-1)/3),
	Repeat("E\u0301",(BMAX_NAME-1)/3),
	Repeat("日",(BMAX_NAME-1)/3), //Not in the font
};
#endif
