#ifndef _CORE_BONUS_H_
#define _CORE_BONUS_H_
#include <cstdint>

//Tile::Bonus. These numbers go through the network. The others do nothing
const uint8_t BONUS_LONGER_BLAST=3;
const uint8_t BONUS_MORE_BOMBS=4;
const uint8_t BONUS_LONGEST_BLAST=5;
const uint8_t BONUS_SHORT_FUSE=6;
const uint8_t BONUS_NORMAL_FUSE=7;
const uint8_t BONUS_LONG_FUSE=8;
const uint8_t BONUS_FAKE_BOMBS=9;
const uint8_t BONUS_REMOTE_BOMBS=10;
const uint8_t BONUS_NUCLEAR=11;
const uint8_t BONUS_BLOW_UP_ALL=12;
const uint8_t BONUS_TELEPORT=14;
const uint8_t BONUS_MORE_MINES=15;
const uint8_t BONUS_REVERSED_KEYS=16;

struct Game;
struct GameRules;
struct Bomber;

void TakeBonus(Game& G,int Num,const GameRules& Rules); //If the player stands on one
void EndBonuses(Bomber& P,uint32_t Now,const GameRules& Rules); //Whose time is over

//Effects that also come from other computers
void BlowUpNuclear(Game& G,const GameRules& Rules);
void SetFuse(Bomber& P,uint8_t FuseType,uint32_t Since);
void ReverseKeys(Bomber& P,uint32_t Since,uint32_t Now,const GameRules& Rules);
void MoveToTile(Bomber& P,int X,int Y);
#endif
