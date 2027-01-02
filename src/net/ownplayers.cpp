#include "net/ownplayers.h"
#include <algorithm>
#include <cmath>
#include "core/keys.h"
#include "core/walk.h"

static const uint32_t DISAGREE_MS=1000; //The host does not say that he died
static const uint32_t SIGN_MS=500; //Without a player to tell of
static const size_t MOST_SAMPLES=3*MAX_SAMPLES; //Those that only wait for their answer too

static bool IsLiving(const Bomber& P)
{
	return P.InGame&&(P.Look!=LOOK_DEAD);
}

//What the keys change
static void CopyBody(Bomber& To,const Bomber& From)
{
	To.X=From.X;
	To.Y=From.Y;
	To.Look=From.Look;
	To.Sprite=From.Sprite;
	To.PictureAt=From.PictureAt;
	To.Does=From.Does;
	To.LastAxis=From.LastAxis;
	To.BombKeyAt=From.BombKeyAt;
	To.FakeKeyAt=From.FakeKeyAt;
	To.IsDetonatorHeld=From.IsDetonatorHeld;
}

static PixelPlace PlaceOf(const Bomber& P)
{
	return {uint16_t(lrintf(P.X)),uint16_t(lrintf(P.Y))};
}

//At the place that the host gets. False if nothing came of it
static bool PutDown(Game& Shown,int Num,PixelPlace At,Deed D)
{
	Bomber& P=Shown.Bombers[Num];
	const float X=P.X,Y=P.Y;
	const size_t NumEvents=Shown.Events.size();
	P.X=At.X;
	P.Y=At.Y;
	DoDeed(Shown,Num,D);
	P.X=X;
	P.Y=Y;
	return Shown.Events.size()>NumEvents;
}

static int Sign(int Value)
{
	return (Value>0)-(Value<0);
}

void OwnPlayers::FindNumbers(const Game& Shown,const Seats& S,uint8_t OwnId)
{
	Numbers.clear();
	KeySets.clear();
	int NumOwn=0;
	for(int p=0;p<Shown.NumPlayers;p++)
	{
		if(S.Ids[p]!=OwnId)
		{
			continue;
		}
		if(Shown.Bombers[p].Keys<FIRST_BOT_KEYS)
		{
			Numbers.push_back(p);
			KeySets.push_back(NumOwn);
		}
		NumOwn++;
	}
}

//In the picture: his bomb, and the bonus under him is gone. The detonator waits for the host
void OwnPlayers::Repeat(Game& Shown,const Seats& S,const Sample& Old) const
{
	const uint32_t Now=Shown.Now;
	Shown.Now=Old.SeenAt;
	for(size_t k=0;k<std::min(Numbers.size(),Old.Players.size());k++)
	{
		const OwnPlace& O=Old.Players[k];
		Bomber& P=Shown.Bombers[Numbers[k]];
		if(!IsLiving(P)||(O.Jump!=S.Jumps[Numbers[k]]))
		{
			continue;
		}
		P.X=O.At.X;
		P.Y=O.At.Y;
		if(O.Does!=Deed::Detonator)
		{
			DoDeed(Shown,Numbers[k],O.Does);
		}
		Tile& T=Shown.Tiles[TileOf(P.X)][TileOf(P.Y)];
		T.Bonus=T.Type==TILE_FLOOR?0:T.Bonus;
	}
	Shown.Now=Now;
}

void OwnPlayers::Enter(Game& Shown,const Seats& S,int k,uint32_t Clock)
{
	Player& Own=Players[k];
	Bomber& P=Shown.Bombers[Numbers[k]];
	const uint8_t Jump=S.Jumps[Numbers[k]];
	if(!Own.IsKnown||(Own.Round!=Shown.Round)) //As StartPlayer
	{
		Own.Body.Look=LOOK_RIGHT;
		Own.Body.Sprite=0;
		Own.Body.Does={};
	}
	if(!Own.IsKnown||(Own.Jump!=Jump))
	{
		Own.Body.X=P.X;
		Own.Body.Y=P.Y;
		Own.IsPut=true;
		Own.IsBurnt=false;
	}
	Own.IsKnown=true;
	Own.Jump=Jump;
	Own.Round=Shown.Round;
	Own.IsBurnt=Own.IsBurnt&&(Clock-Own.BurntAt<DISAGREE_MS);

	const bool IsDead=Own.IsBurnt||(P.Look==LOOK_DEAD);
	CopyBody(P,Own.Body);
	P.Look=IsDead?LOOK_DEAD:P.Look;
}

void OwnPlayers::Leave(const Game& Shown,int k)
{
	Bomber& Body=Players[k].Body;
	const uint8_t Look=Body.Look;
	CopyBody(Body,Shown.Bombers[Numbers[k]]);
	Body.Look=Body.Look==LOOK_DEAD?Look:Body.Look;
}

