#ifndef _CORE_BOT_H_
#define _CORE_BOT_H_
#include <cstdint>
#include "core/player.h"

struct Game;
struct GameRules;

//What a bot keeps from one step to the next
struct BotMemory
{
	uint32_t ThoughtAt; //When it last looked around
	int X; //Where it stood then
	int Y;
	uint32_t WorkedAt; //When it last used a bomb or the detonator, 0 for never

	bool IsWandering;
	uint32_t WanderedAt; //When it chose this way
	int WanderDX;
	int WanderDY;

	Actions Pressed; //The last keys that it really pressed
	uint32_t PressAt; //When it will press others, 0 when it does not hesitate
};

void MoveBot(Game& G,int Num,const GameRules& Rules); //Sets Bomber::Does
#endif
