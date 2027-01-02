//The blasts of the last second, and the events of a match as messages
#include "check.h"
#include "net/changes.h"
#include "net/fires.h"

static const PixelPlace AT={5*32+16,5*32+16};
static const uint32_t ROUND_AT=1000;

struct Fires
{
	Game G={};
	GameRules Rules={};
	FireLog Log;

	Fires(void)
	{
		G.NumPlayers=3;
		Take(ROUND_AT,{MatchRecord{1,ROUND_AT,0,false,0,0,0,0}});
	}

	void Take(uint32_t Time,const std::vector<Record>& Records)
	{
		Log.Take({1,Time,false,{},Records});
	}

	//Numbers of those whose fires touch player 0
	std::string Who(uint32_t From,uint32_t To,PixelPlace At=AT) const
	{
		const Burners All=Log.Touching(G,0,At,From,To,Rules);
		std::string Text;
		for(int p=0;p<MAX_PLAYERS;p++)
		{
			Text+=All[p]?std::to_string(p):"";
		}
		return Text;
	}
};

static BlastRecord Blast(uint8_t Owner,uint8_t Slot,uint32_t LitAt,uint8_t Type=TILE_FLOOR)
{
	return {Owner,Slot,{5,5},Type,LitAt};
}

static void TestTimes(void)
{
	Fires F;
	F.Take(5000,{Blast(1,0,5000)});
	CHECK((F.Who(4990,4999)=="")&&(F.Who(4990,5000)=="1")&&(F.Who(5150,5157)=="1")&&(F.Who(5150,5158)==""));
	CHECK((F.Who(5000,5200)=="1")&&(F.Who(5157,5300)=="1")&&(F.Who(5158,5300)=="")&&(F.Who(4000,4999)=="")); //Between two looks
	CHECK(F.Who(5000,5000,{5*32+16,7*32+16})=="");

	F.Take(6000,{Blast(1,0,6000,TILE_CRATE),Blast(2,7,6000)});
	F.Take(6050,{BlastGoneRecord{1,0}}); //Before its time
	CHECK((F.Who(6049,6049)=="12")&&(F.Who(6050,6050)=="2"));
	CHECK((F.Who(4900,5000)=="1")); //Both are known: another fire had this slot before

	F.Take(6200,{});
	CHECK(F.Who(5000,5000)==""); //Too long ago
	CHECK(F.Who(6000,6000)=="12");
	F.Take(6300,{MatchRecord{2,6300,0,false,0,0,0,0}});
	CHECK(F.Who(6000,6000)==""); //Another round
}

static void TestOwners(void)
{
	Fires F;
	F.Take(5000,{Blast(1,0,5000),Blast(2,0,5000)});
	F.Take(5010,{PlayerLeftRecord{1}});
	CHECK(F.Who(5010,5010)=="1"); //He was the third
	F.Rules.IsTeamPlay=true;
	F.G.Bombers[0].Team=F.G.Bombers[1].Team=RED_TEAM;
	const bool CanHurt=CanBurn(F.G,0,1,F.Rules);
	CHECK((F.Who(5010,5010)=="1")==CanHurt);
}

static void TestTimePassesZero(void)
{
	Fires F;
	F.Take(0xfffffff0,{Blast(1,0,0xfffffff0)});
	CHECK((F.Who(0,20)=="1")&&(F.Who(0xffffff00,0xffffffef)=="")&&(F.Who(300,310)==""));
}

static void TestTooManyFires(void)
{
	Fires F;
	for(int m=0;m<20;m++)
	{
		F.Take(5000,std::vector<Record>(1000,Blast(m==0?1:2,0,5000)));
	}
	CHECK(F.Who(5000,5000)=="2"); //The oldest ones went
}

static void TestEvents(void)
{
	const EventType ALL[]={EventType::BombExploded,EventType::BonusHeard,EventType::CowHeard,EventType::TeleportHeard,EventType::DeathHeard,
		EventType::BeepHeard,EventType::PlayerKilled,EventType::PlayerSuicide,EventType::SuddenDeathStarted};
	for(const EventType Type: ALL)
	{
		const std::optional<MatchEvent> M=MessageOf({Type,1,3,4,0,2});
		CHECK(M.has_value());
		const std::optional<Event> E=EventOf(*M);
		CHECK(E&&(E->Type==Type)&&(E->X==3)&&(E->Y==4)&&((E->Player==1)||(E->Player==-1)));
		CHECK((Type!=EventType::PlayerKilled)||(E->Other==2));
	}
	CHECK(!MessageOf({EventType::RoundOver,-1,0,0,0,-1})&&!MessageOf({EventType::PlayerMoved,1,0,0,0,-1}));
	CHECK(!EventOf({MatchEventType::Killed,1,{0,0},NOBODY_THERE})&&!EventOf({MatchEventType::Death,NOBODY_THERE,{0,0},NOBODY_THERE})); //A hostile host
}

static void Setup(void)
{
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestTimes);
	RUN(TestOwners);
	RUN(TestTimePassesZero);
	RUN(TestTooManyFires);
	RUN(TestEvents);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
