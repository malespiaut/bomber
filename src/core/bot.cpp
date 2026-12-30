#include "core/bot.h"
#include <cmath>
#include <cstdlib>
#include "core/botview.h"
#include "core/game.h"
#include "core/rules.h"

static const uint32_t THINK_MS=350; //A bot that walks looks around at least that often
static const uint32_t WANDER_MS=500; //In the same direction
static const uint32_t STUCK_MS=2500; //Without a step of any bot: they wander
static const uint32_t LAZY_MS=15000; //Without a bomb: it puts one down, wherever it is
static const int NEAR_MIDDLE=4; //Pixels
static const int NEAR_EDGE=4;
static const int MOST_LOSS=4*BOMB_FEAR; //Of interest, to leave a cell

static const int NUM_LEVELS=4;
static const uint32_t LATENCY_MS[NUM_LEVELS]={300,150,50,0}; //From the thought to the key
static const int UNKNOWN_LEVEL=2;

struct Way
{
	int DX;
	int DY;
};

static bool IsWalking(const Actions& Does)
{
	return Does.Left||Does.Right||Does.Up||Does.Down;
}

static void StopWalking(Actions& Does)
{
	Does.Left=Does.Right=Does.Up=Does.Down=false;
}

static bool IsAtMiddle(float Position)
{
	const int InTile=(int)lrintf(Position)%TILE_PIXELS;
	return abs(InTile-TILE_PIXELS/2)<=NEAR_MIDDLE;
}

//It only thinks again near the middle of another cell, or after some time
static bool GoesOn(const Game& G,int Num)
{
	const Bomber& P=G.Bombers[Num];
	const BotMemory& M=G.Bots[Num];
	if(!IsWalking(P.Does)||(G.Now-M.ThoughtAt>=THINK_MS))
	{
		return false;
	}
	if(((P.Does.Left||P.Does.Right)&&!IsAtMiddle(P.X))||((P.Does.Up||P.Does.Down)&&!IsAtMiddle(P.Y)))
	{
		return true;
	}
	return (M.X==TileOf(P.X))&&(M.Y==TileOf(P.Y));
}

static void WorkAnyway(const Game& G,Bomber& P)
{
	if(G.Tiles[TileOf(P.X)][TileOf(P.Y)].Blocked!=0)
	{
		P.Does.Detonator=true;
	}
	else if(P.BombsLeft>0)
	{
		P.Does.Bomb=true;
	}
	else if(P.HasFakes)
	{
		P.Does.Fake=true;
	}
	else
	{
		P.Does.Detonator=true; //Or a mine
	}
}

static Way RandomWay(Random& Dice)
{
	const bool IsHorizontal=NextRandom(Dice)%2!=0;
	const int Step=NextRandom(Dice)%4<2?-1:1;
	return IsHorizontal?Way{Step,0}:Way{0,Step};
}

//Draws a number for each cell that is not better, even a worse one: another
//order gives another match
static bool IsBetter(Random& Dice,int Interest,int Best)
{
	return (Interest>Best)||((NextRandom(Dice)%2!=0)&&(Interest==Best));
}

//To the best safe cell of the board, in a straight line
static Way BestWay(const BotView& V,Random& Dice)
{
	int Best=V.Cells[V.X][V.Y].Interest-MOST_LOSS;
	Way W={0,0};
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			const BotCell& C=V.Cells[x][y];
			if((C.Danger==NO_DANGER)&&IsBetter(Dice,C.Interest,Best))
			{
				Best=C.Interest;
				W={x-V.X,y-V.Y};
			}
		}
	}
	if((abs(W.DX)+abs(W.DY)==1)&&AreWaysEqual(V))
	{
		return RandomWay(Dice);
	}
	return W;
}

