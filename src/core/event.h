#ifndef _CORE_EVENT_H_
#define _CORE_EVENT_H_

enum class EventType
{
	//For the screen
	TileChanged, //X, Y: another floor, crate or bonus
	TileMoved, //X, Y: something that stands on it
	CrossMoved, //X, Y: something in the whole column and row

	//For the ears
	BombExploded, //Player, X

	//For the other computers
	BombSetOff, //Player, X, Y: by a detonator or near a mine. Other owns it. BombExploded follows
	BonusBurnt, //Player, X, Y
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
	int Other; //Player
};
#endif
