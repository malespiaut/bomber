#ifndef _CORE_BOMB_H_
#define _CORE_BOMB_H_
#include <cstdint>

const int MAX_BOMBS=96; //Of one player at once
const int MAX_BLASTS=256;
const uint8_t MAX_REACH=20; //The whole board
const int NO_FREE_WAY=10000;

//What a player can put down
const uint8_t BOMB_NORMAL=1;
const uint8_t BOMB_LONG=2;
const uint8_t BOMB_SHORT=4;
const uint8_t BOMB_REMOTE=8;
const uint8_t BOMB_MINE=16;
const uint8_t BOMB_FAKE=32;

//Bomb::Picture. The fuse burns from its first picture to the last one
const uint8_t PICTURE_LONG=0;
const uint8_t PICTURE_NORMAL=5;
const uint8_t PICTURE_SHORT=9;
const uint8_t PICTURE_LAST=11;
const uint8_t PICTURE_REMOTE=12;
const uint8_t PICTURE_MINE=13; //The next one when it is ready

const uint16_t FUSE_PICTURE_MS=500; //Bomb::PictureMs
const uint32_t BLAST_PICTURE_MS=17; //Blast::PictureMs, after the first one

//Goes as it is through the network
struct Bomb
{
	uint8_t X;
	uint8_t Y;
	uint8_t Picture;
	uint8_t FirstPicture;
	uint32_t LitAt;
	uint16_t PictureMs;
	uint8_t Unused;
	uint8_t InUse;
	uint8_t Reach;
	uint8_t TriggerReach; //Of a mine
	uint8_t MustExplode; //Hit by a blast: 1, then 2 at the next step
};
static_assert(sizeof(Bomb)==16,"older versions of the game send this size");

struct Blast
{
	uint8_t X;
	uint8_t Y;
	uint8_t Picture;
	uint8_t InUse;
	uint32_t LitAt;
	uint32_t PictureMs;
	uint8_t Type; //TILE_CRATE when a crate burns, else TILE_FLOOR
};

struct Game;

void PlaceBomb(Game& G,int Num,uint8_t Kind); //Under the player, if he may
bool AddBomb(Game& G,int Num,int Index,const Bomb& New); //From another computer. False without room
int FindBomb(const Game& G,int Num,int X,int Y); //-1 without one
void ExplodeBomb(Game& G,int Num,int Index);
int OldestRemoteBomb(const Game& G,int Num); //-1 without one
bool UseDetonator(Game& G,int Num); //False without a remote bomb
void TriggerMines(Game& G,int Num); //Those that see the player
int FreeDistance(const Game& G,int X1,int Y1,int X2,int Y2); //NO_FREE_WAY unless in line with nothing between
void BurnBombs(Game& G); //One step of all fuses
void BurnBlasts(Game& G); //One step of all blasts
uint32_t BlastMs(uint8_t Type); //How long a blast burns. Of Blast::Type
//For a match that another computer plays: bombs and blasts look as they do at Game::Now, and a blast that is over goes
void SetPictures(Game& G);
void ClearBombs(Game& G); //Without explosion. The blasts too
void CountBombs(Game& G); //After a change of InUse
void CountBlasts(Game& G);
#endif
