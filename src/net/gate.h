#ifndef _NET_GATE_H_
#define _NET_GATE_H_
#include "net/messages.h"

enum class Side
{
	Client,
	Host
};

//How far a client is with its host. Both know it
enum class Stage
{
	Connected,
	Greeted, //HELLO is there, JOIN comes next. Then the answer of the host
	Welcomed,
	Ruled, //It has the rules
	Playing //It has the match. For the host: as soon as it let the client in
};

//Who may send which message, and when. All others are refused, whatever they hold
bool MayCome(const Message& M,Side From,Stage Now);

//A client speaks only for its own players: False for another number of them
bool IsForOwn(const Message& M,int NumPlayers,int NumHumans);
#endif