//To the best of the cells around it
static Way WayOut(const BotView& V,Random& Dice)
{
	if(AreWaysEqual(V))
	{
		return RandomWay(Dice);
	}
	const Way WAYS[]={{1,0},{0,-1},{-1,0},{0,1}};
	int Best=V.Cells[V.X][V.Y].Interest-MOST_LOSS;
	Way Out={0,0};
	for(const Way& W: WAYS)
	{
		const int X=V.X+W.DX;
		const int Y=V.Y+W.DY;
		if((X<0)||(Y<0)||(X>=BOARD_WIDTH)||(Y>=BOARD_HEIGHT))
		{
			continue;
		}
		if(IsBetter(Dice,V.Cells[X][Y].Interest,Best)&&CanEnter(V,W.DX,W.DY))
		{
			Best=V.Cells[X][Y].Interest;
			Out=W;
		}
	}
	return Out;
}

static int Sign(int Value)
{
	return (Value>0)-(Value<0);
}

//A bomb on one of two ways: forget that way. InTile: from the left or top edge
static bool IsBombBeside(const BotView& V,float InTile,int Along,int DX,int DY)
{
	const bool IsNear=Along>0?InTile<NEAR_EDGE:InTile>-NEAR_EDGE;
	return IsNear&&V.Cells[V.X+DX][V.Y+DY].HasBomb;
}

static void PressArrows(Game& G,const BotView& V,Way W)
{
	Bomber& P=G.Bombers[V.Num];
	const bool IsInside=(V.X>0)&&(V.X<BOARD_WIDTH-1)&&(V.Y>0)&&(V.Y<BOARD_HEIGHT-1);
	W={Sign(W.DX),Sign(W.DY)};
	if(IsInside&&(W.DX!=0)&&(W.DY!=0)&&IsBombBeside(V,P.X-V.X*TILE_PIXELS,W.DX,0,W.DY))
	{
		W.DY=0;
	}
	if(IsInside&&(W.DX!=0)&&(W.DY!=0)&&IsBombBeside(V,P.Y-V.Y*TILE_PIXELS,W.DY,W.DX,0))
	{
		W.DX=0;
	}

	const bool IsFreeX=(W.DX!=0)&&CanEnter(V,W.DX,0);
	const bool IsFreeY=(W.DY!=0)&&CanEnter(V,0,W.DY);
	const bool IsHorizontal=NextRandom(G.Dice)%2!=0; //Drawn even without a choice
	if(IsFreeX&&(IsHorizontal||!IsFreeY))
	{
		P.Does.Left=W.DX<0;
		P.Does.Right=W.DX>0;
	}
	else if(IsFreeY)
	{
		P.Does.Up=W.DY<0;
		P.Does.Down=W.DY>0;
	}
}

static void Wander(Game& G,const BotView& V)
{
	BotMemory& M=G.Bots[V.Num];
	Way W={M.WanderDX,M.WanderDY};
	if(!M.IsWandering||((W.DX==0)&&(W.DY==0))||(G.Now-M.WanderedAt>WANDER_MS))
	{
		M.WanderedAt=G.Now;
		W.DX=NextRandom(G.Dice)%3-1;
		W.DY=NextRandom(G.Dice)%3-1;
	}

	//Back from the edges
	if((V.X==0)||(V.X==BOARD_WIDTH-1))
	{
		W.DX=V.X==0?abs(W.DX):-abs(W.DX);
	}
	if((V.Y==0)||(V.Y==BOARD_HEIGHT-1))
	{
		W.DY=V.Y==0?abs(W.DY):-abs(W.DY);
	}

	if((W.DX!=0)&&!CanEnter(V,W.DX,0))
	{
		W.DX=0;
	}
	if((W.DY!=0)&&!CanEnter(V,0,W.DY))
	{
		W.DY=0;
	}
	M.WanderDX=W.DX;
	M.WanderDY=W.DY;
	M.IsWandering=true;
	PressArrows(G,V,W);
}

