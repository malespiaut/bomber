#include "net/host.h"
#include <algorithm>
#include "core/match.h"
#include "core/rules.h"
#include "core/scores.h"
#include "core/text.h"

static const uint8_t HOST_ID=1;
static const int SECOND_MS=1000;
static const uint32_t CLOSE_MS=1000; //For LEAVING to arrive. Who did not get it notices the silence

//Another computer may not take a name that only this system allows. It gets the board anyway
static std::string CleanMap(const std::string& Map)
{
	const bool IsGood=IsPathPart(Map)&&(CleanText(Map,BMAX_PATH-1)==Map);
	return IsGood?Map:"";
}

Host::Host(Transport& Net,Game& G,const HostSetup& Setup): Net(Net),G(G),Name(CleanText(Setup.Name)),LastId(HOST_ID)
{
	SetRules(Setup.Options,Setup.Map);
	ClearBombs(G);
	G.NumPlayers=0;
	G.Scores.clear();
	AddPlayers(HOST_ID,CleanPlayers(Setup.Players));
}

void Host::SetRules(const GameOptions& Options,const std::string& Map)
{
	Rules={Options,CleanMap(Map)};
	LimitGameOptions(&Rules.Options); //Else nobody would take them
	SetTeamPlay();
	AskForRules();
}

void Host::AddPlayers(uint8_t Id,const std::vector<NewPlayer>& New)
{
	for(const NewPlayer& One: New)
	{
		const int p=G.NumPlayers++;
		G.Bombers[p]={};
		AddPlayer(G,p,One.Name.c_str(),RulesOf(Rules.Options));
		G.Bombers[p].InGame=true;
		G.Bombers[p].Look=LOOK_DEAD; //Until the next round
		G.Bombers[p].Team=One.Team;
		G.Bombers[p].Keys=p+(One.IsBot?FIRST_BOT_KEYS:0);
		Players.Ids[p]=Id;
		Players.Jumps[p]=0;
		Players.Roster++;
	}
	SetTeamPlay();
	HasNews=true;
}

//All scores before the first one leaves: two of a team count both for it
void Host::TakeOut(uint8_t Id)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(Players.Ids[p]==Id)
		{
			KeepLeaver(G,p,TEAM_MARKS,RulesOf(Rules.Options));
		}
	}
	for(int p=G.NumPlayers-1;p>=0;p--)
	{
		if(Players.Ids[p]==Id)
		{
			TakeOutPlayer(G,Players,p);
			Players.Roster++;
		}
	}
	SetTeamPlay();
	HasNews=true;
}

void Host::SetTeamPlay(void)
{
	const auto HasTeam=[](const Bomber& P) {return P.Team!=VOID_TEAM;};
	const bool IsTeamPlay=std::any_of(G.Bombers,G.Bombers+G.NumPlayers,HasTeam);
	if(IsTeamPlay==(Rules.Options.TEAMPLAY!=0))
	{
		return;
	}
	Rules.Options.TEAMPLAY=IsTeamPlay;
	AskForRules();
}

//They go out with the next match
void Host::AskForRules(void)
{
	HasNews=true;
	for(Peer& P: Peers)
	{
		P.HasRules=false;
	}
}

//Not one that just left: what is on the way could still name him
uint8_t Host::FreeId(void)
{
	const auto IsTaken=[&](uint8_t Id)
	{
		return (Id<=HOST_ID)||std::any_of(Peers.begin(),Peers.end(),[&](const Peer& P) {return P.Id==Id;});
	};
	do
	{
		LastId++;
	}
	while(IsTaken(LastId));
	return LastId;
}

Host::Peer* Host::Find(int Number)
{
	const auto Found=std::find_if(Peers.begin(),Peers.end(),[&](const Peer& P) {return P.Number==Number;});
	return Found==Peers.end()?nullptr:&*Found;
}

void Host::Send(const Peer& P,const Message& M)
{
	Net.Send(P.Number,Channel::Match,WriteMessage(M));
}

//After this, nothing of it is heard any more. At the end of the game, its players stay for the last scores
void Host::Drop(int Number)
{
	const Peer* const P=Find(Number);
	if(P==nullptr)
	{
		return;
	}
	const uint8_t Id=P->Id;
	Net.Leave(Number);
	Peers.erase(Peers.begin()+(P-Peers.data()));
	if((Id!=0)&&!IsClosing)
	{
		TakeOut(Id);
	}
}

void Host::Refuse(int Number,RefuseReason Reason)
{
	Net.Send(Number,Channel::Match,WriteMessage(RefusedMessage{Reason}));
	Drop(Number);
}

