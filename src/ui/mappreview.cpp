#include "ui/mappreview.h"
#include "platform/drawing.h"

static void FillCell(int Left,int Top,int Column,int Row,uint32_t Color)
{
	FillArea(Left+Column*PREVIEW_CELL,Top+Row*PREVIEW_CELL,PREVIEW_CELL,PREVIEW_CELL,Color);
}

void DrawMapPreview(const struct MapPlan& Plan,int Left,int Top)
{
	const uint32_t WALL=0x000000,FLOOR=0x808080;
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			FillCell(Left,Top,x,y,Plan.IsWall[x][y]?WALL:FLOOR);
		}
	}
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		FillCell(Left,Top,Plan.Starts[2*p],Plan.Starts[2*p+1],PLAYER_COLORS[p]);
	}
}
