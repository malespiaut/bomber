#ifndef _CORE_GAME_H_
#define _CORE_GAME_H_
#include <vector>
#include "core/board.h"
#include "core/bomb.h"
#include "core/event.h"
#include "core/player.h"
#include "core/random.h"

//All that the rules know and change
struct Game
{
	struct Tile Tiles[BOARD_WIDTH][BOARD_HEIGHT]; //Column, then row from the top

	//Of each player. The ones in use are before Num
	struct Bomb Bombs[MAX_PLAYERS][MAX_BOMBS];
	int NumBombs[MAX_PLAYERS];
	struct Blast Blasts[MAX_PLAYERS][MAX_BLASTS];
	int NumBlasts[MAX_PLAYERS];

	struct Bomber Bombers[MAX_PLAYERS];
	int NumPlayers;

	struct Random Dice;
	std::vector<Event> Events; //The caller empties it
};
#endif
