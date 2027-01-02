//A host, its clients and programs that send what they like, over a network in memory
#ifndef _WORLD_H_
#define _WORLD_H_
#include <memory>
#include "check.h"
#include "gametext.h"
#include "memorynetwork.h"
#include "net/client.h"
#include "net/host.h"
#include "netmatchgame.h"

static const uint16_t HOST_PORT=31998;
static const int STEP_MS=10;

inline NewPlayer Human(const std::string& Name,uint8_t Team=VOID_TEAM)
{
	return {Name,Team,false};
}

inline NewPlayer Bot(const std::string& Name,uint8_t Team=VOID_TEAM)
{
	return {Name,Team,true};
}

struct OwnClient
{
	std::unique_ptr<Transport> pNet;
	std::unique_ptr<Client> C;
};

//A program that sends what it likes
struct RawPeer
{
	std::unique_ptr<Transport> pNet;
	int Other=-1; //Who connected last
	std::vector<Message> Got;
	bool IsGone=false;

	void Step(void)
	{
		for(const NetEvent& E: pNet->Receive(0))
		{
			Other=E.What==NetEvent::Kind::Connected?E.Peer:Other;
			IsGone=IsGone||(E.What==NetEvent::Kind::Gone);
			const auto M=ReadMessage(E.Data);
			if(M)
			{
				Got.push_back(*M);
			}
		}
	}

	void Send(const Message& M)
	{
		pNet->Send(Other,Channel::Match,WriteMessage(M));
	}

	template<class T> int Count(void) const
	{
		int Nb=0;
		for(const Message& M: Got)
		{
			Nb+=std::holds_alternative<T>(M);
		}
		return Nb;
	}

	template<class T> T Last(void) const
	{
		T Found={};
		for(const Message& M: Got)
		{
			const T* const p=std::get_if<T>(&M);
			Found=p!=nullptr?*p:Found;
		}
		return Found;
	}
};

//A host and all others
struct World
{
	MemoryNetwork Net;
	Game G={};
	std::unique_ptr<Transport> pHostNet;
	std::unique_ptr<Host> H;
	std::vector<std::unique_ptr<OwnClient>> Clients;
	std::vector<std::unique_ptr<RawPeer>> Raws;
	int NumRounds=0;

	explicit World(const std::vector<NewPlayer>& Own,uint32_t Seed=39): Net(Seed)
	{
		G.Now=70000; //Not the clock of the computer
		G.Dice.State=Seed;
		pHostNet=Net.Open(HOST_PORT);
		H=std::make_unique<Host>(*pHostNet,G,HostSetup{"Émile's game","circus",UsualOptions(),Own});
		StartMatch(G);
		NewRound(G,H->Options());
	}

	//Over a line of its own
	OwnClient& Join(const std::vector<NewPlayer>& Players,const Line& Like={})
	{
		auto p=std::make_unique<OwnClient>();
		p->pNet=Net.Open();
		Net.LineOf(p->pNet->Port())=Like;
		p->C=std::make_unique<Client>(*p->pNet,MemoryNetwork::At(HOST_PORT),Players,Net.Now);
		Clients.push_back(std::move(p));
		return *Clients.back();
	}

	RawPeer& Connect(void)
	{
		auto p=std::make_unique<RawPeer>();
		p->pNet=Net.Open();
		p->pNet->Connect(MemoryNetwork::At(HOST_PORT));
		Raws.push_back(std::move(p));
		return *Raws.back();
	}

	//Ms: of the match. A round that is over is followed by a new one
	void StepNet(int Ms=0)
	{
		Net.Now+=STEP_MS;
		G.Now+=Ms;
		G.StepSeconds=Ms/1000.0f;
		H->Step(Net.Now);
		for(const auto& p: Clients)
		{
			p->C->Step(Net.Now);
		}
		for(const auto& p: Raws)
		{
			p->Step();
		}
		if(TakeRoundOver(G))
		{
			NumRounds++;
			NewRound(G,H->Options());
		}
	}

	void Step(int Ms=STEP_MS)
	{
		for(;Ms>0;Ms-=STEP_MS)
		{
			StepNet(STEP_MS);
		}
	}

	std::string Names(const Game& Of) const
	{
		std::string All;
		for(int p=0;p<Of.NumPlayers;p++)
		{
			All+=std::string(Of.Bombers[p].Name)+" ";
		}
		return All;
	}
};
#endif