//Too much is not handled, far too much ends the connection
bool Host::IsFlood(Peer& P)
{
	if(Now-P.CountedSince>=SECOND_MS)
	{
		P.CountedSince=Now;
		P.NumMessages=0;
	}
	P.NumMessages++;
	if(P.NumMessages>=MAX_MESSAGE_RATE)
	{
		if(P.Now==Stage::Playing)
		{
			Send(P,LeavingMessage{LeaveReason::TooManyMessages});
		}
		Drop(P.Number);
		return true;
	}
	return P.NumMessages>HANDLED_MESSAGES;
}

bool Host::MayTake(const Peer& P,const Message& M) const
{
	int NumPlayers=0,NumHumans=0;
	for(int p=0;p<G.NumPlayers;p++)
	{
		const bool IsOwn=Players.Ids[p]==P.Id;
		NumPlayers+=IsOwn;
		NumHumans+=IsOwn&&(G.Bombers[p].Keys<FIRST_BOT_KEYS);
	}
	return MayCome(M,Side::Client,P.Now)&&IsForOwn(M,NumPlayers,NumHumans);
}

void Host::Receive(int Number,const std::string& Data)
{
	Peer* const P=Find(Number);
	if((P==nullptr)||IsFlood(*P))
	{
		return;
	}
	const std::optional<Message> M=ReadMessage(Data);
	if(!M||!MayTake(*P,*M))
	{
		return;
	}
	if(const auto* pHello=std::get_if<HelloMessage>(&*M))
	{
		Take(*P,*pHello);
	}
	else if(const auto* pJoin=std::get_if<JoinMessage>(&*M))
	{
		Take(*P,*pJoin);
	}
}

void Host::Take(Peer& P,const HelloMessage& M)
{
	if(M.Version!=PROTOCOL_VERSION)
	{
		Refuse(P.Number,RefuseReason::OtherVersion);
		return;
	}
	P.Now=Stage::Greeted;
}

void Host::Take(Peer& P,const JoinMessage& M)
{
	if(M.Kind!=JoinKind::Play)
	{
		Refuse(P.Number,M.Kind==JoinKind::Watch?RefuseReason::NoSpectators:RefuseReason::NotKnown);
		return;
	}
	if(G.NumPlayers+M.Players.size()>MAX_PLAYERS)
	{
		Refuse(P.Number,RefuseReason::Full);
		return;
	}
	P.Id=FreeId();
	P.Now=Stage::Playing;
	Send(P,WelcomeMessage{P.Id,HOST_ID,false,Name});
	AddPlayers(P.Id,M.Players);
}

//They take the place of others
void Host::DropStrangers(void)
{
	std::vector<int> Late;
	for(const Peer& P: Peers)
	{
		if((P.Now!=Stage::Playing)&&(Now-P.Since>=uint32_t(JOIN_MS)))
		{
			Late.push_back(P.Number);
		}
	}
	for(const int Number: Late)
	{
		Drop(Number);
	}
}

//The caller has started one, or the whole match again: that gives a new time
void Host::SeeNewRound(void)
{
	if((G.Round==ToldRound)&&(G.StartedAt==ToldStart))
	{
		return;
	}
	ToldRound=G.Round;
	ToldStart=G.StartedAt;
	HasNews=true;
	for(int p=0;p<G.NumPlayers;p++)
	{
		Players.Jumps[p]++;
	}
}

//All get the whole match, and the same bytes
void Host::TellNews(void)
{
	if(!HasNews)
	{
		return;
	}
	HasNews=false;
	const Game Nothing={};
	const Message Whole=ChangesMessage{++LastChange,G.Now,true,{},CompareGames(Nothing,{},G,Players)};
	for(Peer& P: Peers)
	{
		if(P.Now!=Stage::Playing)
		{
			continue;
		}
		if(!P.HasRules)
		{
			Send(P,Rules);
			P.HasRules=true;
		}
		Send(P,Whole);
	}
}

void Host::Step(uint32_t Clock)
{
	Now=Clock;
	SeeNewRound();
	for(const NetEvent& E: Net.Receive(0))
	{
		switch(E.What)
		{
		case NetEvent::Kind::Connected:
			if(IsClosing)
			{
				Net.Leave(E.Peer);
				break;
			}
			Peers.push_back({E.Peer,Now});
			break;
		case NetEvent::Kind::Received: Receive(E.Peer,E.Data); break;
		case NetEvent::Kind::Gone: Drop(E.Peer); break;
		}
	}
	DropStrangers();
	TellNews();
}

void Host::Close(void)
{
	if(IsClosing)
	{
		return;
	}
	IsClosing=true;
	ClosingSince=Now;
	for(size_t p=Peers.size();p-->0;)
	{
		if(Peers[p].Now==Stage::Playing)
		{
			Send(Peers[p],LeavingMessage{LeaveReason::HostLeaves});
			continue;
		}
		Drop(Peers[p].Number);
	}
}

bool Host::IsClosed(void) const
{
	return IsClosing&&(Peers.empty()||(Now-ClosingSince>=CLOSE_MS));
}
