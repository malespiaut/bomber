#include "net/remoteplayers.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "core/bonus.h"
#include "core/match.h"
#include "core/walk.h"

static const int MOST_PIXELS=TILE_PIXELS; //From one sample to the next: nobody jumps over a wall
static const float PIXELS_PER_MS=0.316f; //One tenth more than he walks: no two clocks are the same
static const float SPARE_PIXELS=64;
static const float MOST_SAVED=1200*PIXELS_PER_MS+SPARE_PIXELS;
static const int NOBODY=-1;

static bool IsLiving(const Bomber& P)
{
	return P.InGame&&(P.Look!=LOOK_DEAD);
}

static void Stop(Bomber& P)
{
	P.DX=P.DY=0;
}

static PixelPlace PlaceOf(const Bomber& P)
{
	return {uint16_t(lrintf(P.X)),uint16_t(lrintf(P.Y))};
}

void RemotePlayers::Enter(const Game& G,int Num)
{
	Players[Num]={PlaceOf(G.Bombers[Num]),SPARE_PIXELS,G.Now,G.Now,true,G.Now};
}

void RemotePlayers::Leave(int Num)
{
	std::copy(Players+Num+1,Players+MAX_PLAYERS,Players+Num);
}

void RemotePlayers::Put(Game& G,int Num)
{
	Player& P=Players[Num];
	P.Good=PlaceOf(G.Bombers[Num]);
	P.CheckedTo=G.Now;
	P.IsPut=true;
	Stop(G.Bombers[Num]);
}

bool RemotePlayers::MayBe(const Game& G,Player& P,PixelPlace At)
{
	P.SavedPixels=std::min(MOST_SAVED,P.SavedPixels+(G.Now-P.SavedAt)*PIXELS_PER_MS);
	P.SavedAt=G.Now;
	const int Pixels=abs(At.X-P.Good.X)+abs(At.Y-P.Good.Y);
	const int X=At.X/TILE_PIXELS,Y=At.Y/TILE_PIXELS;
	const bool IsSameCell=(X==P.Good.X/TILE_PIXELS)&&(Y==P.Good.Y/TILE_PIXELS); //A wall can fall on him
	if((Pixels>MOST_PIXELS)||(Pixels>P.SavedPixels)||(!IsSameCell&&(G.Tiles[X][Y].Type!=TILE_FLOOR)))
	{
		return false;
	}
	P.SavedPixels-=Pixels;
	P.Good=At;
	return true;
}

void RemotePlayers::Take(Game& G,Seats& S,int Num,const OwnPlace& O,uint32_t SeenAt,const FireLog& Fires,const GameRules& Rules)
{
	Player& P=Players[Num];
	Bomber& B=G.Bombers[Num];
	if(!IsLiving(B)||(O.Jump!=S.Jumps[Num]))
	{
		return;
	}
	const bool IsGood=MayBe(G,P,O.At);
	B.X=P.Good.X;
	B.Y=P.Good.Y;
	if(!IsGood)
	{
		S.Jumps[Num]++;
		Stop(B);
		return;
	}
	P.HeardAt=G.Now;
	B.Look=O.Goes.Look;
	B.DX=O.Goes.X*WALK_SPEED;
	B.DY=O.Goes.Y*WALK_SPEED;

	for(const uint32_t Least: {G.Now-LATEST_MS,P.CheckedTo})
	{
		SeenAt=int32_t(SeenAt-Least)<0?Least:SeenAt;
	}
	KillPlayer(G,Num,Fires.Touching(G,Num,P.Good,P.IsPut?SeenAt:P.CheckedTo,SeenAt,Rules));
	P.CheckedTo=SeenAt;
	P.IsPut=false;
	if(B.Look==LOOK_DEAD)
	{
		return;
	}
	DoDeed(G,Num,O.Does);
	TakeBonus(G,Num,Rules);
	TriggerMines(G,Num);
}

void RemotePlayers::StepBefore(Game& G,int Num,const FireLog& Fires,const GameRules& Rules)
{
	Player& P=Players[Num];
	if(!IsLiving(G.Bombers[Num]))
	{
		return;
	}
	if(G.Now-P.HeardAt>GUESS_MS)
	{
		Stop(G.Bombers[Num]);
	}
	const uint32_t Least=G.Now-LATEST_MS;
	if(int32_t(Least-P.CheckedTo)>0)
	{
		KillPlayer(G,Num,Fires.Touching(G,Num,P.Good,P.CheckedTo,Least,Rules));
		P.CheckedTo=Least;
		P.IsPut=false;
	}
}

void RemotePlayers::StepAfter(Game& G,int Num,const GameRules& Rules)
{
	Bomber& B=G.Bombers[Num];
	EndBonuses(B,G.Now,Rules);
	//A wall fell where he says that he is, when the host thought him elsewhere
	if(G.IsSudden&&IsLiving(B)&&(G.Tiles[TileOf(B.X)][TileOf(B.Y)].Type==TILE_WALL))
	{
		B.Suicides++;
		B.Look=LOOK_DEAD;
		G.Events.push_back({EventType::PlayerSuicide,Num,0,0,0,NOBODY});
	}
}
