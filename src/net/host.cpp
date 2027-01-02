#include "net/host.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/match.h"
#include "core/rules.h"
#include "core/scores.h"
#include "core/text.h"
#include "core/walk.h"

static const uint8_t HOST_ID=1;
static const int SECOND_MS=1000;
static const int MOST_DELAY_MS=UINT16_MAX;
static const uint32_t CLOSE_MS=1000; //For LEAVING to arrive. Who did not get it notices the silence

//Another computer may not take a name that only this system allows. It gets the board anyway
static std::string CleanMap(const std::string& Map)
{
	const bool IsGood=IsPathPart(Map)&&(CleanText(Map,BMAX_PATH-1)==Map);
	return IsGood?Map:"";
}

Host::Host(Transport& Net,Game& G,const HostSetup& Setup): Net(Net),G(G),Name(CleanText(Setup.Name)),Skin(Setup.Skin),LastId(HOST_ID)
{
	ClearBombs(G);
	G.NumPlayers=0;
	G.Scores.clear();
	SetRules(Setup.Options,Setup.Map);
	AddPlayers(HOST_ID,CleanPlayers(Setup.Players));
}

void Host::SetRules(const GameOptions& Options,const std::string& Map)
{
	RulesMessage New={Options,CleanMap(Map)};
	LimitGameOptions(&New.Options); //Else nobody would take them
	const auto HasTeam=[](const Bomber& P) {return P.Team!=VOID_TEAM;};
	New.Options.TEAMPLAY=std::any_of(G.Bombers,G.Bombers+G.NumPlayers,HasTeam);
	if(WriteMessage(New)==WriteMessage(Rules))
	{
		return;
	}
	Rules=New;
	for(Peer& P: Peers)
	{
		P.HasRules=false;
	}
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
		Remote.Enter(G,p);
	}
	SetTeamPlay();
}

//All scores before the first one leaves: two of a team count both for it. What changed before goes out before
void Host::TakeOut(uint8_t Id)
{
	TellChanges();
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
			Tell({0,0,false,{},{PlayerLeftRecord{uint8_t(p)}}});
			TakeOutPlayer(G,Players,p);
			Remote.Leave(p);
			Players.Roster++;
		}
	}
	SetTeamPlay();
}

void Host::SetTeamPlay(void)
{
	SetRules(Rules.Options,Rules.Map);
}

bool Host::IsRemote(int Player) const
{
	return (Player<G.NumPlayers)&&(Players.Ids[Player]!=HOST_ID)&&(G.Bombers[Player].Keys<FIRST_BOT_KEYS);
}

uint8_t Host::Id(void) const
{
	return HOST_ID;
}

std::vector<int> Host::PlayersOf(uint8_t Id) const
{
	std::vector<int> Found;
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(Players.Ids[p]==Id)
		{
			Found.push_back(p);
		}
	}
	return Found;
}

std::vector<int> Host::HumansOf(const Peer& P) const
{
	std::vector<int> Humans=PlayersOf(P.Id);
	Humans.erase(std::remove_if(Humans.begin(),Humans.end(),[&](int p) {return !IsRemote(p);}),Humans.end());
	return Humans;
}

