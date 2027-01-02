#include "core/death.h"
#include <cmath>
#include "core/game.h"
#include "core/rules.h"

static const int HIT_PIXELS=24; //Between the middles of the player and the blast
static const int NOBODY=-1;

bool IsBurnt(const Bomber& P,int X,int Y)
{
	const double dx=lrintf(P.X)-(X*TILE_PIXELS+TILE_PIXELS/2);
	const double dy=lrintf(P.Y)-(Y*TILE_PIXELS+TILE_PIXELS/2);
	return lrint(sqrt(dx*dx+dy*dy))<HIT_PIXELS;
}

bool CanBurn(const Game& G,int Num,int Owner,const GameRules& Rules)
{
	return !Rules.IsTeamPlay||(Owner==Num)||!IsSameTeam(G.Bombers[Owner],G.Bombers[Num]);
}

static bool IsHitBy(const Game& G,int Num,int Owner,const GameRules& Rules)
{
	const Bomber& P=G.Bombers[Num];
	if(!CanBurn(G,Num,Owner,Rules))
	{
		return false;
	}
	for(int b=0;b<G.NumBlasts[Owner];b++)
	{
		const Blast& B=G.Blasts[Owner][b];
		if(B.InUse&&IsBurnt(P,B.X,B.Y))
		{
			return true;
		}
	}
	return false;
}

void KillPlayer(Game& G,int Num,const Burners& Who)
{
	Bomber& P=G.Bombers[Num];
	bool IsKilled=false;
	for(int p=0;p<G.NumPlayers;p++)
	{
		if((p!=Num)&&Who[p])
		{
			G.Bombers[p].Kills++;
			G.Events.push_back({EventType::PlayerKilled,Num,0,0,0,p});
			IsKilled=true;
		}
	}

	if(IsKilled)
	{
		G.Events.push_back({EventType::DeathHeard,Num,0,0,0,NOBODY});
	}
	else if(Who[Num])
	{
		P.Suicides++;
		G.Events.push_back({EventType::PlayerSuicide,Num,0,0,0,NOBODY});
	}
	else
	{
		return;
	}
	P.Look=LOOK_DEAD;
	P.ToldAt=G.Now;
}

void BurnPlayer(Game& G,int Num,const GameRules& Rules)
{
	Burners Who={};
	for(int p=0;p<G.NumPlayers;p++)
	{
		Who[p]=IsHitBy(G,Num,p,Rules);
	}
	KillPlayer(G,Num,Who);
}
