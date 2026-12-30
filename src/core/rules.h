#ifndef _CORE_RULES_H_
#define _CORE_RULES_H_
#include "core/board.h"

//What the players chose for this match. The rules never change it
struct GameRules
{
	int MostBombs; //That bonuses can give. The same for mines
	bool NuclearTakesRemote; //From all players
	bool NuclearRemovesRemote; //From the floor
	bool NormalFuseEndsReversed;
	uint32_t ReversedMs;
	uint32_t FuseMs; //Of a long or short fuse
	bool IsTeamPlay;
	bool IsRemote[MAX_PLAYERS]; //Another computer moves this player
	uint32_t TellMs; //How often the other computers hear of a player
};
#endif
