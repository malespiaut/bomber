#include "core/game.h"
#include <algorithm>
#include <cstdlib>

static const uint8_t MINE_TRIGGER_REACH=4;
static const uint32_t MINE_READY_MS=4000;

static const uint32_t FIRST_BLAST_MS=90; //Of the first picture
static const int BLAST_PICTURES=4;
static const int CRATE_PICTURES=6; //Of a crate that burns

static const int NONE=-1;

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

void ClearBombs(Game& G)
{
	for(auto& Bombs: G.Bombs)
	{
		for(Bomb& B: Bombs)
		{
			B.InUse=false;
		}
	}
	for(auto& Blasts: G.Blasts)
	{
		for(Blast& B: Blasts)
		{
			B.InUse=false;
		}
	}
}

void PlaceBomb(Game& G,int Num,uint8_t Kind)
{
	Bomber& P=G.Bombers[Num];
	const int X=TileOf(P.X);
	const int Y=TileOf(P.Y);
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
	B.LitAt=G.Now;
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
	G.Events.push_back({EventType::BombPlaced,Num,X,Y,b,NONE});
}

void CountBlasts(Game& G)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;b<MAX_BLASTS;b++)
		{
			if(G.Blasts[p][b].InUse)
			{
				G.NumBlasts[p]=b+1;
			}
		}
	}
}

bool AddBomb(Game& G,int Num,int Index,const Bomb& New)
{
	const int b=G.Bombs[Num][Index].InUse?FreeBomb(G,Num):Index;
	if(b==NONE)
	{
		return false;
	}
	G.Bombs[Num][b]=New;
	G.Bombs[Num][b].InUse=true;
	G.Tiles[New.X][New.Y].Blocked=BLOCKED_BY_BOMB;
	CountBombs(G);
	return true;
}

int FindBomb(const Game& G,int Num,int X,int Y)
{
	for(int b=0;b<G.NumBombs[Num];b++)
	{
		const Bomb& B=G.Bombs[Num][b];
		if(B.InUse&&(B.X==X)&&(B.Y==Y))
		{
			return b;
		}
	}
	return NONE;
}

//Already burning for this player, else a free one
static int FindBlast(const Game& G,int Num,int X,int Y)
{
	int Free=NONE;
	for(int b=0;b<MAX_BLASTS;b++)
	{
		const Blast& B=G.Blasts[Num][b];
		if(B.InUse&&(B.X==X)&&(B.Y==Y))
		{
			return b;
		}
		if(!B.InUse&&(Free==NONE))
		{
			Free=b;
		}
	}
	return Free;
}

static void AddBlast(Game& G,int Num,int X,int Y)
{
	Tile& T=G.Tiles[X][Y];
	const int b=FindBlast(G,Num,X,Y);
	if((T.Type==TILE_WALL)||(b==NONE))
	{
		return;
	}

	//It starts again
	Blast& B=G.Blasts[Num][b];
	B.LitAt=G.Now;
	if(B.InUse)
	{
		B.Picture=B.Type==TILE_CRATE?1:0;
		return;
	}

	B.X=X;
	B.Y=Y;
	B.InUse=true;
	B.PictureMs=BLAST_PICTURE_MS;
	B.Type=T.Type;
	B.Picture=T.Type==TILE_CRATE?1:0;
	CountBlasts(G);

	//A crate protects its bonus from this blast
	if(T.Type==TILE_CRATE)
	{
		T.Type=TILE_FLOOR;
		T.Blocked|=BLOCKED_BY_BLAST;
	}
	else if(T.Bonus!=0)
	{
		T.Bonus=0;
		G.Events.push_back({EventType::BonusGone,Num,X,Y,b,NONE});
	}
}

static bool HitBombs(Game& G,int X,int Y)
{
	bool IsHit=false;
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;b<G.NumBombs[p];b++)
		{
			Bomb& B=G.Bombs[p][b];
			if(B.InUse&&(B.X==X)&&(B.Y==Y))
			{
				B.MustExplode=1;
				IsHit=true;
			}
		}
	}
	return IsHit;
}

static void SendBlast(Game& G,int Num,const Bomb& B,int dx,int dy)
{
	for(int d=1;d<=B.Reach;d++)
	{
		const int X=B.X+d*dx;
		const int Y=B.Y+d*dy;
		if((X<0)||(Y<0)||(X>=BOARD_WIDTH)||(Y>=BOARD_HEIGHT))
		{
			return;
		}
		if((G.Tiles[X][Y].Blocked!=0)&&HitBombs(G,X,Y))
		{
			return;
		}
		AddBlast(G,Num,X,Y);
		if(IsBlocked(G,X,Y))
		{
			return;
		}
	}
}

void ExplodeBomb(Game& G,int Num,int Index)
{
	Bomb& B=G.Bombs[Num][Index];
	G.Events.push_back({EventType::BombExploded,Num,B.X,B.Y,Index,NONE});
	G.Tiles[B.X][B.Y].Blocked&=~BLOCKED_BY_BOMB;
	B.InUse=false;
	if((B.Reach!=0)&&(B.FirstPicture<PICTURE_MINE)) //Not fake, not a mine
	{
		G.Bombers[Num].BombsLeft++;
	}

	AddBlast(G,Num,B.X,B.Y);
	SendBlast(G,Num,B,-1,0);
	SendBlast(G,Num,B,1,0);
	SendBlast(G,Num,B,0,-1);
	SendBlast(G,Num,B,0,1);
	CountBombs(G);
}

static void SetOffBomb(Game& G,int Num,int Owner,int Index)
{
	const Bomb& B=G.Bombs[Owner][Index];
	G.Events.push_back({EventType::BombSetOff,Num,B.X,B.Y,Index,Owner});
	ExplodeBomb(G,Owner,Index);
}

