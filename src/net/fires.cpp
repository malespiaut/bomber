#include "net/fires.h"
#include <algorithm>
#include "core/bomb.h"

static const size_t MOST_FIRES=4096; //The host of a client could send more
static const int32_t MOST_BETWEEN_MS=100; //Shorter than a fire: it can not hide between two checks

void FireLog::Cut(const BlastGoneRecord& R,uint32_t Time)
{
	for(Fire& F: All)
	{
		if((F.Owner==R.Owner)&&(F.Slot==R.Slot)&&(int32_t(F.End-Time)>0))
		{
			F.End=Time;
		}
	}
}

void FireLog::TakeOut(int Num)
{
	All.erase(std::remove_if(All.begin(),All.end(),[&](const Fire& F) {return F.Owner==Num;}),All.end());
	for(Fire& F: All)
	{
		F.Owner-=F.Owner>Num;
	}
}

void FireLog::Take(const ChangesMessage& M)
{
	const auto IsOld=[&](const Fire& F) {return int32_t(M.Time-F.End)>int32_t(FIRE_MEMORY_MS);};
	All.erase(std::remove_if(All.begin(),All.end(),IsOld),All.end());
	for(const Record& R: M.Records) //Before its blasts
	{
		const auto* const pMatch=std::get_if<MatchRecord>(&R);
		if((pMatch!=nullptr)&&(M.IsWhole||(pMatch->Round!=Round)||(pMatch->StartedAt!=StartedAt)))
		{
			All.clear();
			Round=pMatch->Round;
			StartedAt=pMatch->StartedAt;
		}
	}
	for(const Record& R: M.Records)
	{
		if(const auto* pNew=std::get_if<BlastRecord>(&R))
		{
			All.push_back({pNew->Owner,pNew->Slot,pNew->At,pNew->LitAt,pNew->LitAt+BlastMs(pNew->Type)});
		}
		else if(const auto* pGone=std::get_if<BlastGoneRecord>(&R))
		{
			Cut(*pGone,M.Time);
		}
		else if(const auto* pLeft=std::get_if<PlayerLeftRecord>(&R))
		{
			TakeOut(pLeft->Number);
		}
	}
	if(All.size()>MOST_FIRES)
	{
		All.erase(All.begin(),All.end()-MOST_FIRES);
	}
}

Burners FireLog::Touching(const Game& G,int Num,PixelPlace At,uint32_t From,uint32_t To,const GameRules& Rules) const
{
	Bomber P={};
	P.X=At.X;
	P.Y=At.Y;
	if(int32_t(To-From)<=MOST_BETWEEN_MS)
	{
		From=To;
	}
	Burners Who={};
	for(const Fire& F: All)
	{
		const bool IsThen=(int32_t(To-F.LitAt)>=0)&&(int32_t(F.End-From)>0);
		if(IsThen&&(F.Owner<G.NumPlayers)&&IsBurnt(P,F.At.X,F.At.Y)&&CanBurn(G,Num,F.Owner,Rules))
		{
			Who[F.Owner]=true;
		}
	}
	return Who;
}
