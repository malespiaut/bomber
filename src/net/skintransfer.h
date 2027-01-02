#ifndef _NET_SKINTRANSFER_H_
#define _NET_SKINTRANSFER_H_
#include <optional>
#include <string>
#include <vector>
#include "net/messages.h"

//The files of a skin on their way from a host to a client. In memory only: the game reads and writes them.
//The client asks for a few blocks, and for the next ones when it has them. So little is on the way at any
//time, and the match keeps its place on a slow line

const uint32_t BLOCKS_OF_GET=8;
const uint32_t GET_MS=20; //From one GET to the next
const uint32_t SKIN_LOST_MS=10000; //Without a block: the client gives up

struct SkinData
{
	SkinMessage Offer; //Name of the skin, name and size of each file
	std::vector<std::string> Files; //What is in them, in the same order
};

//Of the host, for one client. It can get each block once
class SkinSender
{
public:
	void Take(const GetBlockMessage& M,const SkinData& Skin); //Only for the next block
	std::vector<BlockMessage> Send(const SkinData& Skin,uint32_t Now); //Those that are due

private:
	size_t File=0; //The next block
	uint32_t Block=0;
	bool IsAsked=false;
	uint32_t SentAt=0;
};

class SkinReceiver
{
public:
	SkinReceiver(const SkinMessage& Offer,uint32_t Now); //With at least one file

	std::optional<GetBlockMessage> Ask(uint32_t Now);
	bool Take(const BlockMessage& M,uint32_t Now); //False if it is not what comes next. Then it is over
	bool IsComplete(void) const {return NumFiles==Skin.Files.size();}
	bool IsLost(uint32_t Now) const {return Now-HeardAt>=SKIN_LOST_MS;}

	SkinData Skin; //Its files grow with what arrives

private:
	size_t NumFiles=0; //That are complete
	uint32_t Block=0; //The next one
	uint32_t NumAsked=0; //That have not arrived
	uint32_t AskedAt;
	uint32_t HeardAt;
};
#endif
