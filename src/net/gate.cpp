#include "net/gate.h"
#include <iterator>

struct Passage
{
	Side From;
	Stage First,Last;
};

//In the order of the messages: see docs/protocol.md
static const Passage PASSAGES[]={
	{Side::Client,Stage::Connected,Stage::Connected}, //HELLO
	{Side::Host,Stage::Greeted,Stage::Greeted}, //REFUSED
	{Side::Client,Stage::Greeted,Stage::Greeted}, //JOIN
	{Side::Host,Stage::Greeted,Stage::Greeted}, //WELCOME
	{Side::Host,Stage::Welcomed,Stage::Playing}, //RULES
	{Side::Host,Stage::Ruled,Stage::Playing}, //CHANGES
	{Side::Host,Stage::Greeted,Stage::Playing}, //PLACES. It can overtake all others
	{Side::Client,Stage::Playing,Stage::Playing}, //MOVES
	{Side::Client,Stage::Playing,Stage::Playing}, //CHAT
	{Side::Host,Stage::Welcomed,Stage::Playing}, //SAID
	{Side::Host,Stage::Welcomed,Stage::Playing}, //HEIRS
	{Side::Host,Stage::Welcomed,Stage::Playing}, //LEAVING
	{Side::Host,Stage::Ruled,Stage::Playing}, //SKIN
	{Side::Client,Stage::Playing,Stage::Playing}, //GET
	{Side::Host,Stage::Ruled,Stage::Playing}, //BLOCK
};
static_assert(std::size(PASSAGES)==std::variant_size_v<Message>,"each message needs a line");

bool MayCome(const Message& M,Side From,Stage Now)
{
	const Passage& P=PASSAGES[M.index()];
	return (From==P.From)&&(Now>=P.First)&&(Now<=P.Last);
}

bool IsForOwn(const Message& M,int NumPlayers,int NumHumans)
{
	if(const auto* pMoves=std::get_if<MovesMessage>(&M))
	{
		return pMoves->NumPlayers==NumHumans;
	}
	if(const auto* pChat=std::get_if<ChatMessage>(&M))
	{
		return pChat->From<NumPlayers;
	}
	return true;
}
