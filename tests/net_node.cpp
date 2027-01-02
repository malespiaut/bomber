//One program of a network match, without a window: see net_processes.sh. It plays like a bot, then writes
//what it has of the match to the standard output
//Usage: net_node host PORT_FILE SECONDS, or net_node join PORT NAME
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <thread>
#include "badline.h"
#include "net/enettransport.h"
#include "party.h"

static const uint32_t LOCAL=0x7f000001;
static const Line LINE={100,20,5}; //Of each client

static uint32_t Clock(void)
{
	using namespace std::chrono;
	return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static void Wait(void)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(8));
}

static GameOptions ShortRounds(void)
{
	GameOptions Options=UsualOptions();
	Options.SDDEATH_TOUT=5000;
	return Options;
}

static int RunHost(const char* szPortFile,int Seconds)
{
	const uint32_t QUIET_MS=3000; //At the end, for the last news
	OpenError Error;
	const auto pNet=OpenEnet({LOCAL,0},Error);
	if(!pNet)
	{
		return 1;
	}
	Game G={};
	G.Dice.State=41;
	Host H(*pNet,G,{"processes","",ShortRounds(),{Human("host")}});
	StartMatch(G);
	NewRound(G,H.Options());
	FILE* const F=fopen(szPortFile,"w");
	fprintf(F,"%d\n",pNet->Port());
	fclose(F);

	Hands Player(1);
	const uint32_t Start=Clock();
	uint32_t Last=Start;
	bool IsClosing=false;
	while(!H.IsClosed())
	{
		Wait();
		const uint32_t Now=Clock();
		const bool IsQuiet=Now-Start>uint32_t(Seconds)*1000;
		StepInput In={};
		if(!IsQuiet&&(G.Bombers[0].Look!=LOOK_DEAD))
		{
			In.Held[0]=Player.Press(G,0,RulesOf(H.Options()));
		}
		G.Now+=IsQuiet?0:Now-Last;
		G.StepSeconds=(Now-Last)/1000.0f;
		Last=Now;
		H.Step(Now,In);
		if(TakeRoundOver(G))
		{
			NewRound(G,H.Options());
		}
		if(!IsClosing&&(Now-Start>Seconds*1000+QUIET_MS))
		{
			IsClosing=true;
			printf("%s",TextOf(G).c_str());
			fprintf(stderr,"host: %u rounds, %d players\n",unsigned(G.Round),G.NumPlayers);
			H.Close();
		}
	}
	return (G.NumPlayers==4)&&(G.Round>1)?0:1;
}

static int RunClient(int Port,const char* szName)
{
	OpenError Error;
	const auto pNet=OpenEnet({LOCAL,0},Error);
	if(!pNet)
	{
		return 1;
	}
	BadLine Between({LOCAL,uint16_t(Port)},LINE,uint8_t(szName[0]));
	Client C(*pNet,Between.At(),{Human(szName)},Clock());
	Hands Player{uint32_t(szName[0])};
	uint32_t Last=Clock();
	while(C.End()==EndReason::None)
	{
		Wait();
		Between.Step();
		const uint32_t Now=Clock();
		StepInput In={};
		const Game& Seen=C.Picture();
		const int Own=std::find(C.Players().Ids,C.Players().Ids+MAX_PLAYERS-1,C.Id())-C.Players().Ids;
		if(C.IsPlaying()&&(Seen.Bombers[Own].Look!=LOOK_DEAD))
		{
			In.Held[0]=Player.Press(Seen,Own,RulesOf(C.Rules().Options));
		}
		C.Step(Now,(Now-Last)/1000.0f,In);
		Last=Now;
		Between.Step();
	}
	printf("%s",TextOf(C.Match()).c_str());
	fprintf(stderr,"%s: end %d, %u rounds, %d packets lost\n",szName,int(C.End()),unsigned(C.Match().Round),Between.NumSwallowed);
	return (C.End()==EndReason::HostLeft)&&(Between.NumSwallowed>0)?0:1;
}

int main(int argc,char** argv)
{
	if((argc==4)&&(strcmp(argv[1],"host")==0))
	{
		return RunHost(argv[2],atoi(argv[3]));
	}
	if((argc==4)&&(strcmp(argv[1],"join")==0))
	{
		return RunClient(atoi(argv[2]),argv[3]);
	}
	return 2;
}
