#ifndef _CORE_WALK_H_
#define _CORE_WALK_H_

struct Game;
struct GameRules;
struct Bomber;

const int WALK_SPEED=6; //DX or DY of a player who walks

struct Speed
{
	int X; //From -WALK_SPEED to WALK_SPEED
	int Y;
};
struct Speed SpeedOf(const Bomber& P); //Of the keys in Does, which can be reversed

//One step. He stops before what blocks him and goes around corners
void MovePlayer(Game& G,int Num,float DX,float DY);
//The same, and he takes the bonus that he finds
void WalkPlayer(Game& G,int Num,float DX,float DY,const GameRules& Rules);
//Another computer moves this player. Until it tells more, he goes on as before
void GuessWalk(Game& G,int Num);
#endif
