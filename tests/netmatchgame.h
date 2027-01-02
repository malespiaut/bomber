//A whole match for the tests of the network. No globals: each program has its own
#ifndef _NETMATCHGAME_H_
#define _NETMATCHGAME_H_
#include "core/crates.h"
#include "core/game.h"
#include "core/mapfile.h"
#include "core/match.h"
#include "core/rules.h"
#include "core/settings.h"

inline GameOptions UsualOptions(void)
{
	GameOptions Options;
	SetDefaultGameOptions(&Options);
	return Options;
}

inline void NewRound(Game& G,const GameOptions& Options,const MapPlan& Plan=DefaultMap())
{
	LayMap(G,Plan);
	AddCrates(G,Options.StartPos,Options.BLOC_COND,Options.BonusRepart);
	StartRound(G,RulesOf(Options));
}

//True if a round ended: a new one must start
inline bool TakeRoundOver(Game& G)
{
	bool IsOver=false;
	for(const Event& E: G.Events)
	{
		IsOver=IsOver||(E.Type==EventType::RoundOver);
	}
	G.Events.clear();
	return IsOver;
}

//One step. Bots play, players stand still
inline bool Play(Game& G,const GameOptions& Options,int StepMs=10)
{
	G.Now+=StepMs;
	G.StepSeconds=StepMs/1000.0f;
	StepMatch(G,{},RulesOf(Options));
	return TakeRoundOver(G);
}
#endif
