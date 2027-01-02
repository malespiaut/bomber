#ifndef _CORE_DEATH_H_
#define _CORE_DEATH_H_
#include <array>
#include "core/board.h"

struct Bomber;
struct Game;
struct GameRules;

bool IsBurnt(const Bomber& P,int X,int Y); //By a blast on this tile
//If a blast touches the player, he dies. Its owners get the point, or he killed himself
void BurnPlayer(Game& G,int Num,const GameRules& Rules);

//The same in two steps, for a player who saw the fires at another time
using Burners=std::array<bool,MAX_PLAYERS>; //Whose blasts touch him
bool CanBurn(const Game& G,int Num,int Owner,const GameRules& Rules); //False for the others of his team
void KillPlayer(Game& G,int Num,const Burners& Who); //Nothing if there is none
#endif
