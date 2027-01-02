#ifndef _CORE_MATCH_H_
#define _CORE_MATCH_H_
#include "core/board.h"
#include "core/player.h"

struct Game;
struct GameRules;

//What comes from outside in each step
struct StepInput
{
	Actions Held[MAX_PLAYERS]; //Keys of each player. Not used for bots
};

void AddPlayer(Game& G,int Num,const char* Name,const GameRules& Rules); //With the keys of the same number, and no score
void RemovePlayer(Game& G,int Num); //With his bombs. Those after him move down by one
void StartPlayer(Game& G,int Num,const GameRules& Rules); //In a new round
void StartMatch(Game& G); //Before the first round
void StartRound(Game& G,const GameRules& Rules); //On the board that is there
float LimitStep(float Seconds); //For Game::StepSeconds: a slow computer slows the players down
void StepMatch(Game& G,const StepInput& In,const GameRules& Rules); //All rules, once

//In two steps: another computer can choose, and this one does it
Deed ChooseDeed(const Game& G,int Num); //From Bomber::Does
void DoDeed(Game& G,int Num,Deed D); //Where he stands. Nothing if his kit does not allow it

enum class Among
{
	Players,
	Living
};
int CountSides(const Game& G,Among Who); //Teams, and players without a team
#endif
