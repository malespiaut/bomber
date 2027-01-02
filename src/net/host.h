#ifndef _NET_HOST_H_
#define _NET_HOST_H_
#include <string>
#include <vector>
#include "net/changes.h"
#include "net/gate.h"
#include "net/transport.h"

const int JOIN_MS=3000; //From the connection to JOIN
//Messages of one client in one second
const int HANDLED_MESSAGES=200;
const int MAX_MESSAGE_RATE=1000;

struct HostSetup
{
	std::string Name; //Of the game
	std::string Map; //Empty for the default one
	struct GameOptions Options;
	std::vector<NewPlayer> Players; //On this computer
};

//The one program that has the true match. It lets players in and out, and tells them the match. The
//caller plays it and starts the rounds, between two steps. Net and G must live longer
class Host
{
public:
	//Takes all players out of G and puts the own ones in. The board stays
	Host(Transport& Net,Game& G,const HostSetup& Setup);

	void Step(uint32_t Now); //Of a clock in milliseconds, not of the match
	const GameOptions& Options(void) const {return Rules.Options;} //With teams as soon as a player has one

	void SetRules(const GameOptions& Options,const std::string& Map); //All get them before the next round

	void Close(void); //Nobody comes in any more. Goes on with Step until IsClosed
	bool IsClosed(void) const; //All know it, or had time enough

private:
	struct Peer
	{
		int Number; //Of Net
		uint32_t Since; //When it connected
		Stage Now=Stage::Connected;
		uint8_t Id=0; //Once it plays
		bool HasRules=false;
		uint32_t CountedSince=0;
		int NumMessages=0; //Since then
	};

	Transport& Net;
	Game& G;
	Seats Players={};
	std::string Name;
	RulesMessage Rules;
	std::vector<Peer> Peers;
	uint8_t LastId;
	uint32_t Now=0;
	uint32_t LastChange=0;
	bool HasNews=false; //Somebody came or left, or other rules, or a new round
	uint32_t ToldRound=0; //Of the last step
	uint32_t ToldStart=0;
	bool IsClosing=false;
	uint32_t ClosingSince=0;

	void AddPlayers(uint8_t Id,const std::vector<NewPlayer>& New);
	void TakeOut(uint8_t Id);
	void SetTeamPlay(void);
	void AskForRules(void);
	uint8_t FreeId(void);
	Peer* Find(int Number);
	void Send(const Peer& P,const Message& M);
	void Drop(int Number);
	void Refuse(int Number,RefuseReason Reason);
	bool IsFlood(Peer& P);
	bool MayTake(const Peer& P,const Message& M) const;
	void Receive(int Number,const std::string& Data);
	void Take(Peer& P,const HelloMessage& M);
	void Take(Peer& P,const JoinMessage& M);
	void DropStrangers(void);
	void SeeNewRound(void);
	void TellNews(void);
};
#endif
