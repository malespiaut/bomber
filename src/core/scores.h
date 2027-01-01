#ifndef _CORE_SCORES_H_
#define _CORE_SCORES_H_
#include <vector>
#include "core/scorefile.h"

struct Bomber;
struct Game;
struct GameRules;

const int MAX_SCORES=8; //That a session keeps

int Points(const SavedScore& Score,const GameRules& Rules);

enum class ScoreOrder
{
	ByPoints,
	ByYield //Points for each round
};

void SortScores(std::vector<SavedScore>& Scores,const GameRules& Rules,ScoreOrder Order=ScoreOrder::ByPoints); //The best first

SavedScore PlayerScore(const Bomber& P);
SavedScore TeamScore(const Game& G,uint8_t Team,const char* Name); //All its players together
//One for each player without a team, then one for each team. TeamNames: at the number of the team
std::vector<SavedScore> CurrentScores(const Game& G,const char* const* TeamNames,const GameRules& Rules);

//For the end of the session. Players with the same name share one score: the last one counts
void KeepScore(Game& G,const SavedScore& Score,const GameRules& Rules);
void KeepLeaver(Game& G,int Num,const char* const* TeamNames,const GameRules& Rules); //His score, and that of his team
#endif
