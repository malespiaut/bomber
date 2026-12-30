#include "core/bot.h"
#include "core/bonus.h"
#include "core/match.h"
#include "core/rules.h"
#include "testgame.h"

static struct GameRules Rules;
static const int BEST_LEVEL=3;
static const int STEP_MS=10;

//One bot, and an enemy that does nothing
static void SetupBot(int X,int Y,int EnemyX,int EnemyY,int Level=BEST_LEVEL)
{
	Setup();
	G.NumPlayers=2;
	MoveTo(0,X,Y);
	MoveTo(1,EnemyX,EnemyY);
	G.Bombers[0].Keys=FIRST_BOT_KEYS;
	Rules={};
	Rules.KillPoints=3;
	Rules.SuicidePoints=1;
	Rules.MostBombs=8;
	Rules.FuseMs=Rules.ReversedMs=1000000;
	Rules.BotLevel=Level;
	G.Now=1000;
	G.StepSeconds=STEP_MS/1000.0f;
}

static void Step(int NbSteps)
{
	const struct StepInput In={};
	for(int s=0;s<NbSteps;s++)
	{
		G.Now+=STEP_MS;
		StepMatch(G,In,Rules);
	}
}

static bool IsStill(void)
{
	const struct Actions& Does=G.Bombers[0].Does;
	return !Does.Left&&!Does.Right&&!Does.Up&&!Does.Down;
}

//A bomb of the enemy, that lies there since now
static void LayBomb(int X,int Y,int Reach)
{
	const struct Bomber Enemy=G.Bombers[1];
	MoveTo(1,X,Y);
	G.Bombers[1].Reach=Reach;
	G.Bombers[1].BombsLeft=1;
	PlaceBomb(G,1,BOMB_NORMAL);
	G.Bombers[1]=Enemy;
}

//Beside, behind and on the bomb, at each level and with other luck
static void TestLeavesBlast(void)
{
	const int PLACES[][2]={{8,7},{9,7},{10,7},{8,6},{8,9}};
	for(int Level=0;Level<=BEST_LEVEL;Level++)
	{
		for(const auto& [X,Y]: PLACES)
		{
			for(int Seed=1;Seed<=20;Seed++)
			{
				SetupBot(X,Y,19,14,Level);
				G.Tiles[19][0].Type=TILE_CRATE; //Without one it wanders, and may flee by luck
				G.Dice.State=Seed;
				G.Bombers[0].BombsLeft=0;
				LayBomb(8,7,3);
				Step(340); //It explodes after 3.5 s
				const int Column=TileOf(G.Bombers[0].X);
				const int Row=TileOf(G.Bombers[0].Y);
				CHECK(((Column!=8)&&(Row!=7))||(abs(Column-8)+abs(Row-7)>3));
				Step(60);
				CHECK((G.NumBlasts[1]>0)&&(G.Bombers[0].Look!=LOOK_DEAD));
			}
		}
	}
}

//The only way out has a corner after three cells
static void TestLeavesCorridor(void)
{
	SetupBot(5,5,19,14);
	for(int x=4;x<9;x++)
		G.Tiles[x][4].Type=G.Tiles[x][6].Type=TILE_WALL;
	G.Tiles[8][6].Type=TILE_FLOOR;
	G.Tiles[4][5].Type=G.Tiles[9][5].Type=TILE_WALL;
	G.Tiles[19][0].Type=TILE_CRATE;
	G.Bombers[0].BombsLeft=0;
	LayBomb(5,5,5);
	Step(400);
	CHECK((TileOf(G.Bombers[0].Y)>5)&&(G.Bombers[0].Look!=LOOK_DEAD));
}

static void TestGoesToBonus(void)
{
	SetupBot(5,5,19,14);
	G.Tiles[8][5].Bonus=BONUS_FAKE_BOMBS;
	G.Tiles[5][8].Bonus=BONUS_SHORT_FUSE; //Less good
	Step(100);
	CHECK((G.Bombers[0].HasFakes!=0)&&(G.Tiles[5][8].Bonus!=0));
}

static void TestBombsCrate(void)
{
	SetupBot(5,5,19,14);
	G.Bombers[1].InGame=false; //More interesting than a crate
	G.Tiles[9][5].Type=TILE_CRATE;
	for(int s=0;(s<600)&&(G.Tiles[9][5].Type==TILE_CRATE);s++)
		Step(1);
	CHECK((CountEvents(EventType::BombPlaced)==1)&&(G.Tiles[9][5].Type==TILE_FLOOR));
	Step(50);
	CHECK(G.Bombers[0].Look!=LOOK_DEAD);
}

//It blows up its remote bomb when the enemy is near, and not when only itself is
static void TestDetonator(void)
{
	SetupBot(5,5,9,5);
	G.Bombers[0].HasRemote=1;
	G.Bombers[0].Reach=3;
	MoveTo(0,8,5);
	PlaceBomb(G,0,BOMB_REMOTE);
	MoveTo(0,5,8);
	Step(1);
	CHECK((G.NumBlasts[0]>0)&&!G.Bombs[0][0].InUse);

	SetupBot(5,5,19,14);
	G.Bombers[0].HasRemote=1;
	PlaceBomb(G,0,BOMB_REMOTE);
	Step(1);
	CHECK(G.Bombs[0][0].InUse);
}

//Without crates and enemies it has nothing to do
static void SetupAlone(void)
{
	SetupBot(5,5,19,14);
	G.NumPlayers=1;
}

