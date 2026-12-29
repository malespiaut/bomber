#ifndef _CORE_CRATES_H_
#define _CORE_CRATES_H_
#include <cstdint>

struct Game;
struct Random;

//Puts crates on the floor, but not near the starting places. Percent: chance
//of each cell. Weights: chance of each bonus, from 0 for none to NUM_BONUS
void AddCrates(Game& G,const uint8_t* Starts,int Percent,const uint8_t* Weights);
int ChooseBonus(Random& Dice,const uint8_t* Weights);
#endif