int Host::DelayOf(int Player) const
{
	const auto Found=std::find_if(Peers.begin(),Peers.end(),[&](const Peer& P) {return P.Id==Players.Ids[Player];});
	return Found==Peers.end()?0:std::clamp(Net.DelayOf(Found->Number),0,MOST_DELAY_MS);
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
	return MayCome(M,Side::Client,P.Now)&&IsForOwn(M,PlayersOf(P.Id).size(),HumansOf(P).size());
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
	else if(const auto* pMoves=std::get_if<MovesMessage>(&*M))
	{
		Take(*P,*pMoves);
	}
	else if(const auto* pChat=std::get_if<ChatMessage>(&*M))
	{
		if(P->Chat.Take(Now))
		{
			PassOn(P->Id,*pChat);
		}
	}
	else if(const auto* pGet=std::get_if<GetBlockMessage>(&*M))
	{
		P->Skin.Take(*pGet,Skin);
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
	P.SeenAt=G.Now;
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

void Host::Take(Peer& P,const MovesMessage& M)
{
	if(M.First>P.Handled+1)
	{
		return; //Some are missing
	}
	const size_t NumOld=P.Handled+1-M.First; //Sent again
	for(const Sample& One: M.Samples)
	{
		const bool IsNew=size_t(&One-M.Samples.data())>=NumOld;
		if(IsNew&&((int32_t(G.Now-One.SeenAt)<0)||(int32_t(One.SeenAt-P.SeenAt)<0)))
		{
			return; //Nobody sees what is to come
		}
	}
	const GameRules Rules=RulesForAll();
	for(size_t s=NumOld;s<M.Samples.size();s++)
	{
		TakeSample(P,M.Samples[s],Rules);
		P.Handled++;
		P.SeenAt=M.Samples[s].SeenAt;
	}
}

//To each program with a player for whom it is, but not back to the one that wrote it
void Host::PassOn(uint8_t Id,const ChatMessage& M)
{
	const int From=PlayersOf(Id)[M.From];
	const uint8_t Team=G.Bombers[From].Team;
	if(((M.To==ChatTo::Team)&&(Team==VOID_TEAM))
		||((M.To==ChatTo::Player)&&((M.Roster!=Players.Roster)||(M.Player>=G.NumPlayers))))
	{
		return;
	}
	const auto IsFor=[&](uint8_t Other)
	{
		const std::vector<int> All=PlayersOf(Other);
		return (Other!=Id)&&((M.To==ChatTo::All)||std::any_of(All.begin(),All.end(),[&](int p)
		{
			return M.To==ChatTo::Team?G.Bombers[p].Team==Team:p==M.Player;
		}));
	};

	TellChanges(); //They must know the one who wrote it
	const SaidMessage Said={uint8_t(From),M.To,M.Text};
	for(const Peer& P: Peers)
	{
		if(P.HasMatch&&IsFor(P.Id))
		{
			Send(P,Said);
		}
	}
	if(IsFor(HOST_ID))
	{
		Heard.push_back(HeardOf(G,Said));
	}
}

void Host::Say(const ChatMessage& M)
{
	if(!IsClosing&&(M.From<PlayersOf(HOST_ID).size()))
	{
		PassOn(HOST_ID,M);
	}
}

std::vector<HeardText> Host::TakeHeard(void)
{
	return std::exchange(Heard,{});
}

void Host::TakeSample(const Peer& P,const Sample& One,const GameRules& Rules)
{
	const std::vector<int> Humans=HumansOf(P);
	for(size_t k=0;k<Humans.size();k++)
	{
		Remote.Take(G,Players,Humans[k],One.Players[k],One.SeenAt,Fires,Rules);
		SeeEvents();
	}
}

GameRules Host::RulesForAll(void) const
{
	GameRules R=RulesOf(Rules.Options);
	R.DecidesForAll=true;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		R.IsRemote[p]=IsRemote(p);
	}
	return R;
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
	for(int p=0;p<G.NumPlayers;p++)
	{
		Players.Jumps[p]++;
		Remote.Put(G,p);
	}
}

//After each rule: a player who was put elsewhere must not use his old samples
void Host::SeeEvents(void)
{
	for(;NumSeen<G.Events.size();NumSeen++)
	{
		const Event& E=G.Events[NumSeen];
		if(E.Type==EventType::Teleported)
		{
			Players.Jumps[E.Other]++;
			Remote.Put(G,E.Other);
		}
		const std::optional<MatchEvent> M=MessageOf(E);
		if(M&&(NewEvents.size()<MAX_MATCH_EVENTS))
		{
			NewEvents.push_back(*M);
		}
	}
}

void Host::Play(const StepInput& Keys)
{
	if((G.NumPlayers==0)||IsClosing)
	{
		return;
	}
	const GameRules R=RulesForAll();
	G.StepSeconds=LimitStep(G.StepSeconds);
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(R.IsRemote[p])
		{
			Remote.StepBefore(G,p,Fires,R);
		}
	}
	StepMatch(G,Keys,R);
	for(int p=0;p<G.NumPlayers;p++)
	{
		if(R.IsRemote[p])
		{
			Remote.StepAfter(G,p,R);
		}
	}
	SeeEvents();
}

