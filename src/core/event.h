#ifndef _CORE_EVENT_H_
#define _CORE_EVENT_H_

enum class EventType
{
	//For the screen
	TileChanged, //X, Y: another floor, crate or bonus
	TileMoved, //X, Y: something that stands on it
	CrossMoved, //X, Y: something in the whole column and row
	BoardChanged, //All of it
	CountdownSeen, //Index: seconds before sudden death

	//For the ears
	BombExploded, //Player, X
	BonusHeard, //Player
	CowHeard, //Player: a bonus for others
	TeleportHeard, //Player
	DeathHeard, //Player
	BeepHeard,

	//For the other computers
	BombSetOff, //Player, X, Y: by a detonator or near a mine. Other owns it. BombExploded follows
	BonusGone, //Player, X, Y: taken or burnt
	BombPlaced, //Player, Index
	LongFuseGiven, //By Player to Other
	ShortFuseGiven,
	KeysReversed,
	Teleported, //Other goes to X, Y because of Player
	AllBlownUp, //Player
	NuclearTaken, //Player
	PlayerMoved, //Player. X, Y: where he goes, from -WALK_SPEED to WALK_SPEED

	//For all three
	PlayerKilled, //Player, by Other
	PlayerSuicide, //Player
	SuddenDeathStarted,
	RoundOver, //A new one must start
};

//What a rule did, for the screen, the sound and the network
struct Event
{
	EventType Type;
	int Player; //-1 for nobody
	int X;
	int Y;
	int Index;
	int Other; //Player
};
#endif
