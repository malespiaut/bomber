#include "netmatch.h"
#include <cstdio>
#include "lstrings.h"
#include "net/enettransport.h"

std::string EndText(const Client& C)
{
	char szText[BMAX_PATH];
	switch(C.End())
	{
	case EndReason::None: return "";
	case EndReason::NoAnswer: return LSZ_NOANSWER;
	case EndReason::OtherVersion:
		snprintf(szText,sizeof(szText),LSZ_OTHERVERSIONdd,C.HostVersion(),PROTOCOL_VERSION);
		return szText;
	case EndReason::Full: return LSZ_DP_FULL;
	case EndReason::NoSpectators: return LSZ_NOSPECTATORS;
	case EndReason::TooManySpectators: return LSZ_MANYSPECTATORS;
	case EndReason::NotKnown: return LSZ_LINELOST; //His line to the old host broke, not the game
	case EndReason::Refused: return LSZ_DP_CANTJOIN;
	case EndReason::HostLeft: return LSZ_HOSTLEFT;
	case EndReason::TooManyMessages: return LSZ_DP_EJECTED;
	case EndReason::LineLost: return LSZ_LINELOST;
	case EndReason::WrongMessage: return LSZ_WRONGMESSAGE;
	}
	return LSZ_DP_CANTJOIN;
}

std::string PortText(uint16_t Port)
{
	char szText[BMAX_PATH];
	snprintf(szText,sizeof(szText),LSZ_OTHERPORTd,Port);
	return Port==GAME_PORT?"":szText;
}

void Joining::Start(const std::string& Address,const std::vector<NewPlayer>& New)
{
	pClient.reset();
	pNet.reset();
	Players=New;
	IsTold=false;
	Wanted=ReadAddress(Address);
	Shown=Wanted?LSZ_LOOKSFOR:LSZ_BADADDRESS;
}

bool Joining::Prepare(void)
{
	if(!Wanted->Name.empty()&&!FindComputer(Wanted->Name,Wanted->At.Ip))
	{
		Shown=LSZ_NOCOMPUTER;
		return false;
	}
	OpenError Error;
	pNet=OpenEnet({0,0},Error);
	if(!pNet)
	{
		Shown=LSZ_NONETWORK;
		return false;
	}
	return true;
}

void Joining::Step(uint32_t Now)
{
	if(Wanted&&!IsTold)
	{
		IsTold=true;
		return;
	}
	if(Wanted&&!pNet)
	{
		if(!Prepare())
		{
			Wanted.reset();
		}
		return; //Now is from before the look. The host must not lose that time
	}
	if(Wanted)
	{
		pClient=std::make_unique<Client>(*pNet,Wanted->At,Players,Now);
		Wanted.reset();
		return;
	}
	if(!pClient||IsPlaying())
	{
		return;
	}
	pClient->Step(Now);
	if(pClient->End()!=EndReason::None)
	{
		Shown=EndText(*pClient);
	}
}
