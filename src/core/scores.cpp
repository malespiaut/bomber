#include "core/scores.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "core/game.h"
#include "core/rules.h"

int Points(const SavedScore& Score,const GameRules& Rules)
{
	return (int)(Rules.KillPoints*Score.Kills-Rules.SuicidePoints*Score.Suicides);
}

void SortScores(std::vector<SavedScore>& Scores,const GameRules& Rules,ScoreOrder Order)
{
	const bool IsByYield=Order==ScoreOrder::ByYield;
	const auto RoundsOf=[](const SavedScore& S) {return std::max<int64_t>(S.Rounds,1);}; //A damaged file can have 0
	const auto IsBetter=[&](const SavedScore& A,const SavedScore& B)
	{
		//A/a > B/b is A*b > B*a
		const int64_t ValueA=Points(A,Rules)*(IsByYield?RoundsOf(B):1);
		const int64_t ValueB=Points(B,Rules)*(IsByYield?RoundsOf(A):1);
		if(ValueA!=ValueB)
		{
			return ValueA>ValueB;
		}
		return (A.Kills>B.Kills)||(IsByYield&&(A.Kills==B.Kills)&&(A.Rounds<B.Rounds));
	};
	std::stable_sort(Scores.begin(),Scores.end(),IsBetter);
}

SavedScore PlayerScore(const Bomber& P)
{
	SavedScore Score={};
	snprintf(Score.Name,sizeof(Score.Name),"%s",P.Name); //Zeros after the end: the name goes into a file
	Score.Kills=P.Kills;
	Score.Suicides=P.Suicides;
	Score.Rounds=P.Rounds;
	return Score;
}

static bool IsIn(const Bomber& P,uint8_t Team)
{
	return P.InGame&&(P.Team==Team);
}

static bool HasPlayers(const Game& G,uint8_t Team)
{
	const auto* End=G.Bombers+G.NumPlayers;
	return std::any_of(G.Bombers,End,[&](const Bomber& P){return IsIn(P,Team);});
}

SavedScore TeamScore(const Game& G,uint8_t Team,const char* Name)
{
	SavedScore Score={};
	snprintf(Score.Name,sizeof(Score.Name),"%s",Name);
	for(int p=0;p<G.NumPlayers;p++)
	{
		const Bomber& P=G.Bombers[p];
		if(IsIn(P,Team))
		{
			Score.Kills+=P.Kills;
			Score.Suicides+=P.Suicides;
			Score.Rounds=std::max(Score.Rounds,P.Rounds);
		}
	}
	return Score;
}

std::vector<SavedScore> CurrentScores(const Game& G,const char* const* TeamNames,const GameRules& Rules)
{
	std::vector<SavedScore> Scores;
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(!Rules.IsTeamPlay||(G.Bombers[p].Team==VOID_TEAM))
		{
			Scores.push_back(PlayerScore(G.Bombers[p]));
		}
	}
	for(uint8_t t=RED_TEAM;Rules.IsTeamPlay&&(t<=NUM_TEAMS);t++)
	{
		if(HasPlayers(G,t))
		{
			Scores.push_back(TeamScore(G,t,TeamNames[t]));
		}
	}
	return Scores;
}

void KeepScore(Game& G,const SavedScore& Score,const GameRules& Rules)
{
	for(SavedScore& Old: G.Scores)
	{
		if(strcmp(Old.Name,Score.Name)==0)
		{
			Old=Score;
			return;
		}
	}
	if(G.Scores.size()<MAX_SCORES)
	{
		G.Scores.push_back(Score);
		return;
	}

	//No room: only a better score comes in
	const auto IsLower=[&](const SavedScore& A,const SavedScore& B){return Points(A,Rules)<Points(B,Rules);};
	const auto Lowest=std::min_element(G.Scores.begin(),G.Scores.end(),IsLower);
	if(IsLower(*Lowest,Score))
	{
		*Lowest=Score;
	}
}

void KeepLeaver(Game& G,int Num,const char* const* TeamNames,const GameRules& Rules)
{
	const Bomber& P=G.Bombers[Num];
	KeepScore(G,PlayerScore(P),Rules);
	if(Rules.IsTeamPlay&&(P.Team!=VOID_TEAM)&&HasPlayers(G,P.Team))
	{
		KeepScore(G,TeamScore(G,P.Team,TeamNames[P.Team]),Rules);
	}
}
