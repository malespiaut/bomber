#ifndef _NET_CHAT_H_
#define _NET_CHAT_H_
#include <algorithm>
#include <cstdint>
#include <string>
#include "core/game.h"
#include "net/messages.h"

const int CHAT_BURST=5; //Messages at once
const uint32_t CHAT_MS=1000; //Then one each time this has passed

//A text for a player of this computer
struct HeardText
{
	std::string From; //Name. Empty for the host itself
	uint8_t Color; //Of the player who wrote it
	ChatTo To;
	std::string Text;
};

//M.From must be a player of G, or nobody
inline HeardText HeardOf(const Game& G,const SaidMessage& M)
{
	const bool IsPlayer=M.From!=NOBODY_THERE;
	return {IsPlayer?G.Bombers[M.From].Name:"",uint8_t(IsPlayer?G.Bombers[M.From].Color:0),M.To,M.Text};
}

//Nobody can fill the screens of the others
class ChatLimit
{
public:
	explicit ChatLimit(int AtOnce): AtOnce(AtOnce),NumLeft(AtOnce) {}

	//True if one more may go out
	bool Take(uint32_t Now)
	{
		const uint32_t NumNew=(Now-Since)/CHAT_MS;
		Since+=NumNew*CHAT_MS;
		NumLeft=std::min(AtOnce,NumLeft+NumNew);
		if(NumLeft==0)
		{
			return false;
		}
		NumLeft--;
		return true;
	}

private:
	uint32_t AtOnce;
	uint32_t NumLeft;
	uint32_t Since=0; //One more came then
};
#endif
