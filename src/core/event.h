#ifndef _CORE_EVENT_H_
#define _CORE_EVENT_H_

enum class EventType
{
	BombPlaced, //Player, Index
};

//What a rule did, for the screen, the sound and the network
struct Event
{
	EventType Type;
	int Player;
	int X;
	int Y;
	int Index;
};
#endif