//The same bytes for all who have the match. This program writes it down as they do
void Host::Tell(ChangesMessage M)
{
	M.Number=++LastChange;
	M.Time=G.Now;
	const std::string Data=WriteMessage(M);
	for(Peer& P: Peers)
	{
		if(!P.HasMatch)
		{
			continue;
		}
		if(!P.HasRules)
		{
			Send(P,Rules);
			P.HasRules=true;
		}
		Net.Send(P.Number,Channel::Match,Data);
	}
	ApplyChanges(Known,KnownSeats,M);
	Fires.Take(M);
}

void Host::TellChanges(void)
{
	const std::vector<Record> Changes=CompareGames(Known,KnownSeats,G,Players);
	const auto NeedsRules=[](const Peer& P) {return P.HasMatch&&!P.HasRules;};
	if(!Changes.empty()||!NewEvents.empty()||std::any_of(Peers.begin(),Peers.end(),NeedsRules))
	{
		Tell({0,0,false,std::exchange(NewEvents,{}),Changes});
	}
}

//The whole match, as all others have it now
void Host::TellNewcomers(void)
{
	for(Peer& P: Peers)
	{
		if((P.Now!=Stage::Playing)||P.HasMatch)
		{
			continue;
		}
		const Game Nothing={};
		Send(P,Rules);
		Send(P,ChangesMessage{LastChange,G.Now,true,{},CompareGames(Nothing,{},Known,KnownSeats)});
		if(ReadMessage(WriteMessage(Skin.Offer))) //Else its name is not one for all systems
		{
			Send(P,Skin.Offer);
		}
		P.HasRules=P.HasMatch=true;
	}
}

void Host::TellPlaces(void)
{
	if(Now-PlacesAt<PLACES_MS)
	{
		return;
	}
	PlacesAt=Now-PlacesAt<2*PLACES_MS?PlacesAt+PLACES_MS:Now; //As often with long steps
	PlacesMessage M={G.Now,LastChange,Players.Roster,0,{}};
	const auto Way=[](int Speed) {return int8_t((Speed>0)-(Speed<0));};
	for(int p=0;p<G.NumPlayers;p++)
	{
		const Bomber& P=G.Bombers[p];
		const bool IsDead=P.Look==LOOK_DEAD;
		const struct Speed Goes=IsDead?Speed{0,0}:IsRemote(p)?Speed{P.DX,P.DY}:SpeedOf(P);
		const PixelPlace At={uint16_t(lrintf(P.X)),uint16_t(lrintf(P.Y))};
		M.Players.push_back({At,{IsDead?LOOK_RIGHT:P.Look,Way(Goes.X),Way(Goes.Y)},uint16_t(DelayOf(p))});
	}
	for(const Peer& P: Peers)
	{
		if(P.HasMatch)
		{
			M.Ack=P.Handled;
			Net.Send(P.Number,Channel::Places,WriteMessage(M));
		}
	}
}

void Host::SendSkin(void)
{
	for(Peer& P: Peers)
	{
		for(const BlockMessage& M: P.Skin.Send(Skin,Now))
		{
			Net.Send(P.Number,Channel::Skins,WriteMessage(M));
		}
	}
}

void Host::ReceiveAll(void)
{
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
		case NetEvent::Kind::Received:
			if(!IsClosing) //The match is over, and the others know it already
			{
				Receive(E.Peer,E.Data);
			}
			break;
		case NetEvent::Kind::Gone: Drop(E.Peer); break;
		}
	}
}

void Host::Step(uint32_t Clock,const StepInput& Keys)
{
	Now=Clock;
	NumSeen=G.Events.size();
	SeeNewRound();
	ReceiveAll();
	DropStrangers();
	Play(Keys);
	TellChanges();
	TellNewcomers();
	TellPlaces();
	SendSkin();
}

void Host::Close(void)
{
	if(IsClosing)
	{
		return;
	}
	SeeNewRound();
	TellChanges(); //The caller may have started a round since the last step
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
