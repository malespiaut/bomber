#ifndef _CORE_BOARD_H_
#define _CORE_BOARD_H_
#include <cstdint>

const int BOARD_WIDTH=20;
const int BOARD_HEIGHT=15;
const int TILE_PIXELS=32;
const int MAX_PLAYERS=4;
const int NUM_BONUS=17; //Bonuses are numbered from 1

//Tile::Type. These numbers go through the network
const uint8_t TILE_WALL=1;
const uint8_t TILE_CRATE=2;
const uint8_t TILE_FLOOR=3;

//Tile::Blocked. Nobody can enter
const uint8_t BLOCKED_BY_BOMB=1;
const uint8_t BLOCKED_BY_BLAST=2; //The crate still burns

struct Tile
{
	uint8_t Type;
	uint8_t Bonus; //On the floor or under the crate, 0 for none
	uint8_t FloorPicture; //Tells which sides are open
	uint8_t Blocked;
};

struct Game;

bool IsBlocked(const Game& G,int X,int Y); //Also true out of the board
void SetFloorPictures(Game& G); //After a change of the walls
void SetTile(Game& G,int X,int Y,uint8_t Type,uint8_t Bonus);
#endif
