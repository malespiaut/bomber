#include "net/client.h"
#include <algorithm>
#include <utility>
#include "core/bomb.h"
#include "core/rules.h"
#include "core/walk.h"

static const int32_t FAR_BEHIND_MS=50; //Then V runs at double speed
static const int32_t MOST_BEHIND_MS=500;
static const uint32_t SILENT_MS=1000; //Of the host
static const size_t MOST_PLACES=64; //Two seconds
static const size_t MOST_HEARD=32; //Texts that the game has not taken yet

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

bool Client::TakeChanges(const ChangesMessage& M,size_t Bytes)
{
	const Waiting New={NewRules,M,Bytes};
	if(M.IsWhole)
	{
		Queue.clear();
		QueueBytes=0;
		Places.clear();
		Newest=V=M.Time;
	}
	else if((Now!=Stage::Playing)||(M.Number!=LastChange+1)||(int32_t(M.Time-LastTime)<0))
	{
		return false;
	}
	LastChange=M.Number;
	LastTime=M.Time;
	NewRules.reset();
	if(M.IsWhole)
	{
		if(!Apply(New))
		{
			return false;
		}
		Now=Stage::Playing;
		return true;
	}
	Newest=int32_t(M.Time-Newest)>0?M.Time:Newest;
	QueueBytes+=Bytes;
	Queue.push_back(New);
	return QueueBytes<=MAX_WAITING;
}

void Client::TakePlaces(const PlacesMessage& M)
{
	if(Now!=Stage::Playing) //It was faster than the match
	{
		return;
	}
	Own.Arrived(M.Ack);
	Places.push_back(M);
	if(Places.size()>MOST_PLACES)
	{
		Places.pop_front();
	}
}

//Not before the changes that came before it: the numbers of the players could be others
bool Client::TakeSaid(const SaidMessage& M,size_t Bytes)
{
	if(Queue.empty())
	{
		return Hear(M);
	}
	Queue.back().Said.push_back(M);
	Queue.back().Bytes+=Bytes;
	QueueBytes+=Bytes;
	return QueueBytes<=MAX_WAITING;
}

//A skin is no part of the match: what is wrong only ends the transfer
static bool IsSkinPart(const std::string& Data)
{
	static const char OFFER=WriteMessage(SkinMessage{})[0],BLOCK=WriteMessage(BlockMessage{})[0];
	return !Data.empty()&&((Data[0]==OFFER)||(Data[0]==BLOCK));
}

void Client::TakeSkinPart(const std::optional<Message>& M)
{
	const auto* const pOffer=M?std::get_if<SkinMessage>(&*M):nullptr;
	const auto* const pBlock=M?std::get_if<BlockMessage>(&*M):nullptr;
	if((pOffer!=nullptr)&&!HostSkin)
	{
		HostSkin=*pOffer;
		return;
	}
	if((pBlock==nullptr)||!NewSkin||!NewSkin->Take(*pBlock,Clock))
	{
		NewSkin.reset();
	}
}

void Client::GetSkin(void)
{
	if(HostSkin&&!HostSkin->Files.empty())
	{
		NewSkin.emplace(*HostSkin,Clock);
	}
}

void Client::AskForSkin(void)
{
	if(!NewSkin)
	{
		return;
	}
	const std::optional<GetBlockMessage> Get=NewSkin->Ask(Clock);
	if(Get)
	{
		Net.Send(Host,Channel::Skins,WriteMessage(*Get));
	}
	if(!NewSkin->IsComplete()&&NewSkin->IsLost(Clock))
	{
		NewSkin.reset();
	}
}

std::optional<SkinData> Client::TakeSkin(void)
{
	if(!NewSkin||!NewSkin->IsComplete())
	{
		return std::nullopt;
	}
	SkinData Skin=std::move(NewSkin->Skin);
	NewSkin.reset();
	return Skin;
}

bool Client::Hear(const SaidMessage& M)
{
	if((M.From>=Known.NumPlayers)&&(M.From!=NOBODY_THERE))
	{
		return false;
	}
	if(Heard.size()<MOST_HEARD)
	{
		Heard.push_back(HeardOf(Known,M));
	}
	return true;
}

void Client::Say(const ChatMessage& M)
{
	if(IsPlaying())
	{
		Net.Send(Host,Channel::Match,WriteMessage(M));
	}
}

std::vector<HeardText> Client::TakeHeard(void)
{
	return std::exchange(Heard,{});
}

bool Client::Apply(const Waiting& W)
{
	if(!ApplyChanges(Known,KnownSeats,W.Changes))
	{
		return false;
	}
	HostRules=W.Rules.value_or(HostRules);
	Fires.Take(W.Changes);
	Applied=W.Changes.Number;
	Events.insert(Events.end(),W.Changes.Events.begin(),W.Changes.Events.end());
	return std::all_of(W.Said.begin(),W.Said.end(),[&](const SaidMessage& M) {return Hear(M);});
}

bool Client::IsOwn(int Player) const
{
	return (KnownSeats.Ids[Player]==OwnId)&&(Known.Bombers[Player].Keys<FIRST_BOT_KEYS);
}

void Client::UsePlaces(const PlacesMessage& M)
{
	Own.Answered(M.Ack);
	if((M.LastChange!=Applied)||(M.Roster!=KnownSeats.Roster)||(M.Players.size()!=size_t(Known.NumPlayers)))
	{
		return;
	}
	PlacesAt=Clock;
	for(int p=0;p<Known.NumPlayers;p++)
	{
		const PlayerPlace& New=M.Players[p];
		Bomber& P=Known.Bombers[p];
		Delays[p]=New.DelayMs;
		if(IsOwn(p))
		{
			continue;
		}
		P.X=New.At.X;
		P.Y=New.At.Y;
		P.Look=P.Look==LOOK_DEAD?P.Look:New.Goes.Look;
		P.DX=New.Goes.X*WALK_SPEED;
		P.DY=New.Goes.Y*WALK_SPEED;
	}
}

