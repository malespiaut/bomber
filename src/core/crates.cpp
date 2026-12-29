#include "core/crates.h"
#include "core/game.h"
#include <cstdlib>

static const int FREE_DISTANCE=4; //Around a starting place

static bool IsNearStart(const uint8_t* Starts,int X,int Y)
{
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		if(abs(X-Starts[2*p])+abs(Y-Starts[2*p+1])<FREE_DISTANCE)
		{
			return true;
		}
	}
	return false;
}

void AddCrates(Game& G,const uint8_t* Starts,int Percent,const uint8_t* Weights)
{
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			Tile& T=G.Tiles[x][y];
			if(T.Type==TILE_WALL)
			{
				continue;
			}

			//Drawn for every cell: another order gives other boards
			const bool IsDrawn=NextRandom(G.Dice)%99<Percent;
			if(IsDrawn&&!IsNearStart(Starts,x,y))
			{
				T.Type=TILE_CRATE;
				T.Bonus=ChooseBonus(G.Dice,Weights);
			}
		}
	}
}

int ChooseBonus(Random& Dice,const uint8_t* Weights)
{
	int Total=0;
	for(int b=0;b<=NUM_BONUS;b++)
	{
		Total+=Weights[b];
	}
	if(Total==0)
	{
		return 0;
	}

	int Drawn=RandomBetween(Dice,1,Total);
	for(int b=0;b<=NUM_BONUS;b++)
	{
		if(Drawn<=Weights[b])
		{
			return b;
		}
		Drawn-=Weights[b];
	}
	return 0;
}
