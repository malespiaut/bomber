#ifndef _UI_PLAYERSSCREEN_H_
#define _UI_PLAYERSSCREEN_H_
#include <string>
#include "core/settings.h"
#include "ui/menu.h"

//Who plays on this computer, while the player changes it
struct PlayersSetup
{
	int Count; //The others are only out of sight
	char Names[MAX_PLAYERS][4*BMAX_NAME]; //Longer than allowed: the player learns how much is too long
	int32_t AreBots[MAX_PLAYERS];
	uint8_t Teams[MAX_PLAYERS];
	int32_t SavesScores;
	std::string Problem; //What the player must change. Empty if nothing
};

struct PlayersSetup ReadPlayers(const struct SETTINGS& Settings,int Count);
void KeepPlayers(const struct PlayersSetup& Setup,struct SETTINGS& Settings); //Without the wrong names

//Two players can have the same name: they share a line of the scores.
//IsReady: he starts the game, and all names are good. M, Setup and IsReady must live longer than the screen
struct Screen MakePlayersScreen(Menu& M,struct PlayersSetup& Setup,int Min,int Max,bool& IsReady);
#endif
