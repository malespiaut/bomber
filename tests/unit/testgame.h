//A small match for the tests of the rules
#ifndef _TESTGAME_H_
#define _TESTGAME_H_
#include "core/game.h"
#include "check.h"

static struct Game G;

//Four players in the corners of a floor without walls. They have one bomb
static void Setup(void)
{
	const int COLUMNS[]={0,19,19,0};
	const int ROWS[]={0,14,0,14};
	G={};
	for(auto& Column: G.Tiles)
		for(struct Tile& T: Column)
			T.Type=TILE_FLOOR;
	G.NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		struct Bomber& P=G.Bombers[p];
		P.InGame=true;
		P.Look=LOOK_RIGHT;
		P.X=COLUMNS[p]*32+16;
		P.Y=ROWS[p]*32+16;
		P.MaxBombs=P.BombsLeft=1;
		P.Reach=2;
		P.FuseType=BOMB_NORMAL;
		P.Steering=1;
	}
}

static void MoveTo(int Num,int X,int Y)
{
	G.Bombers[Num].X=X*32+16;
	G.Bombers[Num].Y=Y*32+16;
}

static int CountEvents(EventType Type)
{
	int Nb=0;
	for(const struct Event& E: G.Events)
		Nb+=E.Type==Type;
	return Nb;
}
#endif
