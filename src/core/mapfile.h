#ifndef _CORE_MAPFILE_H_
#define _CORE_MAPFILE_H_
#include <string>
#include "core/board.h"

const size_t MAX_MAP_BYTES=64*1024; //Of a file: there is room for comments

struct MapPlan
{
	bool IsWall[BOARD_WIDTH][BOARD_HEIGHT];
	uint8_t Starts[2*MAX_PLAYERS]; //Column and row of each player
};

MapPlan DefaultMap(void);

//Text of a map: 15 lines of 20 characters, see README.md. False if it is too
//short or not a text: Plan is then the default map
bool ReadMap(const std::string& Text,MapPlan& Plan);

void LayMap(Game& G,const MapPlan& Plan); //Replaces the whole board
#endif
