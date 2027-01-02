#include "core/match.h"
#include <algorithm>
#include <cstring>
#include "core/bonus.h"
#include "core/death.h"
#include "core/game.h"
#include "core/keys.h"
#include "core/rules.h"
#include "core/suddendeath.h"
#include "core/text.h"
#include "core/walk.h"

static const int NOBODY=-1;
static const float LONGEST_STEP=0.1f; //In seconds
static const float SHORTEST_STEP=0.0001f;
static const uint32_t WON_MS=3000; //From the end of a round to the next one

void StartPlayer(Game& G,int Num,const GameRules& Rules)
{
	Bomber& P=G.Bombers[Num];
	MoveToTile(P,Rules.Starts[2*Num],Rules.Starts[2*Num+1]);
	P.Look=LOOK_RIGHT;
	P.Sprite=0;
	P.PictureAt=G.Now;
	P.Does={};
	G.Bots[Num]={};
	P.ToldAt=G.Now;
	P.ToldDX=0;
	P.ToldDY=0;

	P.MaxBombs=P.BombsLeft=Rules.StartBombs;
	P.Reach=Rules.StartReach;
	P.MinesLeft=Rules.StartMines;
	P.FuseType=BOMB_NORMAL;
	P.Steering=1;
	P.HasRemote=0;
	P.HasFakes=0;
	P.Rounds++;
}

void AddPlayer(Game& G,int Num,const char* Name,const GameRules& Rules)
{
	StartPlayer(G,Num,Rules);
	Bomber& P=G.Bombers[Num];
	CopyText(P.Name,sizeof(P.Name),Name);
	P.Color=Num;
	P.Keys=Num;
	P.LastAxis=Axis::None;
	P.StartTime=0;
	P.Kills=0;
	P.Suicides=0;
	P.Rounds=0;
}

//What he leaves on the board must not block a cell until the next round
static void FreeCells(Game& G,int Num)
{
	for(const Bomb& B: G.Bombs[Num])
	{
		if(B.InUse)
		{
			G.Tiles[B.X][B.Y].Blocked&=~BLOCKED_BY_BOMB;
		}
	}
	for(const Blast& B: G.Blasts[Num])
	{
		if(B.InUse&&(B.Type==TILE_CRATE))
		{
			G.Tiles[B.X][B.Y].Blocked&=~BLOCKED_BY_BLAST;
		}
	}
}

//Those after him move down by one, and the last place is empty
template<class T> static void TakeOut(T (&All)[MAX_PLAYERS],int Num)
{
	const int LAST=MAX_PLAYERS-1;
	memmove(&All[Num],&All[Num+1],(LAST-Num)*sizeof(T));
	memset(&All[LAST],0,sizeof(T));
}

void RemovePlayer(Game& G,int Num)
{
	FreeCells(G,Num);
	TakeOut(G.Bombs,Num);
	TakeOut(G.NumBombs,Num);
	TakeOut(G.Blasts,Num);
	TakeOut(G.NumBlasts,Num);
	TakeOut(G.Bombers,Num);
	TakeOut(G.Bots,Num);
	G.NumPlayers--;
	for(int p=Num;p<G.NumPlayers;p++)
	{
		G.Bombers[p].Color=p;
	}
}

void StartMatch(Game& G)
{
	G.Round=0;
	G.BotMovedAt=0;
	for(Bomber& P: G.Bombers)
	{
		P.Rounds=0;
	}
}

void StartRound(Game& G,const GameRules& Rules)
{
	ClearBombs(G);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		StartPlayer(G,p,Rules);
	}
	G.IsSudden=false;
	G.SecondsLeft=0;
	G.StartedAt=G.Now;
	G.WonAt=0;
	G.Round++;
}

Deed ChooseDeed(const Game& G,int Num)
{
	const Bomber& P=G.Bombers[Num];
	if(P.Does.Bomb)
	{
		return Deed::Bomb;
	}
	if(P.Does.Detonator)
	{
		return OldestRemoteBomb(G,Num)>=0?Deed::Detonator:P.MinesLeft>0?Deed::Mine:Deed::None;
	}
	return P.Does.Fake&&P.HasFakes?Deed::FakeBomb:Deed::None;
}

