#ifndef _NET_FIRES_H_
#define _NET_FIRES_H_
#include <vector>
#include "core/death.h"
#include "core/game.h"
#include "core/rules.h"
#include "net/messages.h"

const uint32_t FIRE_MEMORY_MS=1000;

//The blasts of the last second. A player burns in those that he sees, some time ago. Host and client
//hold the same ones and ask in the same way, so that both see him die in the same fire
class FireLog
{
public:
	void Take(const ChangesMessage& M);
	//Whose fires touch player Num at this place, from the time of the last check to this one
	Burners Touching(const Game& G,int Num,PixelPlace At,uint32_t From,uint32_t To,const GameRules& Rules) const;

private:
	struct Fire
	{
		uint8_t Owner;
		uint8_t Slot;
		struct Cell At;
		uint32_t LitAt;
		uint32_t End; //The first moment without it
	};
	std::vector<Fire> All;
	uint32_t Round=0;
	uint32_t StartedAt=0;

	void Cut(const BlastGoneRecord& R,uint32_t Time);
	void TakeOut(int Num);
};
#endif
