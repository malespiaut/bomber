#ifndef _CORE_MATCH_H_
#define _CORE_MATCH_H_
#include "core/board.h"
#include "core/player.h"

struct Game;
struct GameRules;

//What comes from outside in each step
struct StepInput
{
	Actions Held[MAX_PLAYERS]; //Keys of each player. Not used for bots
	void (*MoveBot)(int Num); //Sets Bomber::Does
};

void StepPlayers(Game& G,const StepInput& In,const GameRules& Rules);
int CountAlive(const Game& G);
#endif
