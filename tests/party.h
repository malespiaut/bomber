//Players who really play over a network in memory: each program has steps of its own, and bots press the keys
#ifndef _PARTY_H_
#define _PARTY_H_
#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include "core/bot.h"
#include "world.h"

//Plays like a bot, but only by what the picture of his program shows, and only with keys
class Hands
{
public:
	explicit Hands(uint32_t Seed) {Dice.State=Seed;}

	Actions Press(const Game& Seen,int Num,const GameRules& Rules)
	{
		Copy=Seen;
		std::swap(Copy.Bots[Num],Memory);
		Copy.Dice=Dice;
		Copy.BotMovedAt=MovedAt;
		MoveBot(Copy,Num,Rules);
		std::swap(Copy.Bots[Num],Memory);
		Dice=Copy.Dice;
		MovedAt=Copy.BotMovedAt;
		return Copy.Bombers[Num].Does;
	}

private:
	Game Copy={};
	BotMemory Memory={};
	Random Dice;
	uint32_t MovedAt=0;
};

struct Party: World
{
	std::mt19937 Chance;
	std::vector<Hands> All; //The host's own player, then the first one of each client
	std::vector<uint32_t> NextAt;
	std::vector<uint32_t> SteppedAt;
	int ShortestStep=5;
	int LongestStep=20;
	bool ArePlaying=true; //Else each one holds Keys
	Actions Keys[MAX_PLAYERS]={}; //By program. The second player of a client has those of the next one
	bool IsFrozen=false; //The time of the match

	//What the host had, by the time of its match. Of some steps only: it takes long
	std::vector<uint32_t> StepTimes;
	std::map<uint32_t,std::string> Texts;
	int NumCompared=0;
	int NumWrong=0;

	//How it feels, of all clients together
	uint32_t PlayedMs=0;
	uint32_t WaitedMs=0; //Standing still, as the line is too bad
	uint32_t MostWaitedMs=0; //In one go
	uint64_t BehindMs=0; //The picture, in each of PlayedMs
	int NumPutBack=0; //The host did not believe a place
	int NumDeaths=0; //Without walls
	int NumLateDeaths=0; //He did not see himself burn
	int NumUndone=0; //He saw himself burn, and the host did not
	int NumWrongStarts=0; //In the first picture of a round
	struct Before
	{
		bool WasDead=true;
		bool WasDeadForHost=true;
		uint8_t Jump=0;
		uint32_t Round=0;
		uint32_t WaitedMs=0;
	};
	std::vector<Before> Last;

	Party(const std::vector<NewPlayer>& Own,uint32_t Seed): World(Own,Seed),Chance(Seed) {}

	StepInput KeysOf(size_t Program,const Game& Seen,const Seats* S,uint8_t Id)
	{
		StepInput In={};
		const auto IsHuman=[&](int p) {return ((S==nullptr)||(S->Ids[p]==Id))&&(Seen.Bombers[p].Keys<FIRST_BOT_KEYS);};
		int p=0;
		while((p<Seen.NumPlayers)&&!IsHuman(p))
		{
			p++;
		}
		if((p<Seen.NumPlayers)&&(Seen.Bombers[p].Look!=LOOK_DEAD))
		{
			In.Held[S==nullptr?p:0]=ArePlaying?All[Program].Press(Seen,p,RulesOf(H->Options())):Keys[Program];
			for(int k=1;(S!=nullptr)&&!ArePlaying&&(Program+k<MAX_PLAYERS);k++)
			{
				In.Held[k]=Keys[Program+k];
			}
		}
		return In;
	}

	void StepHost(uint32_t Ms)
	{
		const StepInput In=KeysOf(0,G,nullptr,0);
		G.Now+=IsFrozen?0:Ms;
		G.StepSeconds=Ms/1000.0f;
		H->Step(Net.Now,In);
		if(!IsFrozen)
		{
			StepTimes.push_back(G.Now);
			if(StepTimes.size()%11==0)
			{
				Texts[G.Now]=TextOf(G);
			}
		}
		if(TakeRoundOver(G))
		{
			NumRounds++;
			NewRound(G,H->Options());
		}
	}

	//A client has what the host had at the time that it shows
	void Compare(const Client& C)
	{
		const auto After=std::upper_bound(StepTimes.begin(),StepTimes.end(),C.Picture().Now);
		const auto Text=After==StepTimes.begin()?Texts.end():Texts.find(After[-1]);
		if(!C.IsPlaying()||IsFrozen||(Text==Texts.end()))
		{
			return;
		}
		NumCompared++;
		NumWrong+=Text->second!=TextOf(C.Match());
	}

