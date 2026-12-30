#include "core/botview.h"
#include <algorithm>
#include <cstdlib>
#include "core/bonus.h"
#include "core/death.h"
#include "core/game.h"
#include "core/rules.h"

static const int CRATE_INTEREST=9; //For each crate that a bomb hits from there
static const int ENEMY_INTEREST=15;
static const int BLAST_INTEREST=-32000;
static const int BOMB_INTEREST=-32*BOMB_FEAR;
static const int BLOW_UP_ALL_INTEREST=-10000; //Bots never take it

//At the number of the bonus
static const int BONUS_INTEREST[NUM_BONUS+1]={0,0,0,30,30,45,10,15,25,20,45,30,30,0,25,0,35};

static bool IsOnBoard(int X,int Y)
{
	return (X>=0)&&(Y>=0)&&(X<BOARD_WIDTH)&&(Y<BOARD_HEIGHT);
}

static bool IsMate(const BotView& V,int Num)
{
	return V.Rules.IsTeamPlay&&(Num!=V.Num)&&IsSameTeam(V.G.Bombers[V.Num],V.G.Bombers[Num]);
}

//The cells in line from which a bomb of the bot hits X, Y. First: 0 with X, Y itself
static void AddTarget(BotView& V,int X,int Y,int DX,int DY,int First,int Interest)
{
	for(int d=First;d<=V.G.Bombers[V.Num].Reach;d++)
	{
		if(IsBlocked(V.G,X+d*DX,Y+d*DY))
		{
			return;
		}
		BotCell& C=V.Cells[X+d*DX][Y+d*DY];
		C.Interest+=Interest;
		C.HasTarget=true;
	}
}

static void SeeEnemies(BotView& V)
{
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		const Bomber& P=V.G.Bombers[p];
		if((p==V.Num)||!P.InGame||(P.Look==LOOK_DEAD)||IsMate(V,p))
		{
			continue;
		}
		const int X=TileOf(P.X);
		const int Y=TileOf(P.Y);
		AddTarget(V,X,Y,1,0,0,ENEMY_INTEREST);
		AddTarget(V,X,Y,-1,0,1,ENEMY_INTEREST);
		AddTarget(V,X,Y,0,1,0,ENEMY_INTEREST);
		AddTarget(V,X,Y,0,-1,1,ENEMY_INTEREST);
	}
}

static void SeeTile(BotView& V,int X,int Y)
{
	const Tile& T=V.G.Tiles[X][Y];
	BotCell& C=V.Cells[X][Y];
	C.IsBlocked=IsBlocked(V.G,X,Y);
	if(T.Type==TILE_CRATE)
	{
		C.HasTarget=true;
		AddTarget(V,X,Y,1,0,1,CRATE_INTEREST);
		AddTarget(V,X,Y,-1,0,1,CRATE_INTEREST);
		AddTarget(V,X,Y,0,1,1,CRATE_INTEREST);
		AddTarget(V,X,Y,0,-1,1,CRATE_INTEREST);
	}
	else if(T.Type==TILE_FLOOR)
	{
		C.Interest+=BONUS_INTEREST[T.Bonus];
		if(T.Bonus==BONUS_BLOW_UP_ALL)
		{
			C.Interest+=BLOW_UP_ALL_INTEREST;
			C.IsBlocked=true;
		}
	}
}

static void MarkBombs(BotView& V)
{
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		for(int b=0;b<V.G.NumBombs[p];b++)
		{
			const Bomb& B=V.G.Bombs[p][b];
			if(B.InUse)
			{
				V.Cells[B.X][B.Y].HasBomb=true;
			}
		}
	}
}

static int BombDanger(const BotView& V,int Owner,const Bomb& B)
{
	if(IsMate(V,Owner))
	{
		return BURNS_LATE;
	}
	if(B.MustExplode!=0)
	{
		return BURNS_NOW;
	}
	if(B.Picture<PICTURE_REMOTE)
	{
		return PICTURE_REMOTE-B.Picture;
	}
	if(V.G.Bombers[Owner].Look==LOOK_DEAD)
	{
		return BURNS_LATE;
	}
	return Owner!=V.Num?BURNS_SOON:BURNS_SOON+1;
}

static void FearBomb(BotView& V,int Owner,int Index,bool IsAllAtRisk);

//A bomb in the reach of another one burns at least as soon
static void FearNextBomb(BotView& V,int X,int Y,int Danger,bool IsAllAtRisk)
{
	BotCell& C=V.Cells[X][Y];
	if(!C.HasBomb||((C.BombDanger!=NO_DANGER)&&(C.BombDanger<=Danger)))
	{
		return;
	}
	C.BombDanger=Danger;
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		const int b=FindBomb(V.G,p,X,Y);
		if(b>=0)
		{
			FearBomb(V,p,b,IsAllAtRisk);
			return;
		}
	}
}