void DoDeed(Game& G,int Num,Deed D)
{
	const Bomber& P=G.Bombers[Num];
	switch(D)
	{
	case Deed::None: break;
	case Deed::Bomb: PlaceBomb(G,Num,P.HasRemote?BOMB_REMOTE:P.FuseType); break;
	case Deed::Detonator: UseDetonator(G,Num); break;
	case Deed::Mine:
		if(P.MinesLeft>0)
		{
			PlaceBomb(G,Num,BOMB_MINE);
		}
		break;
	case Deed::FakeBomb:
		if(P.HasFakes)
		{
			PlaceBomb(G,Num,BOMB_FAKE);
		}
		break;
	}
}

//From time to time, so that the network can follow
static void TellPosition(Game& G,int Num,int DX,int DY,const GameRules& Rules)
{
	Bomber& P=G.Bombers[Num];
	if(G.Now-P.ToldAt>=Rules.TellMs)
	{
		P.ToldAt=G.Now;
		G.Events.push_back({EventType::PlayerMoved,Num,DX,DY,0,NOBODY});
	}
}

static void StepPlayer(Game& G,int Num,const StepInput& In,const GameRules& Rules)
{
	Bomber& P=G.Bombers[Num];
	if(P.Look!=LOOK_DEAD)
	{
		BurnPlayer(G,Num,Rules);
	}
	if(P.Look==LOOK_DEAD)
	{
		TellPosition(G,Num,0,0,Rules);
		return;
	}

	if(P.Keys<FIRST_BOT_KEYS)
	{
		ReadKeys(P,In.Held[Num],G.Now);
	}
	else
	{
		MoveBot(G,Num,Rules);
	}
	EndBonuses(P,G.Now,Rules);
	DoDeed(G,Num,ChooseDeed(G,Num));

	const struct Speed Way=SpeedOf(P);
	WalkPlayer(G,Num,Way.X,Way.Y,Rules);
	if((Way.X!=P.ToldDX)||(Way.Y!=P.ToldDY))
	{
		P.ToldAt-=Rules.TellMs; //Now
	}
	P.ToldDX=Way.X;
	P.ToldDY=Way.Y;

	TriggerMines(G,Num);
	TellPosition(G,Num,Way.X,Way.Y,Rules);
}

static void StepPlayers(Game& G,const StepInput& In,const GameRules& Rules)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(Rules.IsRemote[p])
		{
			GuessWalk(G,p);
		}
		else if(G.Bombers[p].InGame)
		{
			StepPlayer(G,p,In,Rules);
		}
	}
}

static bool IsAlive(const Bomber& P)
{
	return P.InGame&&(P.Look!=LOOK_DEAD);
}

int CountSides(const Game& G,Among Who)
{
	bool HasTeam[NUM_TEAMS+1]={};
	int Nb=0;
	for(int p=0;p<G.NumPlayers;p++)
	{
		const Bomber& P=G.Bombers[p];
		if(!P.InGame||((Who==Among::Living)&&!IsAlive(P)))
		{
			continue;
		}
		if((P.Team==VOID_TEAM)||!HasTeam[P.Team])
		{
			Nb++;
		}
		HasTeam[P.Team]=true;
	}
	return Nb;
}

static bool IsWon(const Game& G,const GameRules& Rules)
{
	const int NumAlive=std::count_if(G.Bombers,G.Bombers+G.NumPlayers,IsAlive);
	if(G.NumPlayers==1)
	{
		return !Rules.IsTeamPlay&&(NumAlive==0);
	}
	if(G.NumPlayers==0)
	{
		return false;
	}
	return (NumAlive<=1)||(Rules.IsTeamPlay&&(CountSides(G,Among::Living)<=1));
}

static void EndRound(Game& G,const GameRules& Rules)
{
	if(!Rules.EndsRounds||!IsWon(G,Rules))
	{
		return;
	}
	if(G.WonAt==0)
	{
		G.WonAt=G.Now;
		return;
	}
	if(G.Now-G.WonAt>=WON_MS)
	{
		G.WonAt=0;
		G.Events.push_back({EventType::RoundOver,NOBODY,0,0,0,NOBODY});
	}
}

float LimitStep(float Seconds)
{
	return std::clamp(Seconds,SHORTEST_STEP,LONGEST_STEP);
}

void StepMatch(Game& G,const StepInput& In,const GameRules& Rules)
{
	StepSuddenDeath(G,Rules);
	BurnBlasts(G);
	BurnBombs(G);
	StepPlayers(G,In,Rules);
	EndRound(G,Rules);
}