static bool HasCrates(const Game& G)
{
	for(const auto& Column: G.Tiles)
	{
		for(const Tile& T: Column)
		{
			if(T.Type==TILE_CRATE)
			{
				return true;
			}
		}
	}
	return false;
}

static bool HasNothingToDo(const Game& G,const BotView& V)
{
	return IsBlocked(G,V.X,V.Y)||!HasCrates(G)||(G.Now-G.BotMovedAt>STUCK_MS);
}

static bool HasSameKeys(const Actions& A,const Actions& B)
{
	return (A.Left==B.Left)&&(A.Right==B.Right)&&(A.Up==B.Up)&&(A.Down==B.Down)
		&&(A.Bomb==B.Bomb)&&(A.Detonator==B.Detonator);
}

//Weak bots need time to press other keys. They press none in between
static void Hesitate(Game& G,int Num,const GameRules& Rules)
{
	const int Level=Rules.BotLevel<NUM_LEVELS?Rules.BotLevel:UNKNOWN_LEVEL;
	const int LatencyMs=LATENCY_MS[Level];
	BotMemory& M=G.Bots[Num];
	Actions& Does=G.Bombers[Num].Does;
	if(LatencyMs==0)
	{
		return;
	}
	if(HasSameKeys(Does,M.Pressed))
	{
		M.PressAt=0;
		return;
	}

	if(M.PressAt==0)
	{
		const double Drawn=NextRandom(G.Dice)%LatencyMs;
		M.PressAt=G.Now+LatencyMs+(int)lrint(Drawn*Drawn/LatencyMs);
		Does={};
	}
	else if(G.Now<M.PressAt)
	{
		Does={};
	}
	else
	{
		M.Pressed=Does;
		M.PressAt=0;
	}
}

static void Think(Game& G,int Num,const GameRules& Rules)
{
	BotMemory& M=G.Bots[Num];
	Actions& Does=G.Bombers[Num].Does;
	BotView V=LookAround(G,Num,Rules);
	M.ThoughtAt=G.Now;
	M.X=V.X;
	M.Y=V.Y;
	StopWalking(Does);

	const int Remote=OldestRemoteBomb(G,Num);
	if((Remote>=0)&&IsBlastUseful(V,Remote))
	{
		Does.Detonator=true;
		ImagineBlast(V,Num,Remote);
	}

	PressArrows(G,V,BestWay(V,G.Dice)); //Its draws count, even when it must flee
	if(V.Cells[V.X][V.Y].Danger!=NO_DANGER)
	{
		StopWalking(Does);
		PressArrows(G,V,WayOut(V,G.Dice));
	}

	if(IsWalking(Does))
	{
		M.IsWandering=false;
	}
	else if(!Does.Detonator)
	{
		if(HasNothingToDo(G,V))
		{
			Wander(G,V);
		}
		else
		{
			M.IsWandering=false;
		}
	}
	if(IsWalking(Does))
	{
		G.BotMovedAt=G.Now;
	}

	const int DX=Does.Right-Does.Left;
	const int DY=Does.Down-Does.Up;
	Does.Bomb=IsBombUseful(V,DX,DY);
	Hesitate(G,Num,Rules);
}

void MoveBot(Game& G,int Num,const GameRules& Rules)
{
	Bomber& P=G.Bombers[Num];
	BotMemory& M=G.Bots[Num];
	if(P.Does.Bomb||P.Does.Detonator)
	{
		M.WorkedAt=G.Now;
	}
	if(P.Does.Detonator)
	{
		M.ThoughtAt-=THINK_MS; //The board is another one now
	}
	P.Does.Bomb=P.Does.Detonator=P.Does.Fake=false;

	if(GoesOn(G,Num))
	{
		return;
	}
	if((M.WorkedAt!=0)&&(G.Now-M.WorkedAt>LAZY_MS))
	{
		WorkAnyway(G,P);
		return;
	}
	Think(G,Num,Rules);
}