static void FearWay(BotView& V,const Bomb& B,int DX,int DY,int Danger,bool IsAllAtRisk)
{
	for(int d=1;d<=B.Reach;d++)
	{
		const int X=B.X+d*DX;
		const int Y=B.Y+d*DY;
		if(!IsOnBoard(X,Y))
		{
			return;
		}
		FearNextBomb(V,X,Y,Danger,IsAllAtRisk);
		if(IsBlocked(V.G,X,Y))
		{
			return;
		}
		BotCell& C=V.Cells[X][Y];
		C.Interest+=BOMB_INTEREST+d*BOMB_FEAR;
		C.Danger=C.Danger!=NO_DANGER?std::min(C.Danger,Danger):Danger;
	}
}

//IsAllAtRisk: somebody can blow up all bombs at any time
static void FearBomb(BotView& V,int Owner,int Index,bool IsAllAtRisk)
{
	const Bomb& B=V.G.Bombs[Owner][Index];
	if((V.X==B.X)&&(V.Y==B.Y))
	{
		const int WAYS[][2]={{-1,0},{1,0},{0,-1},{0,1}};
		for(const auto& [DX,DY]: WAYS)
		{
			if(IsOnBoard(B.X+DX,B.Y+DY)&&IsDeadEnd(V,B.X,B.Y,DX,DY,B.Reach))
			{
				V.Cells[B.X+DX][B.Y+DY].Danger=BURNS_NOW;
			}
		}
	}

	BotCell& C=V.Cells[B.X][B.Y];
	int Danger=BombDanger(V,Owner,B);
	if(C.BombDanger!=NO_DANGER)
	{
		Danger=std::min(Danger,C.BombDanger);
	}
	if(IsAllAtRisk)
	{
		Danger=BURNS_SOON;
	}
	C.BombDanger=Danger;
	C.Danger=Danger;
	C.Interest+=BOMB_INTEREST;

	//Each way sees the dangers that the one before it found
	FearWay(V,B,1,0,Danger,IsAllAtRisk);
	FearWay(V,B,-1,0,Danger,IsAllAtRisk);
	FearWay(V,B,0,1,Danger,IsAllAtRisk);
	FearWay(V,B,0,-1,Danger,IsAllAtRisk);
}

static bool HasBlowUpAll(const Game& G)
{
	for(const auto& Column: G.Tiles)
	{
		for(const Tile& T: Column)
		{
			if((T.Type==TILE_FLOOR)&&(T.Bonus==BONUS_BLOW_UP_ALL))
			{
				return true;
			}
		}
	}
	return false;
}

static void SeeBombs(BotView& V)
{
	const bool IsAllAtRisk=HasBlowUpAll(V.G);
	MarkBombs(V);
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		for(int b=0;b<V.G.NumBombs[p];b++)
		{
			if(V.G.Bombs[p][b].InUse)
			{
				FearBomb(V,p,b,IsAllAtRisk);
			}
		}
	}
}

static void SeeBlasts(BotView& V)
{
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		for(int b=0;!IsMate(V,p)&&(b<V.G.NumBlasts[p]);b++)
		{
			const Blast& B=V.G.Blasts[p][b];
			if(B.InUse)
			{
				V.Cells[B.X][B.Y].Interest=BLAST_INTEREST;
				V.Cells[B.X][B.Y].Danger=BURNS_NOW;
			}
		}
	}
}

BotView LookAround(const Game& G,int Num,const GameRules& Rules)
{
	BotView V={G,Rules,Num,TileOf(G.Bombers[Num].X),TileOf(G.Bombers[Num].Y),{}};
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			V.Cells[x][y].Interest=-abs(x-V.X)-abs(y-V.Y); //The nearest is the best
		}
	}
	SeeEnemies(V);
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			SeeTile(V,x,y);
		}
	}
	SeeBombs(V);
	SeeBlasts(V);
	return V;
}

static void HitCell(BotView& V,int X,int Y,int Owner)
{
	BotCell& C=V.Cells[X][Y];
	C.Interest=BLAST_INTEREST;
	C.Danger=BURNS_NOW;
	C.IsHit=true;
	C.HitBy=Owner;
}

static void HitFrom(BotView& V,int Owner,const Bomb& B);

static bool HitBombs(BotView& V,int X,int Y)
{
	bool IsHit=false;
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		for(int b=0;b<V.G.NumBombs[p];b++)
		{
			const Bomb& B=V.G.Bombs[p][b];
			if(B.InUse&&(B.X==X)&&(B.Y==Y))
			{
				HitFrom(V,p,B);
				IsHit=true;
			}
		}
	}
	return IsHit;
}

static void HitWay(BotView& V,int Owner,const Bomb& B,int DX,int DY)
{
	for(int d=1;d<=B.Reach;d++)
	{
		const int X=B.X+d*DX;
		const int Y=B.Y+d*DY;
		if(!IsOnBoard(X,Y)||(V.Cells[X][Y].HasBomb&&HitBombs(V,X,Y)))
		{
			return;
		}
		HitCell(V,X,Y,Owner);
		if(IsBlocked(V.G,X,Y))
		{
			return;
		}
	}
}

