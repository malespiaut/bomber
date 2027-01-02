#ifndef _NET_CLIENT_H_
#define _NET_CLIENT_H_
#include <deque>
#include <string>
#include <vector>
#include "net/changes.h"
#include "net/chat.h"
#include "net/fires.h"
#include "net/gate.h"
#include "net/ownplayers.h"
#include "net/remoteplayers.h"
#include "net/skintransfer.h"
#include "net/transport.h"

const int ANSWER_MS=5000; //From the start to the first match

enum class EndReason
{
	None, //It goes on
	NoAnswer, //No game there, or not any more
	OtherVersion, //HostVersion tells which one
	Full,
	NoSpectators,
	TooManySpectators,
	NotKnown,
	Refused, //For a reason that only newer versions know
	HostLeft,
	TooManyMessages,
	LineLost,
	WrongMessage //The match could differ from now on
};

//A program that plays in the match of a host. It writes down what the host tells, and shows it as it
//was a moment ago. docs/protocol.md calls that time V
class Client
{
public:
	//Connects at once. Net must live longer
	Client(Transport& Net,Address HostAt,const std::vector<NewPlayer>& Players,uint32_t Now);

	//Now: of a clock in milliseconds. Seconds: since the last step. Held: of each own player
	void Step(uint32_t Now,float Seconds=0,const StepInput& Held={});
	void Leave(void);

	bool IsPlaying(void) const {return !IsOver&&(Now==Stage::Playing);}
	EndReason End(void) const {return Reason;} //When it is over, by the host or the line
	uint16_t HostVersion(void) const {return OtherVersion;}

	const Game& Match(void) const {return Known;} //As the host had it at the time V
	//The same with the own players, and what they did without an answer yet. Only its Events are new
	const Game& Picture(void) const {return Shown;}
	bool IsWaiting(void) const {return IsPlaying()&&!MayAct;} //The line is too bad: the own players stand still
	int DelayOf(int Player) const {return Delays[Player];} //Of his program: to the host and back, in milliseconds
	const Seats& Players(void) const {return KnownSeats;}
	uint8_t Id(void) const {return OwnId;} //In Seats::Ids
	const std::string& GameName(void) const {return Name;}
	const RulesMessage& Rules(void) const {return HostRules;}
	void Say(const ChatMessage& M); //From a player of this computer
	std::vector<HeardText> TakeHeard(void); //What the others wrote since the last call

	const std::optional<SkinMessage>& Skin(void) const {return HostSkin;} //Of the host, as soon as it is known
	void GetSkin(void); //Asks for its files. It can fail: then nothing follows
	std::optional<SkinData> TakeSkin(void); //Once, when all have arrived

private:
	Transport& Net;
	const int Host; //Of Net
	const JoinMessage Join;
	const uint32_t StartedAt;
	Stage Now=Stage::Connected;
	bool IsOver=false;
	EndReason Reason=EndReason::None;
	uint16_t OtherVersion=0;
	uint8_t OwnId=0;
	std::string Name;
	RulesMessage HostRules={};
	std::optional<RulesMessage> NewRules; //They count from the next change on
	Game Known={}; //Only the host changes it: see ApplyChanges and UsePlaces
	Seats KnownSeats={};
	FireLog Fires;
	OwnPlayers Own;
	Game Shown={};

	//What arrived, but not for the time V yet
	struct Waiting
	{
		std::optional<RulesMessage> Rules;
		struct ChangesMessage Changes;
		size_t Bytes;
		std::vector<SaidMessage> Said={}; //After these changes
	};
	std::deque<Waiting> Queue;
	size_t QueueBytes=0;
	std::deque<PlacesMessage> Places;
	std::vector<MatchEvent> Events; //Of the changes in this step
	std::vector<HeardText> Heard;
	std::optional<SkinMessage> HostSkin;
	std::optional<SkinReceiver> NewSkin; //On its way

	uint32_t LastChange=0; //That arrived
	uint32_t LastTime=0; //Its time
	uint32_t Applied=0;
	uint32_t Newest=0; //Up to this time, the client has everything
	uint32_t V=0;
	uint32_t Clock=0; //Of the last step
	uint32_t HeardAt=0;
	uint32_t PlacesAt=0; //When the last ones were used
	bool MayAct=false;
	int Delays[MAX_PLAYERS]={};

	void Finish(EndReason Why);
	void Receive(const std::string& Data);
	bool Take(const Message& M,size_t Bytes);
	bool TakeEnd(EndReason Why);
	bool TakeChanges(const ChangesMessage& M,size_t Bytes);
	void TakePlaces(const PlacesMessage& M);
	void TakeSkinPart(const std::optional<Message>& M);
	void AskForSkin(void);
	bool TakeSaid(const SaidMessage& M,size_t Bytes);
	bool Hear(const SaidMessage& M);
	bool Apply(const Waiting& W);
	void UsePlaces(const PlacesMessage& M);
	void UsePlacesBefore(uint32_t Change);
	bool IsOwn(int Player) const;
	void MoveTime(uint32_t Ms);
	bool FollowTime(void);
	void WalkOthers(float Seconds);
	void ShowEvents(void);
	void Play(float Seconds,const StepInput& Held,uint32_t Ms);
};
#endif
