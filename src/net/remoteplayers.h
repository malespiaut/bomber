#ifndef _NET_REMOTEPLAYERS_H_
#define _NET_REMOTEPLAYERS_H_
#include "net/changes.h"
#include "net/fires.h"

const uint32_t LATEST_MS=1000; //No sample counts as older, and nobody is safe from fire for longer
const uint32_t GUESS_MS=250; //Without news, a player goes on for this time. Then he stands

//The players of the host's match that other programs move. It believes them only what can be
class RemotePlayers
{
public:
	void Enter(const Game& G,int Num);
	void Leave(int Num); //Those after him move down by one
	void Put(Game& G,int Num); //The host gave him the place that he has now

	//One player in one sample. He can burn, put down a bomb, take a bonus. A new jump number if he can not be there
	void Take(Game& G,Seats& S,int Num,const OwnPlace& O,uint32_t SeenAt,const FireLog& Fires,const GameRules& Rules);
	void StepBefore(Game& G,int Num,const FireLog& Fires,const GameRules& Rules); //StepMatch
	void StepAfter(Game& G,int Num,const GameRules& Rules);

private:
	struct Player
	{
		struct PixelPlace Good; //Where he last was for sure
		float SavedPixels; //How far he may go
		uint32_t SavedAt;
		uint32_t CheckedTo; //For fires
		bool IsPut; //He has not seen his new place yet
		uint32_t HeardAt;
	};
	Player Players[MAX_PLAYERS]={};

	bool MayBe(const Game& G,Player& P,PixelPlace At);
};
#endif
