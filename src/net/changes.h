#ifndef _NET_CHANGES_H_
#define _NET_CHANGES_H_
#include "core/game.h"
#include "net/messages.h"

//What the programs know of the players besides the match
struct Seats
{
	uint8_t Ids[MAX_PLAYERS]; //Of the program of each player
	uint8_t Jumps[MAX_PLAYERS]; //How often the host put him somewhere
	uint8_t Roster; //How often a player came or left
};

//In Game::Scores of a network match, instead of the name of a team: each program has its own language.
//No player can have such a name. At the number of the team, for KeepLeaver
extern const char* const TEAM_MARKS[NUM_TEAMS+1];

//What makes Known the same as Now. Without the pictures, which follow from the time, and without the
//places of players who only walked. Who left must be taken out of Known before
std::vector<Record> CompareGames(const Game& Known,const Seats& KnownSeats,const Game& Now,const Seats& NowSeats);

//False if it can not be: then nothing changes
bool ApplyChanges(Game& Known,Seats& KnownSeats,const ChangesMessage& M);

//Only those for the eyes and the ears: nothing for the others, or for a player who is missing
std::optional<MatchEvent> MessageOf(const Event& E);
std::optional<Event> EventOf(const MatchEvent& E);

void TakeOutPlayer(Game& G,Seats& S,int Num);
#endif
