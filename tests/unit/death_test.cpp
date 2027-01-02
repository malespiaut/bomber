#include "core/death.h"
#include "core/rules.h"
#include "testgame.h"

static struct GameRules Rules;

static void AddBlast(int Owner,int X,int Y)
{
	const int b=G.NumBlasts[Owner]++;
	G.Blasts[Owner][b]={};
	G.Blasts[Owner][b].X=X;
	G.Blasts[Owner][b].Y=Y;
	G.Blasts[Owner][b].InUse=true;
}

static void SetupPlayer(void)
{
	Setup();
	Rules={};
	MoveTo(0,10,7);
}

static bool IsDead(int Num)
{
	return G.Bombers[Num].Look==LOOK_DEAD;
}

static void TestDistance(void)
{
	SetupPlayer();
	struct Bomber& P=G.Bombers[0];
	CHECK(IsBurnt(P,10,7)&&!IsBurnt(P,11,7)&&!IsBurnt(P,9,6)); //32 pixels
	P.X+=8;
	CHECK(!IsBurnt(P,11,7)); //24
	P.X+=1;
	CHECK(IsBurnt(P,11,7)&&IsBurnt(P,10,7)&&!IsBurnt(P,11,8));

	//23.3 pixels to the corner, then 23.8
	P.X=11*32+16-17;
	P.Y=7*32+16+16;
	CHECK(IsBurnt(P,11,7));
	P.X=11*32+16-18;
	CHECK(!IsBurnt(P,11,7));
}

static void TestNoBlast(void)
{
	SetupPlayer();
	AddBlast(1,3,3);
	AddBlast(1,10,7);
	G.Blasts[1][1].InUse=false;
	BurnPlayer(G,0,Rules);
	CHECK(!IsDead(0)&&G.Events.empty()&&(G.Bombers[1].Kills==0));
}

static void TestKilled(void)
{
	SetupPlayer();
	G.Now=5000;
	AddBlast(1,10,7);
	AddBlast(1,10,7); //One point for both
	BurnPlayer(G,0,Rules);
	CHECK(IsDead(0)&&(G.Bombers[1].Kills==1)&&(G.Bombers[0].Suicides==0)&&(G.Bombers[0].Kills==0));
	CHECK((G.Events.size()==2)&&(CountEvents(EventType::DeathHeard)==1));
	const struct Event& E=G.Events[0];
	CHECK((E.Type==EventType::PlayerKilled)&&(E.Player==0)&&(E.Other==1));
}

static void TestTwoKillers(void)
{
	SetupPlayer();
	AddBlast(0,10,7); //His own does not count then
	AddBlast(1,10,7);
	AddBlast(3,10,7);
	BurnPlayer(G,0,Rules);
	CHECK((G.Bombers[1].Kills==1)&&(G.Bombers[2].Kills==0)&&(G.Bombers[3].Kills==1)&&(G.Bombers[0].Suicides==0));
	CHECK((CountEvents(EventType::PlayerKilled)==2)&&(CountEvents(EventType::DeathHeard)==1));
}

static void TestSuicide(void)
{
	SetupPlayer();
	AddBlast(0,10,7);
	BurnPlayer(G,0,Rules);
	CHECK(IsDead(0)&&(G.Bombers[0].Suicides==1)&&(G.Bombers[0].Kills==0));
	CHECK((G.Events.size()==1)&&(CountEvents(EventType::PlayerSuicide)==1));
}

static void TestTeam(void)
{
	SetupPlayer();
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	G.Bombers[2].Team=BLUE_TEAM;
	Rules.IsTeamPlay=true;
	AddBlast(1,10,7);
	BurnPlayer(G,0,Rules);
	CHECK(!IsDead(0)&&(G.Bombers[1].Kills==0));

	AddBlast(2,10,7);
	BurnPlayer(G,0,Rules);
	CHECK(IsDead(0)&&(G.Bombers[1].Kills==0)&&(G.Bombers[2].Kills==1));

	//His own bomb still kills him
	MoveTo(1,3,3);
	AddBlast(1,3,3);
	BurnPlayer(G,1,Rules);
	CHECK(IsDead(1)&&(G.Bombers[1].Suicides==1));

	//Without this rule, teams change nothing
	SetupPlayer();
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	AddBlast(1,10,7);
	BurnPlayer(G,0,Rules);
	CHECK(IsDead(0)&&(G.Bombers[1].Kills==1));
}

static void TestKilledInTwoSteps(void)
{
	SetupPlayer();
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	CHECK(CanBurn(G,0,1,Rules));
	Rules.IsTeamPlay=true;
	CHECK(!CanBurn(G,0,1,Rules)&&CanBurn(G,0,0,Rules)&&CanBurn(G,0,2,Rules));

	KillPlayer(G,0,{});
	CHECK(!IsDead(0)&&G.Events.empty());
	KillPlayer(G,0,{true,false,true,true}); //His own one does not count then
	CHECK(IsDead(0)&&(G.Bombers[0].Suicides==0)&&(G.Bombers[1].Kills==0)&&(G.Bombers[2].Kills==1)&&(G.Bombers[3].Kills==1));
	CHECK((CountEvents(EventType::PlayerKilled)==2)&&(CountEvents(EventType::DeathHeard)==1));
	KillPlayer(G,1,{false,true});
	CHECK(IsDead(1)&&(G.Bombers[1].Suicides==1)&&(CountEvents(EventType::PlayerSuicide)==1));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestDistance);
	RUN(TestNoBlast);
	RUN(TestKilled);
	RUN(TestTwoKillers);
	RUN(TestSuicide);
	RUN(TestTeam);
	RUN(TestKilledInTwoSteps);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
