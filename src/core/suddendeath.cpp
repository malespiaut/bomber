#include "core/suddendeath.h"
#include "core/game.h"
#include "core/rules.h"

static const uint32_t COUNTDOWN_MS=5000;
static const uint32_t WALL_MS=25; //From one column to the next
static const int NOBODY=-1;

void StartSuddenDeath(Game& G)
{
	G.IsSudden=true;
	G.WallColumn=0;
	ClearBombs(G);
}

void DropWall(Game& G,int X,int Y,const GameRules& Rules)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		Bomber& P=G.Bombers[p];
		const bool IsHere=(TileOf(P.X)==X)&&(TileOf(P.Y)==Y);
		if(!P.InGame||(P.Look==LOOK_DEAD)||!IsHere)
		{
			continue;
		}
		//Every computer runs this. Only the player's own one tells the others
		if(Rules.IsRemote[p])
		{
			continue;
		}
		P.Suicides++;
		P.Look=LOOK_DEAD;
		G.Events.push_back({EventType::PlayerSuicide,p,0,0,0,NOBODY});
	}
	G.Tiles[X][Y].Type=TILE_WALL;
	G.Tiles[X][Y].Bonus=0;
	G.Events.push_back({EventType::TileChanged,NOBODY,X,Y,0,NOBODY});
}

static void CloseIn(Game& G,const GameRules& Rules)
{
	if((G.Now-G.WallsAt<WALL_MS)||(G.WallColumn>=BOARD_WIDTH/2))
	{
		return;
	}
	G.WallsAt=G.Now;
	for(int y=0;y<BOARD_HEIGHT;y++)
	{
		DropWall(G,G.WallColumn,y,Rules);
		DropWall(G,BOARD_WIDTH-1-G.WallColumn,y,Rules);
	}
	G.WallColumn++;
}

static void CountDown(Game& G,uint32_t LeftMs)
{
	const int Seconds=1+LeftMs/1000;
	if(Seconds!=G.SecondsLeft)
	{
		G.SecondsLeft=Seconds;
		G.Events.push_back({EventType::BeepHeard,NOBODY,0,0,0,NOBODY});
	}
	G.Events.push_back({EventType::CountdownSeen,NOBODY,0,0,Seconds,NOBODY});
}

void StepSuddenDeath(Game& G,const GameRules& Rules)
{
	if(Rules.SuddenDeathMs==0)
	{
		return;
	}
	if(G.IsSudden)
	{
		CloseIn(G,Rules);
		return;
	}

	const uint32_t PlayedMs=G.Now-G.StartedAt;
	if(PlayedMs>=Rules.SuddenDeathMs)
	{
		StartSuddenDeath(G);
		G.WallsAt=G.Now;
		G.Events.push_back({EventType::SuddenDeathStarted,NOBODY,0,0,0,NOBODY});
	}
	else if(Rules.SuddenDeathMs-PlayedMs<COUNTDOWN_MS)
	{
		CountDown(G,Rules.SuddenDeathMs-PlayedMs);
	}
}