	void Feel(const Client& C,Before& B,uint32_t Ms)
	{
		const Game& Seen=C.Picture();
		const int Own=std::find(C.Players().Ids,C.Players().Ids+MAX_PLAYERS-1,C.Id())-C.Players().Ids;
		const uint8_t Jump=C.Players().Jumps[Own];
		const auto IsJump=[](const Event& E) {return E.Type==EventType::TeleportHeard;};
		const bool IsExpected=(Seen.Round!=B.Round)||std::any_of(Seen.Events.begin(),Seen.Events.end(),IsJump);
		NumPutBack+=(Jump!=B.Jump)&&!IsExpected;
		const bool IsDead=Seen.Bombers[Own].Look==LOOK_DEAD;
		const bool IsDeadForHost=C.Match().Bombers[Own].Look==LOOK_DEAD;
		const bool IsNewDeath=IsDeadForHost&&!B.WasDeadForHost&&!Seen.IsSudden;
		NumDeaths+=IsNewDeath;
		NumLateDeaths+=IsNewDeath&&!B.WasDead;
		NumUndone+=(Seen.Round==B.Round)&&B.WasDead&&!B.WasDeadForHost&&!IsDead;
		B.WasDead=IsDead;
		B.WasDeadForHost=IsDeadForHost;
		for(int p=0;(B.Round!=0)&&(Seen.Round!=B.Round)&&(p<Seen.NumPlayers);p++)
		{
			const uint8_t* const pStart=&H->Options().StartPos[2*p];
			const float Way=fabsf(Seen.Bombers[p].X-(pStart[0]*32+16))+fabsf(Seen.Bombers[p].Y-(pStart[1]*32+16));
			NumWrongStarts+=(Seen.Bombers[p].Look==LOOK_DEAD)||(Way>8+0.3f*(Seen.Now-Seen.StartedAt)); //He walks already
		}
		B.Jump=Jump;
		B.Round=Seen.Round;
		PlayedMs+=Ms;
		BehindMs+=uint64_t(G.Now-Seen.Now)*Ms;
		B.WaitedMs=C.IsWaiting()?B.WaitedMs+Ms:0;
		WaitedMs+=C.IsWaiting()?Ms:0;
		MostWaitedMs=std::max(MostWaitedMs,B.WaitedMs);
	}

	void StepClient(size_t c,uint32_t Ms)
	{
		Client& C=*Clients[c]->C;
		const StepInput In=KeysOf(c+1,C.Picture(),&C.Players(),C.Id());
		C.Step(Net.Now,Ms/1000.0f,In);
		Compare(C);
		if(C.IsPlaying()&&!IsFrozen)
		{
			Feel(C,Last[c],Ms);
		}
	}

	void Run(uint32_t Ms)
	{
		while(All.size()<Clients.size()+1)
		{
			All.emplace_back(Chance());
			NextAt.push_back(Net.Now+1);
			Last.emplace_back();
			SteppedAt.push_back(Net.Now);
		}
		for(;Ms>0;Ms--)
		{
			Net.Now++;
			for(size_t n=0;n<All.size();n++)
			{
				if(Net.Now<NextAt[n])
				{
					continue;
				}
				const uint32_t Passed=Net.Now-SteppedAt[n];
				SteppedAt[n]=Net.Now;
				NextAt[n]=Net.Now+ShortestStep+Chance()%(LongestStep-ShortestStep+1);
				n==0?StepHost(Passed):StepClient(n-1,Passed);
			}
		}
	}

	void SetLines(const Line& Like)
	{
		for(const auto& p: Clients)
		{
			Net.LineOf(p->pNet->Port())=Like;
		}
	}

	//The last news arrive. Then all have the same
	bool AreAllSame(void)
	{
		SetLines({});
		ArePlaying=false;
		IsFrozen=true;
		Run(1500);
		ArePlaying=true;
		IsFrozen=false;
		bool IsSame=true;
		for(const auto& p: Clients)
		{
			const Client& C=*p->C;
			IsSame=IsSame&&C.IsPlaying()&&(TextOf(C.Match())==TextOf(G))&&CompareGames(C.Match(),C.Players(),G,C.Players()).empty();
		}
		return IsSame;
	}
};
#endif
