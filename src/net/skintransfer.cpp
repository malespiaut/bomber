#include "net/skintransfer.h"
#include <algorithm>

static uint32_t CountBlocks(uint32_t Size)
{
	return (Size+SKIN_BLOCK-1)/SKIN_BLOCK;
}

void SkinSender::Take(const GetBlockMessage& M,const SkinData& Skin)
{
	IsAsked=IsAsked||((File<Skin.Files.size())&&(M.File==File)&&(M.From==Block));
}

std::vector<BlockMessage> SkinSender::Send(const SkinData& Skin,uint32_t Now)
{
	std::vector<BlockMessage> Blocks;
	if(!IsAsked||(Now-SentAt<GET_MS))
	{
		return Blocks;
	}
	IsAsked=false;
	SentAt=Now;
	const std::string& Data=Skin.Files[File];
	const uint32_t End=std::min(CountBlocks(Data.size()),Block+BLOCKS_OF_GET);
	for(;Block<End;Block++)
	{
		Blocks.push_back({uint8_t(File),Block,Data.substr(size_t(Block)*SKIN_BLOCK,SKIN_BLOCK)});
	}
	if(Block==CountBlocks(Data.size()))
	{
		File++;
		Block=0;
	}
	return Blocks;
}

SkinReceiver::SkinReceiver(const SkinMessage& Offer,uint32_t Now):
	Skin{Offer,std::vector<std::string>(Offer.Files.size())},AskedAt(Now-GET_MS),HeardAt(Now)
{
}

std::optional<GetBlockMessage> SkinReceiver::Ask(uint32_t Now)
{
	if(IsComplete()||(NumAsked>0)||(Now-AskedAt<GET_MS))
	{
		return std::nullopt;
	}
	AskedAt=Now;
	NumAsked=std::min(BLOCKS_OF_GET,CountBlocks(Skin.Offer.Files[NumFiles].Size)-Block);
	return GetBlockMessage{uint8_t(NumFiles),Block};
}

bool SkinReceiver::Take(const BlockMessage& M,uint32_t Now)
{
	if((NumAsked==0)||(M.File!=NumFiles)||(M.Number!=Block))
	{
		return false;
	}
	std::string& Data=Skin.Files[NumFiles];
	const size_t Size=Skin.Offer.Files[NumFiles].Size;
	if(M.Data.size()!=std::min<size_t>(SKIN_BLOCK,Size-Data.size()))
	{
		return false;
	}
	Data+=M.Data;
	HeardAt=Now;
	NumAsked--;
	Block++;
	if(Data.size()==Size)
	{
		NumFiles++;
		Block=0;
	}
	return true;
}
