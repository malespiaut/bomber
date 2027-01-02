#include "net/client.h"
#include <algorithm>

static EndReason ReasonOf(const RefusedMessage& M)
{
	switch(M.Reason)
	{
	case RefuseReason::OtherVersion: return EndReason::OtherVersion;
	case RefuseReason::Full: return EndReason::Full;
	case RefuseReason::NoSpectators: return EndReason::NoSpectators;
	case RefuseReason::TooManySpectators: return EndReason::TooManySpectators;
	case RefuseReason::NotKnown: return EndReason::NotKnown;
	}
	return EndReason::Refused;
}

Client::Client(Transport& Net,Address HostAt,const std::vector<NewPlayer>& Players,uint32_t Now):
	Net(Net),Host(Net.Connect(HostAt)),Join{JoinKind::Play,CleanPlayers(Players)},StartedAt(Now)
{
}

void Client::Finish(EndReason Why)
{
	if(IsOver)
	{
		return;
	}
	Net.Leave(Host);
	IsOver=true;
	Reason=Why;
}

void Client::Leave(void)
{
	Finish(EndReason::None);
	Net.Receive(0); //It goes out now
}

bool Client::TakeChanges(const ChangesMessage& M)
{
	const bool IsNext=(Now==Stage::Playing)&&(M.Number==LastChange+1);
	if((!M.IsWhole&&!IsNext)||!ApplyChanges(Known,KnownSeats,M))
	{
		return false;
	}
	LastChange=M.Number;
	Now=Stage::Playing;
	return true;
}

//False if it can not be
bool Client::Take(const Message& M)
{
	if(const auto* pRefused=std::get_if<RefusedMessage>(&M))
	{
		OtherVersion=pRefused->Version;
		Finish(ReasonOf(*pRefused));
	}
	else if(const auto* pWelcome=std::get_if<WelcomeMessage>(&M))
	{
		OwnId=pWelcome->Id;
		Name=pWelcome->Game;
		Now=Stage::Welcomed;
	}
	else if(const auto* pRules=std::get_if<RulesMessage>(&M))
	{
		HostRules=*pRules;
		Now=std::max(Now,Stage::Ruled);
	}
	else if(const auto* pChanges=std::get_if<ChangesMessage>(&M))
	{
		return TakeChanges(*pChanges);
	}
	else if(const auto* pLeaving=std::get_if<LeavingMessage>(&M))
	{
		Finish(pLeaving->Reason==LeaveReason::HostLeaves?EndReason::HostLeft:EndReason::TooManyMessages);
	}
	return true;
}

void Client::Receive(const std::string& Data)
{
	const std::optional<Message> M=ReadMessage(Data);
	if(!M||!MayCome(*M,Side::Host,Now)||!Take(*M))
	{
		Finish(EndReason::WrongMessage);
	}
}

void Client::Step(uint32_t Clock)
{
	for(const NetEvent& E: Net.Receive(0))
	{
		if(E.Peer!=Host)
		{
			Net.Leave(E.Peer); //This is no host
			continue;
		}
		if(IsOver)
		{
			continue;
		}
		switch(E.What)
		{
		case NetEvent::Kind::Connected:
			Now=Stage::Greeted;
			Net.Send(Host,Channel::Match,WriteMessage(HelloMessage{}));
			Net.Send(Host,Channel::Match,WriteMessage(Join));
			break;
		case NetEvent::Kind::Received: Receive(E.Data); break;
		case NetEvent::Kind::Gone: Finish(IsPlaying()?EndReason::LineLost:EndReason::NoAnswer); break;
		}
	}
	if(!IsPlaying()&&(Clock-StartedAt>=uint32_t(ANSWER_MS)))
	{
		Finish(EndReason::NoAnswer);
	}
}
