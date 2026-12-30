#ifndef _CORE_GAME_H_
#define _CORE_GAME_H_
#include <vector>
#include "core/board.h"
#include "core/bomb.h"
#include "core/bot.h"
#include "core/event.h"
#include "core/player.h"
#include "core/random.h"
#include "core/scorefile.h"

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
	struct BotMemory Bots[MAX_PLAYERS]; //Of the players that are bots
	uint32_t BotMovedAt; //When one of them last walked
	std::vector<SavedScore> Scores; //Of this session, also of players who left

	uint32_t Round; //The first is 1
	uint32_t StartedAt; //The round
	uint32_t WonAt; //0 while it goes on
	bool IsSudden; //Sudden death
	uint32_t WallsAt; //When the last ones fell
	int WallColumn; //The next one, from the left
	int SecondsLeft; //Of the countdown

	uint32_t Now; //In milliseconds. The caller sets it before each rule that needs it
	float StepSeconds; //Since the last step

	struct Random Dice;
	std::vector<Event> Events; //The caller empties it
};
#endif
