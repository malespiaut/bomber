#ifndef _CORE_GAME_H_
#define _CORE_GAME_H_
#include "core/board.h"
#include "core/random.h"

//All that the rules know and change
struct Game
{
	struct Tile Tiles[BOARD_WIDTH][BOARD_HEIGHT]; //Column, then row from the top
	struct Random Dice;
};
#endif
