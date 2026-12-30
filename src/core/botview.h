#ifndef _CORE_BOTVIEW_H_
#define _CORE_BOTVIEW_H_
#include "core/board.h"

struct Game;
struct GameRules;

//BotCell::Danger. The lower, the sooner the cell burns
const int NO_DANGER=0;
const int BURNS_NOW=1;
const int BURNS_SOON=5;
const int BURNS_LATE=11;

const int BOMB_FEAR=60; //Interest that a bomb takes away, for each cell nearer to it

//What a bot thinks of a cell
struct BotCell
{
	int Interest; //It goes to the safe cell that has the most
	int Danger;
	int BombDanger; //Of the bombs here, with those that set them off
	bool HasTarget; //A bomb here hits a crate or an enemy
	bool IsBlocked;
	bool HasBomb;
	bool IsHit; //By a blast that the bot imagines
	int HitBy; //Owner of that blast
};

//The board, as one bot sees it in this step
struct BotView
{
	const Game& G;
	const GameRules& Rules;
	int Num; //Of the bot
	int X; //Where it stands
	int Y;
	BotCell Cells[BOARD_WIDTH][BOARD_HEIGHT];
};

BotView LookAround(const Game& G,int Num,const GameRules& Rules);
void ImagineBlast(BotView& V,int Owner,int Index); //Of this bomb, and of those that it sets off
bool IsBlastUseful(const BotView& V,int Index); //Of its own bomb: it costs no points

//DX, DY: a way, one of them is 0 and the other -1 or 1
bool CanEnter(const BotView& V,int DX,int DY); //The next cell, if it is safe enough
bool IsDeadEnd(const BotView& V,int X,int Y,int DX,int DY,int Reach); //No shelter from a bomb at X, Y
bool IsBombUseful(const BotView& V,int DX,int DY); //Here, and the bot can still flee. 0, 0: any way
bool AreWaysEqual(const BotView& V); //All four
#endif
