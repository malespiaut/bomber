#ifndef _NET_CLIENT_H_
#define _NET_CLIENT_H_
#include <string>
#include <vector>
#include "net/changes.h"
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

//A program that plays in the match of a host. It writes down what the host tells
class Client
{
public:
	//Connects at once. Net must live longer
	Client(Transport& Net,Address HostAt,const std::vector<NewPlayer>& Players,uint32_t Now);

	void Step(uint32_t Now); //Of a clock in milliseconds
	void Leave(void);

	bool IsPlaying(void) const {return Now==Stage::Playing;}
	EndReason End(void) const {return Reason;} //When it is over, by the host or the line
	uint16_t HostVersion(void) const {return OtherVersion;}

	const Game& Match(void) const {return Known;} //As the host has it
	const Seats& Players(void) const {return KnownSeats;}
	uint8_t Id(void) const {return OwnId;} //In Seats::Ids
	const std::string& GameName(void) const {return Name;}
	const RulesMessage& Rules(void) const {return HostRules;}

private:
	enum class Stage
	{
		Connecting,
		Joining,
		Welcomed,
		Ruled, //It has the rules
		Playing,
		Ended
	};

	Transport& Net;
	const int Host; //Of Net
	const JoinMessage Join;
	const uint32_t StartedAt;
	Stage Now=Stage::Connecting;
	EndReason Reason=EndReason::None;
	uint16_t OtherVersion=0;
	uint8_t OwnId=0;
	std::string Name;
	RulesMessage HostRules={};
	uint32_t LastChange=0;
	Game Known={};
	Seats KnownSeats={};

	void Finish(EndReason Why);
	void Receive(const std::string& Data);
	bool Take(const RefusedMessage& M);
	bool Take(const WelcomeMessage& M);
	bool Take(const RulesMessage& M);
	bool Take(const ChangesMessage& M);
	bool Take(const LeavingMessage& M);
	template<class Other> bool Take(const Other&);
};
#endif