//Those that the host sent before this change
void Client::UsePlacesBefore(uint32_t Change)
{
	while(!Places.empty()&&(int32_t(V-Places.front().Time)>=0)&&(Places.front().LastChange<Change))
	{
		UsePlaces(Places.front());
		Places.pop_front();
	}
}

void Client::MoveTime(uint32_t Ms)
{
	for(const PlacesMessage& M: Places)
	{
		if((M.LastChange<=LastChange)&&(int32_t(M.Time-Newest)>0))
		{
			Newest=M.Time;
		}
	}
	if(int32_t(Newest-V)>MOST_BEHIND_MS)
	{
		V=Newest-MOST_BEHIND_MS;
	}
	const uint32_t Behind=Newest-V;
	V+=std::min(Behind,int32_t(Behind)>FAR_BEHIND_MS?2*Ms:Ms);
}

//False if a change can not be
bool Client::FollowTime(void)
{
	while(!Queue.empty()&&(int32_t(V-Queue.front().Changes.Time)>=0))
	{
		UsePlacesBefore(Queue.front().Changes.Number);
		if(!Apply(Queue.front()))
		{
			return false;
		}
		QueueBytes-=Queue.front().Bytes;
		Queue.pop_front();
	}
	UsePlacesBefore(Applied+1);
	return true;
}

void Client::WalkOthers(float Seconds)
{
	Known.Now=V;
	Known.StepSeconds=Seconds;
	for(int p=0;p<Known.NumPlayers;p++)
	{
		if(IsOwn(p))
		{
			continue;
		}
		if(Clock-PlacesAt>GUESS_MS)
		{
			Known.Bombers[p].DX=Known.Bombers[p].DY=0;
		}
		GuessWalk(Known,p);
	}
}

//For the eyes and the ears of this player. What his own deeds made in the picture is not heard yet
void Client::ShowEvents(void)
{
	Shown.Events.clear();
	for(const MatchEvent& E: Events)
	{
		const std::optional<Event> Heard=EventOf(E);
		if(Heard)
		{
			Shown.Events.push_back(*Heard);
		}
	}
	Events.clear();
	if((Known.SecondsLeft>0)&&!Known.IsSudden)
	{
		Shown.Events.push_back({EventType::CountdownSeen,-1,0,0,Known.SecondsLeft,-1});
	}
}

void Client::Play(float Seconds,const StepInput& Held,uint32_t Ms)
{
	MoveTime(Ms);
	if(!FollowTime())
	{
		Finish(EndReason::WrongMessage);
		return;
	}
	Seconds=LimitStep(Seconds);
	WalkOthers(Seconds);
	MayAct=!Own.IsFull()&&(Clock-HeardAt<=SILENT_MS);
	Shown=Known;
	Own.Step(Shown,KnownSeats,OwnId,Held,Fires,RulesOf(HostRules.Options),Clock,MayAct);
	ShowEvents();
	const std::optional<MovesMessage> Moves=Own.Message(Clock);
	if(Moves)
	{
		Net.Send(Host,Channel::Places,WriteMessage(*Moves));
	}
}

//What V has not reached yet counts too: then all have the same last scores
bool Client::TakeEnd(EndReason Why)
{
	V=int32_t(LastTime-V)>0?LastTime:V;
	if(!FollowTime())
	{
		return false;
	}
	Known.Now=V;
	Shown=Known;
	SetPictures(Shown);
	ShowEvents();
	Finish(Why);
	return true;
}

//False if it can not be
bool Client::Take(const Message& M,size_t Bytes)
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
		NewRules=*pRules;
		Now=std::max(Now,Stage::Ruled);
	}
	else if(const auto* pChanges=std::get_if<ChangesMessage>(&M))
	{
		return TakeChanges(*pChanges,Bytes);
	}
	else if(const auto* pPlaces=std::get_if<PlacesMessage>(&M))
	{
		TakePlaces(*pPlaces);
	}
	else if(const auto* pSaid=std::get_if<SaidMessage>(&M))
	{
		return TakeSaid(*pSaid,Bytes);
	}
	else if(const auto* pLeaving=std::get_if<LeavingMessage>(&M))
	{
		return TakeEnd(pLeaving->Reason==LeaveReason::HostLeaves?EndReason::HostLeft:EndReason::TooManyMessages);
	}
	return true;
}

void Client::Receive(const std::string& Data)
{
	const std::optional<Message> M=ReadMessage(Data);
	const bool MayBe=M&&MayCome(*M,Side::Host,Now);
	if(IsSkinPart(Data))
	{
		TakeSkinPart(MayBe?M:std::nullopt);
		return;
	}
	if(!MayBe||!Take(*M,Data.size()))
	{
		Finish(EndReason::WrongMessage);
	}
}

void Client::Step(uint32_t NewClock,float Seconds,const StepInput& Held)
{
	const uint32_t Ms=NewClock-Clock;
	const bool WasPlaying=IsPlaying();
	Clock=NewClock;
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
		case NetEvent::Kind::Received:
			HeardAt=Clock;
			Receive(E.Data);
			break;
		case NetEvent::Kind::Gone: Finish(IsPlaying()?EndReason::LineLost:EndReason::NoAnswer); break;
		}
	}
	if(!IsPlaying()&&(Clock-StartedAt>=uint32_t(ANSWER_MS)))
	{
		Finish(EndReason::NoAnswer);
	}
	if(IsPlaying())
	{
		Play(Seconds,Held,WasPlaying?Ms:0);
		AskForSkin();
	}
}
