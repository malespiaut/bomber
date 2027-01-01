#ifndef _UI_SCORESSCREEN_H_
#define _UI_SCORESSCREEN_H_
#include <string>
#include <vector>
#include "core/rules.h"
#include "core/scores.h"
#include "ui/menu.h"

//Tables of scores. M must live longer than the screens

//After a match, in the order of Scores. Path: the file for all matches, where a button leads
struct Screen MakeScoresScreen(Menu& M,const std::string& Title,const std::vector<SavedScore>& Scores,const GameRules& Rules,const std::string& Path);
//All matches, from this file. Without scores: tells it. With a damaged file: asks to delete it
struct Screen MakeAllScoresScreen(Menu& M,const std::string& Path,const GameRules& Rules,ScoreOrder Order=ScoreOrder::ByPoints);
#endif
