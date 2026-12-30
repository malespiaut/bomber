#ifndef _CORE_WALK_H_
#define _CORE_WALK_H_

struct Game;
struct GameRules;

const int WALK_SPEED=6; //DX or DY of a player who walks

//One step. He stops before what blocks him, goes around corners, and takes the bonus that he finds
void WalkPlayer(Game& G,int Num,float DX,float DY,const GameRules& Rules);
//Another computer moves this player. Until it tells more, he goes on as before
void GuessWalk(Game& G,int Num);
#endif
