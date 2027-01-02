#ifndef _NET_OWNPLAYERS_H_
#define _NET_OWNPLAYERS_H_
#include <deque>
#include <optional>
#include "core/match.h"
#include "net/changes.h"
#include "net/fires.h"

const uint32_t SAMPLE_MS=33;

//The players of a client. They walk at once, on the picture that it shows. Samples tell the host of it,
//and what they did stays in the picture until its answer is there
class OwnPlayers
{
public:
	//Shown: the match as the host has it, at the time that the client sees. Afterwards also with
	//the own players, and what they did. Held: one for each, bots too
	void Step(Game& Shown,const Seats& S,uint8_t OwnId,const StepInput& Held,const FireLog& Fires,const GameRules& Rules,uint32_t Clock,bool MayAct);

	void Arrived(uint32_t Ack); //At the host, up to this sample. They are not sent again
	void Answered(uint32_t Ack); //What the host made of them is in the match
	bool IsFull(void) const {return Last-LastArrived>=MAX_SAMPLES;} //The host does not answer
	std::optional<MovesMessage> Message(uint32_t Clock); //When there is one to send

private:
	struct Player
	{
		struct Bomber Body={}; //Only what the keys change. All else is the host's
		uint8_t Jump=0;
		uint32_t Round=0;
		bool IsKnown=false;
		bool IsPut=false; //No sample from this place yet
		bool IsBurnt=false; //For this client alone: the host may not agree
		uint32_t BurntAt=0;
	};
	Player Players[MAX_PLAYERS];
	std::vector<int> Numbers; //Of each one in the match. Without bots
	std::vector<int> KeySets;

	std::deque<Sample> Samples; //Up to Last
	uint32_t Last=0;
	uint32_t LastArrived=0;
	uint32_t CheckedTo=0; //For fires: the time of the last sample
	uint32_t SampledAt=0;
	bool IsNew=false; //A sample that was never sent
	uint32_t SentAt=0;

	void FindNumbers(const Game& Shown,const Seats& S,uint8_t OwnId);
	void Repeat(Game& Shown,const Seats& S,const Sample& Old) const;
	void Enter(Game& Shown,const Seats& S,int k,uint32_t Clock);
	void Leave(const Game& Shown,int k);
	bool Burn(Game& Shown,int k,const FireLog& Fires,const GameRules& Rules,uint32_t Clock);
	void AddSample(const Game& Shown,const std::vector<Deed>& Deeds,uint32_t Clock);
};
#endif