static void TestWanders(void)
{
	int NbOther=0;
	for(int Seed=1;Seed<=50;Seed++)
	{
		SetupAlone();
		G.Dice.State=Seed*1000;
		MoveBot(G,0,Rules);
		CHECK(G.Bots[0].IsWandering&&(G.Bots[0].WanderedAt==G.Now));
		NbOther+=G.Bots[0].WanderDX!=1;
	}
	CHECK((NbOther>10)&&(NbOther<50));

	//The direction is kept once the bot wanders
	for(int Seed=1;Seed<=50;Seed++)
	{
		SetupAlone();
		G.Dice.State=Seed*1000;
		G.Bots[0].IsWandering=true;
		G.Bots[0].WanderDX=1;
		G.Bots[0].WanderedAt=G.Now-500;
		MoveBot(G,0,Rules);
		CHECK((G.Bots[0].WanderDX==1)&&(G.Bots[0].WanderDY==0)&&G.Bombers[0].Does.Right);
	}
}

//With a crate on the board it only wanders when no bot moved for a while
static void TestWaits(void)
{
	SetupAlone();
	for(int x=4;x<=6;x++)
		for(int y=4;y<=6;y++)
			G.Tiles[x][y].Type=(x==5)&&(y==5)?TILE_FLOOR:TILE_WALL;
	G.Tiles[15][10].Type=TILE_CRATE;
	G.BotMovedAt=G.Now-2500;
	MoveBot(G,0,Rules);
	CHECK(!G.Bots[0].IsWandering&&IsStill());
	G.Now++;
	MoveBot(G,0,Rules);
	CHECK(G.Bots[0].IsWandering&&IsStill());

	//The clock starts again with a match. The last one does not count
	StartMatch(G);
	StartPlayer(G,0,Rules);
	MoveTo(0,5,5);
	G.Now=2500;
	MoveBot(G,0,Rules);
	CHECK(!G.Bots[0].IsWandering&&IsStill());
}

static void TestLazy(void)
{
	SetupAlone();
	G.Bots[0].WorkedAt=1;
	G.Now=15001;
	MoveBot(G,0,Rules);
	CHECK(!G.Bombers[0].Does.Bomb);
	G.Now++;
	MoveBot(G,0,Rules);
	CHECK(G.Bombers[0].Does.Bomb);

	//The next step counts from there
	MoveBot(G,0,Rules);
	CHECK((G.Bots[0].WorkedAt==G.Now)&&!G.Bombers[0].Does.Bomb);

	G.Now+=15001;
	G.Bombers[0].BombsLeft=0;
	MoveBot(G,0,Rules);
	CHECK(G.Bombers[0].Does.Detonator&&!G.Bombers[0].Does.Bomb);
	MoveBot(G,0,Rules);
	G.Now+=15001;
	G.Bombers[0].HasFakes=1;
	MoveBot(G,0,Rules);
	CHECK(G.Bombers[0].Does.Fake&&!G.Bombers[0].Does.Detonator);
}

//On its way between two cells it goes on, but not for long
static void TestThinksAgain(void)
{
	SetupAlone();
	G.Tiles[4][5].Bonus=BONUS_FAKE_BOMBS;
	G.Bombers[0].X+=8;
	G.Bombers[0].Does.Right=true;
	G.Bots[0].ThoughtAt=G.Now-349;
	MoveBot(G,0,Rules);
	CHECK(G.Bombers[0].Does.Right&&(G.Bots[0].ThoughtAt==G.Now-349));
	G.Now++;
	MoveBot(G,0,Rules);
	CHECK(G.Bombers[0].Does.Left&&(G.Bots[0].ThoughtAt==G.Now));

	//In the middle of another cell it thinks at once
	SetupAlone();
	G.Bombers[0].Does.Right=true;
	G.Bots[0].ThoughtAt=G.Now-1;
	G.Bots[0].X=4;
	G.Bots[0].Y=5;
	MoveBot(G,0,Rules);
	CHECK(G.Bots[0].ThoughtAt==G.Now);
}

//How long a bot looks at a bonus before it goes there
static uint32_t TimeToMove(int Level,int Seed)
{
	SetupBot(5,5,19,14,Level);
	G.Tiles[8][5].Bonus=BONUS_FAKE_BOMBS;
	G.Dice.State=Seed;
	const uint32_t Start=G.Now;
	for(int s=0;(s<1000)&&IsStill();s++)
	{
		MoveBot(G,0,Rules);
		G.Now++;
	}
	return G.Now-1-Start;
}

static void TestLevels(void)
{
	const uint32_t LATENCY_MS[]={300,150,50,0,50}; //The last one does not exist
	for(int Level=0;Level<5;Level++)
	{
		uint32_t Least=1000000;
		uint32_t Most=0;
		for(int Seed=1;Seed<=200;Seed++)
		{
			const uint32_t Ms=TimeToMove(Level,Seed);
			Least=Ms<Least?Ms:Least;
			Most=Ms>Most?Ms:Most;
		}
		CHECK((Least==LATENCY_MS[Level])&&(Most<=2*LATENCY_MS[Level])&&(10*Most>=18*LATENCY_MS[Level]));
	}
}

static void TestForgets(void)
{
	SetupBot(5,5,19,14,0);
	Step(100);
	CHECK((G.Bots[0].ThoughtAt!=0)&&(G.Bots[0].X!=0));
	StartRound(G,Rules);
	const struct BotMemory& M=G.Bots[0];
	CHECK((M.ThoughtAt==0)&&(M.X==0)&&(M.PressAt==0)&&(M.WorkedAt==0)&&!M.IsWandering&&!M.Pressed.Bomb);
	CHECK(IsStill());
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestLeavesBlast);
	RUN(TestLeavesCorridor);
	RUN(TestGoesToBonus);
	RUN(TestBombsCrate);
	RUN(TestDetonator);
	RUN(TestWanders);
	RUN(TestWaits);
	RUN(TestLazy);
	RUN(TestThinksAgain);
	RUN(TestLevels);
	RUN(TestForgets);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
