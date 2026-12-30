#include "ui/mappreview.h"
#include "drawntext.h"
#include "platform/files.h"
#include <string>

static const int LEFT=100,TOP=50;

static void Setup(void)
{
	OpenWithFont();
}

static uint32_t ExpectedColor(const struct MapPlan& Plan,int Column,int Row)
{
	for(int p=MAX_PLAYERS-1;p>=0;p--)
	{
		if((Plan.Starts[2*p]==Column)&&(Plan.Starts[2*p+1]==Row))
		{
			return PLAYER_COLORS[p];
		}
	}
	return Plan.IsWall[Column][Row]?0x000000:0x808080;
}

static bool IsDrawn(const struct MapPlan& Plan)
{
	int NbWrong=0;
	for(int y=0;y<PICTURE_HEIGHT;y++)
	{
		for(int x=0;x<PICTURE_WIDTH;x++)
		{
			const bool IsInside=(x>=LEFT)&&(x<LEFT+PREVIEW_WIDTH)&&(y>=TOP)&&(y<TOP+PREVIEW_HEIGHT);
			NbWrong+=ColorAt(x,y)!=(IsInside?ExpectedColor(Plan,(x-LEFT)/PREVIEW_CELL,(y-TOP)/PREVIEW_CELL):DARK);
		}
	}
	return NbWrong==0;
}

static void TestMapsOfTheGame(void)
{
	for(const char* szFile: {"bmap.txt","maps/circus/bmap.txt","maps/oldmap/bmap.txt"})
	{
		std::string Text;
		struct MapPlan Plan;
		CHECK(LoadFileData(std::string(DATA_FOLDER)+szFile,Text)&&ReadMap(Text,Plan));
		Erase();
		DrawMapPreview(Plan,LEFT,TOP);
		CHECK(IsDrawn(Plan));
	}
}

static void TestColors(void)
{
	struct MapPlan Plan=DefaultMap();
	DrawMapPreview(Plan,0,0);
	const int RIGHT=PREVIEW_WIDTH-1,BOTTOM=PREVIEW_HEIGHT-1;
	CHECK((ColorAt(0,0)==0x1414c8)&&(ColorAt(RIGHT,BOTTOM)==0x14c814)&&(ColorAt(RIGHT,0)==0xc81414)&&(ColorAt(0,BOTTOM)==0xc8c814));
	CHECK((ColorAt(PREVIEW_CELL,PREVIEW_CELL)==0)&&(ColorAt(2*PREVIEW_CELL,PREVIEW_CELL)==0x808080));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestMapsOfTheGame);
	RUN(TestColors);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
