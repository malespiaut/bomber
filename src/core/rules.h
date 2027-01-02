#ifndef _CORE_RULES_H_
#define _CORE_RULES_H_
#include "core/board.h"

//What the players chose for this match. The rules never change it
struct GameRules
{
	uint8_t Starts[2*MAX_PLAYERS]; //Column and row of each player
	uint8_t StartBombs;
	uint8_t StartReach;
	uint8_t StartMines;

	int MostBombs; //That bonuses can give. The same for mines
	bool NuclearTakesRemote; //From all players
	bool NuclearRemovesRemote; //From the floor
	bool NormalFuseEndsReversed;
	uint32_t ReversedMs;
	uint32_t FuseMs; //Of a long or short fuse
	uint32_t SuddenDeathMs; //After the start of the round, 0 for never
	bool IsTeamPlay;
	uint32_t KillPoints;
	uint32_t SuicidePoints; //That it costs
	uint32_t BotLevel; //0 to 3, the best
	bool EndsRounds; //False when another computer decides that
	bool IsRemote[MAX_PLAYERS]; //Another computer moves this player
	bool DecidesForAll; //This computer also kills and teleports the players that another one moves
	uint32_t TellMs; //How often the other computers hear of a player
};
#endif
