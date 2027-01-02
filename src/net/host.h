#ifndef _NET_HOST_H_
#define _NET_HOST_H_
#include <string>
#include <vector>
#include "core/match.h"
#include "net/changes.h"
#include "net/chat.h"
#include "net/fires.h"
#include "net/gate.h"
#include "net/remoteplayers.h"
#include "net/skintransfer.h"
#include "net/transport.h"

const int JOIN_MS=3000; //From the connection to JOIN
//Messages of one client in one second
const int HANDLED_MESSAGES=200;
const int MAX_MESSAGE_RATE=1000;
const uint32_t PLACES_MS=33;
const int HOST_CHAT_BURST=2*CHAT_BURST; //On a bad line, those of some seconds arrive at once

struct HostSetup
{
	std::string Name; //Of the game
	std::string Map; //Empty for the default one
	struct GameOptions Options;
	std::vector<NewPlayer> Players; //On this computer
	SkinData Skin={}; //Without files: the clients only get its name
};

//The one program that has the true match. It lets players in and out, plays the match, and tells each
//program what changed in it. Net and G must live longer
class Host
{
public:
	//Takes all players out of G and puts the own ones in. The board stays
	Host(Transport& Net,Game& G,const HostSetup& Setup);

	//Before: the caller sets Now and StepSeconds of the match. After: it uses and empties the events. At RoundOver
	//it starts the next round, on a new board. Now: of a clock in milliseconds. Keys: of the own players
	void Step(uint32_t Now,const StepInput& Keys={});
	int DelayOf(int Player) const; //Of his program: to here and back, in milliseconds
	const RulesMessage& AllRules(void) const {return Rules;}
	const GameOptions& Options(void) const {return Rules.Options;} //With teams as soon as a player has one

	const Seats& AllSeats(void) const {return Players;}
	uint8_t Id(void) const; //Of this program, in Seats::Ids
	void Say(const ChatMessage& M); //From a player of this computer
	std::vector<HeardText> TakeHeard(void); //What the others wrote since the last call

	void SetRules(const GameOptions& Options,const std::string& Map); //All get them before the next change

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
		bool HasMatch=false; //Then it gets what changes
		uint32_t Handled=0; //Its last sample
		uint32_t SeenAt=0; //The time in it
		uint32_t CountedSince=0;
		int NumMessages=0; //Since then
		ChatLimit Chat{HOST_CHAT_BURST};
		SkinSender Skin{};
	};

	Transport& Net;
	Game& G;
	Seats Players={};
	std::string Name;
	RulesMessage Rules={};
	const SkinData Skin;
	std::vector<Peer> Peers;
	uint8_t LastId;
	uint32_t Now=0;
	Game Known={}; //What all clients have, as soon as everything has arrived
	Seats KnownSeats={};
	uint32_t LastChange=0;
	FireLog Fires; //Of Known
	RemotePlayers Remote;
	size_t NumSeen=0; //Events of G
	std::vector<MatchEvent> NewEvents;
	std::vector<HeardText> Heard;
	uint32_t PlacesAt=0;
	uint32_t ToldRound=0; //Of the last step
	uint32_t ToldStart=0;
	bool IsClosing=false;
	uint32_t ClosingSince=0;

	void AddPlayers(uint8_t Id,const std::vector<NewPlayer>& New);
	void TakeOut(uint8_t Id);
	void SetTeamPlay(void);
	bool IsRemote(int Player) const;
	std::vector<int> PlayersOf(uint8_t Id) const;
	std::vector<int> HumansOf(const Peer& P) const;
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
	void Take(Peer& P,const MovesMessage& M);
	void PassOn(uint8_t Id,const ChatMessage& M);
	void TakeSample(const Peer& P,const Sample& One,const GameRules& Rules);
	void ReceiveAll(void);
	void DropStrangers(void);
	GameRules RulesForAll(void) const;
	void SeeNewRound(void);
	void SeeEvents(void);
	void Play(const StepInput& Keys);
	void Tell(ChangesMessage M);
	void TellChanges(void);
	void TellNewcomers(void);
	void TellPlaces(void);
	void SendSkin(void);
};
#endif
