#include "net/client.h"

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
	if(Now==Stage::Ended)
	{
		return;
	}
	Net.Leave(Host);
	Now=Stage::Ended;
	Reason=Why;
}

void Client::Leave(void)
{
	Finish(EndReason::None);
	Net.Receive(0); //It goes out now
}

//Each Take: false if this message may not come now, or can not be

bool Client::Take(const RefusedMessage& M)
{
	if(Now!=Stage::Joining)
	{
		return false;
	}
	OtherVersion=M.Version;
	Finish(ReasonOf(M));
	return true;
}

bool Client::Take(const WelcomeMessage& M)
{
	if(Now!=Stage::Joining)
	{
		return false;
	}
	OwnId=M.Id;
	Name=M.Game;
	Now=Stage::Welcomed;
	return true;
}

bool Client::Take(const RulesMessage& M)
{
	if(Now<Stage::Welcomed)
	{
		return false;
	}
	HostRules=M;
	if(Now==Stage::Welcomed)
	{
		Now=Stage::Ruled;
	}
	return true;
}

bool Client::Take(const ChangesMessage& M)
{
	const bool IsNext=(Now==Stage::Playing)&&(M.Number==LastChange+1);
	if((Now<Stage::Ruled)||(!M.IsWhole&&!IsNext)||!ApplyChanges(Known,KnownSeats,M))
	{
		return false;
	}
	LastChange=M.Number;
	Now=Stage::Playing;
	return true;
}

bool Client::Take(const LeavingMessage& M)
{
	if(Now<Stage::Welcomed)
	{
		return false;
	}
	Finish(M.Reason==LeaveReason::HostLeaves?EndReason::HostLeft:EndReason::TooManyMessages);
	return true;
}

template<class Other> bool Client::Take(const Other&)
{
	return true;
}

void Client::Receive(const std::string& Data)
{
	const std::optional<Message> M=ReadMessage(Data);
	if(!M||!std::visit([&](const auto& One) {return Take(One);},*M))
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
		if(Now==Stage::Ended)
		{
			continue;
		}
		switch(E.What)
		{
		case NetEvent::Kind::Connected:
			Now=Stage::Joining;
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
