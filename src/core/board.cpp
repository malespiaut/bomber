#include "core/game.h"

bool IsBlocked(const Game& G,int X,int Y)
{
	if((X<0)||(Y<0)||(X>=BOARD_WIDTH)||(Y>=BOARD_HEIGHT))
		return true;
	const Tile& T=G.Tiles[X][Y];
	return (T.Type==TILE_WALL)||(T.Type==TILE_CRATE)||(T.Blocked!=0);
}

static bool IsOpen(const Game& G,int X,int Y)
{
	return (X>=0)&&(Y>=0)&&(X<BOARD_WIDTH)&&(Y<BOARD_HEIGHT)&&(G.Tiles[X][Y].Type!=TILE_WALL);
}

static uint8_t FloorPicture(const Game& G,int X,int Y)
{
	//For each set of open sides: up 1, right 2, down 4, left 8
	const uint8_t PICTURES[]={15,12,13,3,14,5,0,9,11,2,4,8,1,10,7,6};
	int Open=0;
	if(IsOpen(G,X,Y-1))
	{
		Open|=1;
	}
	if(IsOpen(G,X+1,Y))
	{
		Open|=2;
	}
	if(IsOpen(G,X,Y+1))
	{
		Open|=4;
	}
	if(IsOpen(G,X-1,Y))
	{
		Open|=8;
	}
	return PICTURES[Open];
}

void SetFloorPictures(Game& G)
{
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			if(G.Tiles[x][y].Type!=TILE_WALL)
			{
				G.Tiles[x][y].FloorPicture=FloorPicture(G,x,y);
			}
		}
	}
}

void SetTile(Game& G,int X,int Y,uint8_t Type,uint8_t Bonus)
{
	G.Tiles[X][Y]={Type,Bonus,FloorPicture(G,X,Y),0};
}