//Takes the mark of the bomb away, so that no bomb explodes twice
static void HitFrom(BotView& V,int Owner,const Bomb& B)
{
	HitCell(V,B.X,B.Y,Owner);
	V.Cells[B.X][B.Y].HasBomb=false;
	HitWay(V,Owner,B,-1,0);
	HitWay(V,Owner,B,1,0);
	HitWay(V,Owner,B,0,-1);
	HitWay(V,Owner,B,0,1);
}

void ImagineBlast(BotView& V,int Owner,int Index)
{
	HitFrom(V,Owner,V.G.Bombs[Owner][Index]);
	MarkBombs(V);
}

bool IsBlastUseful(const BotView& V,int Index)
{
	BotView After=V;
	ImagineBlast(After,V.Num,Index);

	//The points of each hit cell. An enemy who loses is as good as a kill
	int Points=0;
	bool IsSuicide=false;
	for(int p=0;p<V.G.NumPlayers;p++)
	{
		const Bomber& P=V.G.Bombers[p];
		if((P.Look==LOOK_DEAD)||!P.InGame)
		{
			continue;
		}
		for(int x=0;x<BOARD_WIDTH;x++)
		{
			for(int y=0;y<BOARD_HEIGHT;y++)
			{
				const BotCell& C=After.Cells[x][y];
				if(!C.IsHit||!IsBurnt(P,x,y))
				{
					continue;
				}
				if(V.Rules.IsTeamPlay&&(p!=C.HitBy)&&IsSameTeam(P,V.G.Bombers[C.HitBy]))
				{
					continue;
				}
				const int Won=p==C.HitBy?-(int)V.Rules.SuicidePoints:(int)V.Rules.KillPoints;
				Points+=C.HitBy==V.Num?Won:-Won;
				IsSuicide=IsSuicide||((p==V.Num)&&(C.HitBy==V.Num));
			}
		}
	}
	return (Points>0)||((Points==0)&&!IsSuicide);
}

bool CanEnter(const BotView& V,int DX,int DY)
{
	const int X=V.X+DX;
	const int Y=V.Y+DY;
	const BotCell& C=V.Cells[X][Y];
	if((V.G.Tiles[X][Y].Bonus==BONUS_BLOW_UP_ALL)||C.IsBlocked||C.HasBomb)
	{
		return false;
	}
	const int Here=V.Cells[V.X][V.Y].Danger;
	if(Here==NO_DANGER)
	{
		return (C.Danger==NO_DANGER)||(C.Danger>BURNS_SOON+1);
	}
	return (C.Danger==NO_DANGER)||(C.Danger>=Here)||(C.Danger>BURNS_SOON);
}

static bool IsFree(const BotView& V,int X,int Y)
{
	return IsOnBoard(X,Y)&&!V.Cells[X][Y].HasBomb&&!V.Cells[X][Y].IsBlocked&&(V.G.Tiles[X][Y].Type==TILE_FLOOR);
}

//    s s      A shelter is beside the way, or on it after the last cell
//  B . . s    that burns. Here those of a bomb with a reach of 2
//    s s
bool IsDeadEnd(const BotView& V,int X,int Y,int DX,int DY,int Reach)
{
	if(Reach==0)
	{
		return false;
	}
	for(int d=1;d<=Reach;d++)
	{
		const int WayX=X+d*DX;
		const int WayY=Y+d*DY;
		if(!IsFree(V,WayX,WayY))
		{
			return true;
		}
		if(IsFree(V,WayX+DY,WayY+DX)||IsFree(V,WayX-DY,WayY-DX))
		{
			return false;
		}
	}
	return !IsFree(V,X+(Reach+1)*DX,Y+(Reach+1)*DY);
}

bool IsBombUseful(const BotView& V,int DX,int DY)
{
	const Bomber& P=V.G.Bombers[V.Num];
	if(!V.Cells[V.X][V.Y].HasTarget||(P.BombsLeft==0))
	{
		return false;
	}
	if((DX!=0)||(DY!=0))
	{
		return !IsDeadEnd(V,V.X,V.Y,DX,DY,P.Reach);
	}
	return !IsDeadEnd(V,V.X,V.Y,-1,0,P.Reach)||!IsDeadEnd(V,V.X,V.Y,1,0,P.Reach)
		||!IsDeadEnd(V,V.X,V.Y,0,-1,P.Reach)||!IsDeadEnd(V,V.X,V.Y,0,1,P.Reach);
}

bool AreWaysEqual(const BotView& V)
{
	const int X=V.X;
	const int Y=V.Y;
	if((X==0)||(X==BOARD_WIDTH-1)||(Y==0)||(Y==BOARD_HEIGHT-1))
	{
		return false;
	}
	const BotCell* const WAYS[]={&V.Cells[X-1][Y],&V.Cells[X+1][Y],&V.Cells[X][Y-1],&V.Cells[X][Y+1]};
	for(const BotCell* C: WAYS)
	{
		if((C->Danger!=NO_DANGER)||(C->Interest!=WAYS[0]->Interest))
		{
			return false;
		}
	}
	return true;
}