bool OwnPlayers::Burn(Game& Shown,int k,const FireLog& Fires,const GameRules& Rules,uint32_t Clock)
{
	Player& Own=Players[k];
	Bomber& P=Shown.Bombers[Numbers[k]];
	const uint32_t From=Own.IsPut?Shown.Now:CheckedTo;
	const Burners Who=Fires.Touching(Shown,Numbers[k],PlaceOf(P),From,Shown.Now,Rules);
	if(std::find(Who.begin(),Who.end(),true)==Who.end())
	{
		return false;
	}
	Own.IsBurnt=true;
	Own.BurntAt=Clock;
	P.Look=LOOK_DEAD;
	return true;
}

void OwnPlayers::AddSample(const Game& Shown,const std::vector<Deed>& Deeds,uint32_t Clock)
{
	Sample New={Shown.Now,{}};
	for(size_t k=0;k<Numbers.size();k++)
	{
		const Bomber& P=Shown.Bombers[Numbers[k]];
		const bool IsDead=P.Look==LOOK_DEAD;
		const struct Speed Way=IsDead?Speed{0,0}:SpeedOf(P);
		const uint8_t Look=IsDead?Players[k].Body.Look:P.Look;
		New.Players.push_back({PlaceOf(P),Players[k].Jump,{Look,int8_t(Sign(Way.X)),int8_t(Sign(Way.Y))},Deeds[k]});
		Players[k].IsPut=false;
	}
	Samples.push_back(New);
	if(Samples.size()>MOST_SAMPLES)
	{
		Samples.pop_front();
	}
	Last++;
	IsNew=true;
	CheckedTo=Shown.Now;
	SampledAt=Clock;
}

void OwnPlayers::Step(Game& Shown,const Seats& S,uint8_t OwnId,const StepInput& Held,const FireLog& Fires,const GameRules& Rules,uint32_t Clock,bool MayAct)
{
	FindNumbers(Shown,S,OwnId);
	for(const Sample& Old: Samples)
	{
		Repeat(Shown,S,Old);
	}
	SetPictures(Shown);

	std::vector<Deed> Deeds(Numbers.size(),Deed::None);
	bool IsDue=Clock-SampledAt>=SAMPLE_MS; //The host must know a deed and a burn now
	for(size_t k=0;k<Numbers.size();k++)
	{
		const int Num=Numbers[k];
		Bomber& P=Shown.Bombers[Num];
		Enter(Shown,S,k,Clock);
		if(!MayAct||!IsLiving(P))
		{
			continue;
		}
		if(Burn(Shown,k,Fires,Rules,Clock))
		{
			IsDue=true;
			continue;
		}
		ReadKeys(P,Held.Held[KeySets[k]],Clock);
		const Deed Wanted=ChooseDeed(Shown,Num);
		if((Wanted==Deed::Detonator)||PutDown(Shown,Num,PlaceOf(P),Wanted)) //A held key would soon fill all samples
		{
			Deeds[k]=Wanted;
			IsDue=true;
		}
	}
	if(MayAct&&IsDue&&!Numbers.empty()) //Before he walks: at this place he was looked at for fires
	{
		AddSample(Shown,Deeds,Clock);
	}

	const uint32_t V=Shown.Now;
	Shown.Now=Clock; //For the legs: V can stand still
	for(size_t k=0;k<Numbers.size();k++)
	{
		const Bomber& P=Shown.Bombers[Numbers[k]];
		if(MayAct)
		{
			const struct Speed Way=SpeedOf(P);
			MovePlayer(Shown,Numbers[k],Way.X,Way.Y);
		}
		Leave(Shown,k);
	}
	Shown.Now=V;
}

void OwnPlayers::Arrived(uint32_t Ack)
{
	LastArrived=std::max(LastArrived,std::min(Ack,Last));
}

void OwnPlayers::Answered(uint32_t Ack)
{
	const uint32_t NumLeft=Last-std::min(Ack,Last);
	while(Samples.size()>NumLeft)
	{
		Samples.pop_front();
	}
}

std::optional<MovesMessage> OwnPlayers::Message(uint32_t Clock)
{
	const uint32_t Num=std::min<size_t>(Last-LastArrived,Samples.size());
	if(!IsNew&&(Clock-SentAt<(Num==0?SIGN_MS:SAMPLE_MS)))
	{
		return std::nullopt;
	}
	IsNew=false;
	SentAt=Clock;
	return MovesMessage{Last-Num+1,uint8_t(Numbers.size()),{Samples.end()-Num,Samples.end()}};
}
