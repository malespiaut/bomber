#include "core/suddendeath.h"
#include "core/rules.h"
#include "testgame.h"

static struct GameRules GetRules(void)
{
	struct GameRules Rules={};
	Rules.SuddenDeathMs=20000;
	return Rules;
}

static void StepAt(uint32_t Ms)
{
	G.Now=Ms;
	StepSuddenDeath(G,GetRules());
}

static void TestStarts(void)
{
	G.StartedAt=1000;
	PlaceBomb(G,0,BOMB_NORMAL);
	PlaceBomb(G,1,BOMB_NORMAL);
	ExplodeBomb(G,1,0);
	StepAt(20999);
	CHECK(!G.IsSudden&&G.Bombs[0][0].InUse&&G.Blasts[1][0].InUse);
	G.Events.clear();
	StepAt(21000);
	CHECK(G.IsSudden&&!G.Bombs[0][0].InUse&&!G.Blasts[1][0].InUse);
	CHECK((G.Events.size()==1)&&(G.Events[0].Type==EventType::SuddenDeathStarted));
	CHECK(G.Tiles[0][0].Type==TILE_FLOOR);
}

static void TestOff(void)
{
	struct GameRules Rules=GetRules();
	Rules.SuddenDeathMs=0;
	G.Now=100000000;
	StepSuddenDeath(G,Rules);
	CHECK(!G.IsSudden&&G.Events.empty());
}

static int CountWalls(void)
{
	int Nb=0;
	for(auto& Column: G.Tiles)
		for(struct Tile& T: Column)
			Nb+=T.Type==TILE_WALL;
	return Nb;
}

//One column on each side every 25 ms
static void TestWallOrder(void)
{
	StepAt(20000);
	StepAt(20024);
	CHECK(CountWalls()==0);
	for(int c=0;c<BOARD_WIDTH/2;c++)
	{
		G.Tiles[c][3].Type=TILE_CRATE;
		G.Tiles[c][3].Bonus=4;
		StepAt(20025+25*c);
		CHECK(CountWalls()==2*BOARD_HEIGHT*(c+1));
		CHECK(G.Tiles[c][3].Bonus==0);
		for(int y=0;y<BOARD_HEIGHT;y++)
			CHECK((G.Tiles[c][y].Type==TILE_WALL)&&(G.Tiles[BOARD_WIDTH-1-c][y].Type==TILE_WALL));
		StepAt(20025+25*c+24);
		CHECK(CountWalls()==2*BOARD_HEIGHT*(c+1));
	}
	G.Events.clear();
	StepAt(30000);
	CHECK(G.Events.empty());
	for(int p=0;p<MAX_PLAYERS;p++)
		CHECK((G.Bombers[p].Look==LOOK_DEAD)&&(G.Bombers[p].Suicides==1));
}

static void TestSlowComputer(void)
{
	StepAt(20000);
	StepAt(20100); //Four columns late, but one at a time
	CHECK(CountWalls()==2*BOARD_HEIGHT);
	StepAt(20124);
	CHECK(CountWalls()==2*BOARD_HEIGHT);
	StepAt(20125);
	CHECK(CountWalls()==4*BOARD_HEIGHT);
}

static void TestWallKills(void)
{
	struct GameRules Rules=GetRules();
	Rules.IsRemote[1]=true;
	MoveTo(0,5,5);
	MoveTo(1,5,5);
	MoveTo(2,6,5);
	MoveTo(3,5,5);
	G.Bombers[3].Look=LOOK_DEAD;
	DropWall(G,5,5,Rules);
	CHECK((G.Bombers[0].Look==LOOK_DEAD)&&(G.Bombers[0].Suicides==1));
	CHECK((G.Bombers[1].Look!=LOOK_DEAD)&&(G.Bombers[1].Suicides==0)); //His own computer decides
	CHECK((G.Bombers[2].Look!=LOOK_DEAD)&&(G.Bombers[3].Suicides==0));
	CHECK(CountEvents(EventType::PlayerSuicide)==1);

	Rules.DecidesForAll=true;
	DropWall(G,5,5,Rules);
	CHECK((G.Bombers[1].Look==LOOK_DEAD)&&(G.Bombers[1].Suicides==1)&&(G.Bombers[0].Suicides==1));
}

static void TestCountdown(void)
{
	StepAt(15000);
	CHECK(G.Events.empty());
	int NbBeeps=0;
	for(uint32_t t=15001;t<20000;t++)
	{
		G.Events.clear();
		StepAt(t);
		CHECK((CountEvents(EventType::CountdownSeen)==1)&&(G.Events.back().Index==(int)(20000-t)/1000+1));
		NbBeeps+=CountEvents(EventType::BeepHeard);
	}
	CHECK(NbBeeps==5);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestStarts);
	RUN(TestOff);
	RUN(TestWallOrder);
	RUN(TestSlowComputer);
	RUN(TestWallKills);
	RUN(TestCountdown);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
