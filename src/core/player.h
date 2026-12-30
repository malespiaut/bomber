#ifndef _CORE_PLAYER_H_
#define _CORE_PLAYER_H_
#include <cstdint>

//Bomber::Look
const uint8_t LOOK_LEFT=1;
const uint8_t LOOK_RIGHT=2;
const uint8_t LOOK_UP=3;
const uint8_t LOOK_DOWN=4;
const uint8_t LOOK_DEAD=5;

//Bomber::Team
const uint8_t VOID_TEAM=0; //Plays alone
const uint8_t RED_TEAM=1;
const uint8_t BLUE_TEAM=2;
const uint8_t NUM_TEAMS=2;

const int FIRST_BOT_KEYS=4; //Bomber::Keys. Bots come after the sets of keys

//The keys that a player holds, or what he does in this step
struct Actions
{
	bool Up;
	bool Down;
	bool Left;
	bool Right;
	bool Bomb;
	bool Detonator;
	bool Fake;
};

enum class Axis: uint8_t
{
	None,
	Horizontal,
	Vertical
};

//Fields with French names belong to rules that are not in the core yet
struct Bomber
{
	float X; //In pixels
	float Y;

	uint8_t InGame;
	uint8_t MaxBombs; //At once
	uint8_t BombsLeft;
	uint8_t Sprite;

	uint8_t Look;
	uint8_t Reach;
	uint8_t MinesLeft;

	uint32_t ReversedAt;
	uint32_t FuseAt; //When FuseType changed
	uint32_t PictureAt; //When Sprite changed

	uint16_t Frag;
	uint16_t AK;
	uint32_t Parties;

	uint8_t Keys;
	uint8_t Team;

	uint8_t FuseType; //BOMB_NORMAL, BOMB_LONG or BOMB_SHORT
	uint8_t HasRemote;
	uint8_t HasFakes;
	int8_t Steering; //-1 when the keys are reversed, else 1
	char Nom[32]; //Ends with 0

	uint8_t SndExplose;
	uint8_t SndBonus;
	uint8_t SndVache;
	uint8_t SndMort;
	uint8_t SndAK;
	uint8_t SndTeleport;

	int16_t DX; //Where another computer moves this player
	int16_t DY;
	uint8_t Color;
	uint32_t ToldAt; //When the other computers heard of him
	uint32_t StartTime;

	struct Actions Does; //In this step
	enum Axis LastAxis; //Of the last arrow key that went down. None for a bot
	uint32_t BombKeyAt; //When it did something
	uint32_t FakeKeyAt;
	bool IsDetonatorHeld;

	int ToldDX; //What the other computers know
	int ToldDY;
};

int TileOf(float Position); //Column or row
bool IsSameTeam(const Bomber& A,const Bomber& B);
#endif
