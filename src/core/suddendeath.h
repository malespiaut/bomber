#ifndef _CORE_SUDDENDEATH_H_
#define _CORE_SUDDENDEATH_H_

struct Game;
struct GameRules;

//When the round takes too long, walls close in from the left and the right.
//The last seconds are counted down
void StepSuddenDeath(Game& G,const GameRules& Rules);
void StartSuddenDeath(Game& G); //Also when another computer says so. The bombs go away
void DropWall(Game& G,int X,int Y,const GameRules& Rules); //It kills who stands there
#endif