int OldestRemoteBomb(const Game& G,int Num)
{
	int Oldest=NONE;
	uint32_t LitAt=G.Now;
	for(int b=0;b<G.NumBombs[Num];b++)
	{
		const Bomb& B=G.Bombs[Num][b];
		if(B.InUse&&(B.Picture==PICTURE_REMOTE)&&(B.LitAt<LitAt))
		{
			LitAt=B.LitAt;
			Oldest=b;
		}
	}
	return Oldest;
}

bool UseDetonator(Game& G,int Num)
{
	const int b=OldestRemoteBomb(G,Num);
	if(b==NONE)
	{
		return false;
	}
	SetOffBomb(G,Num,Num,b);
	return true;
}

int FreeDistance(const Game& G,int X1,int Y1,int X2,int Y2)
{
	if((X1!=X2)&&(Y1!=Y2))
	{
		return NO_FREE_WAY;
	}
	const int Distance=abs(X2-X1)+abs(Y2-Y1);
	const int dx=(X2>X1)-(X2<X1);
	const int dy=(Y2>Y1)-(Y2<Y1);

	//Only the cells between the two: a mine blocks its own cell
	for(int d=1;d<Distance;d++)
	{
		if(IsBlocked(G,X1+d*dx,Y1+d*dy))
		{
			return NO_FREE_WAY;
		}
	}
	return Distance;
}

void TriggerMines(Game& G,int Num)
{
	const int X=TileOf(G.Bombers[Num].X);
	const int Y=TileOf(G.Bombers[Num].Y);
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;b<G.NumBombs[p];b++)
		{
			const Bomb& B=G.Bombs[p][b];
			const bool IsReady=B.InUse&&(B.Picture==PICTURE_MINE+1);
			if(IsReady&&(FreeDistance(G,X,Y,B.X,B.Y)<=B.TriggerReach))
			{
				SetOffBomb(G,Num,p,b);
			}
		}
	}
}

//True when it explodes now
static bool BurnBomb(Bomb& B,uint32_t Now)
{
	if(B.MustExplode==2)
	{
		return true;
	}
	if(B.MustExplode==1) //Shown once more
	{
		B.MustExplode=2;
		B.Picture=PICTURE_LAST;
		return false;
	}
	if(B.FirstPicture<PICTURE_REMOTE)
	{
		B.Picture=(Now-B.LitAt)/B.PictureMs+B.FirstPicture;
		return B.Picture>PICTURE_LAST;
	}
	if((B.Picture==PICTURE_MINE)&&(Now-B.LitAt>MINE_READY_MS))
	{
		B.Picture++;
	}
	return false;
}

void BurnBombs(Game& G)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;G.Bombers[p].InGame&&(b<G.NumBombs[p]);b++)
		{
			Bomb& B=G.Bombs[p][b];
			if(!B.InUse)
			{
				continue;
			}
			if(BurnBomb(B,G.Now))
			{
				ExplodeBomb(G,p,b);
			}
		}
	}
}

static void BurnBlast(Game& G,Blast& B,uint32_t Now)
{
	if(Now-B.LitAt<FIRST_BLAST_MS)
	{
		return;
	}
	const bool IsCrate=B.Type==TILE_CRATE;
	B.Picture=(Now-FIRST_BLAST_MS-B.LitAt)/B.PictureMs;
	if(B.Picture<(IsCrate?CRATE_PICTURES:BLAST_PICTURES))
	{
		return;
	}
	B.InUse=false;
	if(IsCrate)
	{
		G.Tiles[B.X][B.Y].Blocked&=~BLOCKED_BY_BLAST;
	}
}

void BurnBlasts(Game& G)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;G.Bombers[p].InGame&&(b<G.NumBlasts[p]);b++)
		{
			Blast& B=G.Blasts[p][b];
			if(B.InUse)
			{
				BurnBlast(G,B,G.Now);
			}
		}
	}
	CountBlasts(G);
}

uint32_t BlastMs(uint8_t Type)
{
	return FIRST_BLAST_MS+BLAST_PICTURE_MS*(Type==TILE_CRATE?CRATE_PICTURES:BLAST_PICTURES);
}

//A time from another computer can be anything. What is yet to come just began
static uint32_t AgeOf(uint32_t LitAt,uint32_t Now)
{
	return std::max<int32_t>(Now-LitAt,0);
}

static uint8_t PictureOf(const Bomb& B,uint32_t Now)
{
	const uint32_t Age=AgeOf(B.LitAt,Now);
	if(B.MustExplode==2)
	{
		return PICTURE_LAST;
	}
	if(B.FirstPicture==PICTURE_MINE)
	{
		return PICTURE_MINE+(Age>MINE_READY_MS);
	}
	if(B.FirstPicture>=PICTURE_REMOTE)
	{
		return B.FirstPicture;
	}
	return std::min<uint32_t>(B.FirstPicture+Age/FUSE_PICTURE_MS,PICTURE_LAST);
}

void SetPictures(Game& G)
{
	for(auto& Bombs: G.Bombs)
	{
		for(Bomb& B: Bombs)
		{
			B.Picture=PictureOf(B,G.Now);
		}
	}
	for(auto& Blasts: G.Blasts)
	{
		for(Blast& B: Blasts)
		{
			const uint32_t Age=AgeOf(B.LitAt,G.Now);
			B.InUse=B.InUse&&(Age<BlastMs(B.Type));
			if(Age>=FIRST_BLAST_MS)
			{
				B.Picture=B.InUse?(Age-FIRST_BLAST_MS)/BLAST_PICTURE_MS:0;
			}
		}
	}
}
