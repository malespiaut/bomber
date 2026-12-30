#ifndef _CORE_DEATH_H_
#define _CORE_DEATH_H_

struct Bomber;
struct Game;
struct GameRules;

bool IsBurnt(const Bomber& P,int X,int Y); //By a blast on this tile
//If a blast touches the player, he dies. Its owners get the point, or he killed himself
void BurnPlayer(Game& G,int Num,const GameRules& Rules);
#endif
