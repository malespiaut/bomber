#include "core/game.h"
#include <cmath>

static const int CELL_SIZE=32; //In pixels
static const uint16_t FUSE_PICTURE_MS=500;
static const uint8_t MAX_REACH=20;
static const uint8_t MINE_TRIGGER_REACH=4;
static const int NONE=-1;

static int CellOf(float Position)
{
	return (int)lrintf(Position)/CELL_SIZE;
}

static uint8_t FirstPicture(uint8_t Kind)
{
	switch(Kind)
	{
	case BOMB_LONG: return PICTURE_LONG;
	case BOMB_SHORT: return PICTURE_SHORT;
	case BOMB_REMOTE: return PICTURE_REMOTE;
	case BOMB_MINE: return PICTURE_MINE;
	}
	return PICTURE_NORMAL; //A fake bomb too
}

static int FreeBomb(const Game& G,int Num)
{
	for(int b=0;b<MAX_BOMBS;b++)
	{
		if(!G.Bombs[Num][b].InUse)
		{
			return b;
		}
	}
	return NONE;
}

void CountBombs(Game& G)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;b<MAX_BOMBS;b++)
		{
			if(G.Bombs[p][b].InUse)
			{
				G.NumBombs[p]=b+1;
			}
		}
	}
}

void PlaceBomb(Game& G,int Num,uint8_t Kind,uint32_t Now)
{
	Bomber& P=G.Bombers[Num];
	const int X=CellOf(P.X);
	const int Y=CellOf(P.Y);
	const bool IsCounted=(Kind!=BOMB_MINE)&&(Kind!=BOMB_FAKE);
	if((G.Tiles[X][Y].Blocked!=0)||(IsCounted&&(P.BombsLeft==0)))
	{
		return;
	}

	const int b=FreeBomb(G,Num);
	if(b==NONE)
	{
		return;
	}

	Bomb& B=G.Bombs[Num][b];
	B={};
	B.X=X;
	B.Y=Y;
	B.Picture=B.FirstPicture=FirstPicture(Kind);
	B.LitAt=Now;
	B.PictureMs=FUSE_PICTURE_MS;
	B.InUse=true;
	B.Reach=P.Reach;
	if(IsCounted)
	{
		P.BombsLeft--;
	}
	if(Kind==BOMB_MINE)
	{
		P.MinesLeft--;
		B.TriggerReach=MINE_TRIGGER_REACH;
		B.Reach=MAX_REACH;
	}
	if(Kind==BOMB_FAKE)
	{
		B.Reach=0;
	}

	G.Tiles[X][Y].Blocked|=BLOCKED_BY_BOMB;
	CountBombs(G);
	G.Events.push_back({EventType::BombPlaced,Num,X,Y,b});
}
