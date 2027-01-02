#include "core/match.h"
#include "core/bonus.h"
#include "core/crates.h"
#include "core/mapfile.h"
#include "core/rules.h"
#include "core/walk.h"
#include "testgame.h"

static struct GameRules Rules;
static struct StepInput In;

static void SetupMatch(void)
{
	Setup();
	In={};
	Rules={};
	Rules.FuseMs=Rules.ReversedMs=1000000;
	Rules.TellMs=200;
	Rules.BotLevel=3;
	G.Now=1000;
	G.StepSeconds=0.01f;
}

static void Step(int NbSteps)
{
	for(int s=0;s<NbSteps;s++)
	{
		G.Now+=10;
		StepMatch(G,In,Rules);
	}
}

static void TestKeysMovePlayers(void)
{
	SetupMatch();
	In.Held[0].Right=true;
	In.Held[1].Up=true;
	Step(5);
	CHECK((G.Bombers[0].X>16)&&(G.Bombers[0].Y==16));
	CHECK((G.Bombers[1].X==19*32+16)&&(G.Bombers[1].Y<14*32+16));
	CHECK((G.Bombers[2].X==19*32+16)&&(G.Bots[2].ThoughtAt==0));

	SetupMatch();
	MoveTo(0,5,5);
	G.Bombers[0].Steering=-1;
	In.Held[0].Right=In.Held[0].Down=true;
	Step(5);
	CHECK((G.Bombers[0].X==5*32+16)&&(G.Bombers[0].Y<5*32+16)); //Down was last
}

static void TestBotMoves(void)
{
	SetupMatch();
	G.Bombers[3].Keys=FIRST_BOT_KEYS+3;
	MoveTo(3,5,5);
	G.Tiles[6][5].Bonus=BONUS_LONGEST_BLAST;
	In.Held[3].Left=true;
	Step(5);
	const uint32_t ThoughtAt=G.Bots[3].ThoughtAt;
	const float X=G.Bombers[3].X;
	CHECK((ThoughtAt!=0)&&(X>5*32+16));
	G.Bombers[3].Look=LOOK_DEAD;
	Step(100);
	CHECK((G.Bots[3].ThoughtAt==ThoughtAt)&&(G.Bombers[3].X==X));
}

static void TestBombKinds(void)
{
	SetupMatch();
	In.Held[0].Bomb=true;
	Step(1);
	CHECK((G.NumBombs[0]==1)&&(G.Bombs[0][0].FirstPicture==PICTURE_NORMAL));

	SetupMatch();
	In.Held[0].Bomb=true;
	G.Bombers[0].FuseType=BOMB_LONG;
	Step(1);
	CHECK(G.Bombs[0][0].FirstPicture==PICTURE_LONG);

	SetupMatch();
	In.Held[0].Bomb=true;
	G.Bombers[0].FuseType=BOMB_LONG;
	G.Bombers[0].HasRemote=1;
	Step(1);
	CHECK(G.Bombs[0][0].FirstPicture==PICTURE_REMOTE);

	SetupMatch();
	In.Held[0].Fake=true;
	Step(1);
	CHECK(G.NumBombs[0]==0);
	SetupMatch();
	In.Held[0].Fake=true;
	G.Bombers[0].HasFakes=1;
	Step(1);
	CHECK((G.NumBombs[0]==1)&&(G.Bombs[0][0].Reach==0));
}

//The same key puts a mine when there is no remote bomb
static void TestDetonatorOrMine(void)
{
	SetupMatch();
	G.Bombers[0].MinesLeft=1;
	G.Bombers[0].HasRemote=1;
	In.Held[0].Bomb=true;
	Step(1);
	In.Held[0].Bomb=false;
	MoveTo(0,10,7);
	In.Held[0].Detonator=true;
	Step(1);
	CHECK(!G.Bombs[0][0].InUse&&(G.Bombers[0].MinesLeft==1));

	In.Held[0].Detonator=false;
	Step(1);
	In.Held[0].Detonator=true;
	Step(1);
	CHECK((G.Bombs[0][0].Picture==PICTURE_MINE)&&(G.Bombers[0].MinesLeft==0));
}

static void TestDiesFirst(void)
{
	SetupMatch();
	MoveTo(1,1,0);
	G.Bombers[1].Reach=1;
	PlaceBomb(G,1,BOMB_NORMAL);
	ExplodeBomb(G,1,0);
	MoveTo(1,10,7);
	In.Held[0].Bomb=true;
	Step(1);
	CHECK((G.Bombers[0].Look==LOOK_DEAD)&&(G.Bombers[1].Kills==1)&&(G.NumBombs[0]==0));
	CHECK(CountSides(G,Among::Living)==3);
	Step(5);
	CHECK(G.Bombers[1].Kills==1); //Only once
	G.Bombers[2].InGame=false;
	CHECK(CountSides(G,Among::Living)==2);
}

static void TestRemote(void)
{
	SetupMatch();
	Rules.IsRemote[0]=true;
	In.Held[0].Bomb=true;
	MoveTo(1,0,1);
	PlaceBomb(G,1,BOMB_NORMAL);
	ExplodeBomb(G,1,0);
	MoveTo(1,10,7);
	G.Bombers[0].DX=WALK_SPEED;
	Step(1);
	//His own computer decides about his death and his bombs
	CHECK((G.Bombers[0].Look!=LOOK_DEAD)&&(G.Bombers[0].X>16)&&(G.NumBombs[0]==0));
}

static int NumMoved(int Num)
{
	int Nb=0;
	for(const struct Event& E: G.Events)
		Nb+=(E.Type==EventType::PlayerMoved)&&(E.Player==Num);
	G.Events.clear();
	return Nb;
}

static void TestTellsPosition(void)
{
	SetupMatch();
	G.NumPlayers=1;
	Step(1);
	CHECK(NumMoved(0)==1);
	Step(19);
	CHECK(NumMoved(0)==0);
	Step(1);
	CHECK(NumMoved(0)==1);

	//At once when he turns or stops
	Step(5);
	In.Held[0].Right=true;
	Step(1);
	const struct Event E=G.Events.back();
	CHECK((E.Type==EventType::PlayerMoved)&&(E.X==WALK_SPEED)&&(E.Y==0));
	CHECK(NumMoved(0)==1);
	Step(5);
	CHECK(NumMoved(0)==0);
	In.Held[0].Right=false;
	Step(1);
	CHECK(NumMoved(0)==1);

	//Also when he is dead
	G.Bombers[0].Look=LOOK_DEAD;
	Step(40);
	CHECK(NumMoved(0)==2);
}

//The other computers must not see him walk there
static void TestTellsTeleport(void)
{
	SetupMatch();
	G.NumPlayers=1;
	Step(1);
	G.Events.clear();
	G.Tiles[0][0].Bonus=BONUS_TELEPORT;
	Step(1);
	CHECK(NumMoved(0)==1);
}

static void TestOwnMineWaits(void)
{
	SetupMatch();
	G.NumPlayers=1;
	G.Bombers[0].MinesLeft=1;
	In.Held[0].Detonator=true;
	Step(1);
	CHECK(G.Bombs[0][0].InUse);
	G.Bombs[0][0].Picture=PICTURE_MINE+1;
	Step(1);
	CHECK(!G.Bombs[0][0].InUse&&(CountEvents(EventType::BombSetOff)==1));
}

static void SetStartRules(void)
{
	const uint8_t STARTS[]={1,2,3,4,5,6,7,8};
	SetupMatch();
	memcpy(Rules.Starts,STARTS,sizeof(STARTS));
	Rules.StartBombs=3;
	Rules.StartReach=4;
	Rules.StartMines=2;
}

static bool HasStartKit(const struct Bomber& P)
{
	return (P.MaxBombs==3)&&(P.BombsLeft==3)&&(P.Reach==4)&&(P.MinesLeft==2)&&(P.FuseType==BOMB_NORMAL)
		&&(P.Steering==1)&&!P.HasRemote&&!P.HasFakes;
}

static void TestNewRound(void)
{
	SetStartRules();
	struct Bomber& P=G.Bombers[2];
	P={};
	P.InGame=true;
	P.Look=LOOK_DEAD;
	P.MaxBombs=8;
	P.FuseType=BOMB_LONG;
	P.Steering=-1;
	P.HasRemote=P.HasFakes=1;
	P.Kills=5;
	P.Suicides=1;
	P.Rounds=7;
	P.Team=BLUE_TEAM;
	P.Keys=6;
	P.Does.Right=true;
	StartPlayer(G,2,Rules);
	CHECK(HasStartKit(P)&&(P.X==5*32+16)&&(P.Y==6*32+16)&&(P.Look==LOOK_RIGHT)&&!P.Does.Right);
	CHECK((P.Kills==5)&&(P.Suicides==1)&&(P.Rounds==8)&&(P.Team==BLUE_TEAM)&&(P.Keys==6));
}

static void TestNewPlayer(void)
{
	SetStartRules();
	struct Bomber& P=G.Bombers[3];
	P.Kills=P.Suicides=P.Rounds=9;
	P.LastAxis=Axis::Vertical;
	AddPlayer(G,3,"Émilie",Rules);
	CHECK(HasStartKit(P)&&(P.X==7*32+16)&&(P.Y==8*32+16)&&(strcmp(P.Name,"Émilie")==0));
	CHECK((P.Kills==0)&&(P.Suicides==0)&&(P.Rounds==0)&&(P.Keys==3)&&(P.Color==3)&&(P.LastAxis==Axis::None));
	AddPlayer(G,3,"a name of more than thirty-one characters",Rules);
	CHECK(strcmp(P.Name,"a name of more than thirty-one ")==0);
}

//Each of the four has a bomb, a crate that burns and a mark of his own
static void TestPlayerLeaves(void)
{
	for(int Leaver=0;Leaver<MAX_PLAYERS;Leaver++)
	{
		SetupMatch();
		for(int p=0;p<MAX_PLAYERS;p++)
		{
			MoveTo(p,2+4*p,7);
			G.Bombers[p].Kills=10+p;
			G.Bombers[p].Color=p;
			G.Bombers[p].Keys=p;
			G.Bots[p].X=20+p;
			G.Tiles[3+4*p][1].Type=TILE_CRATE;
			PlaceBomb(G,p,BOMB_NORMAL);
			G.Blasts[p][5]={uint8_t(3+4*p),1,1,true,G.Now,17,TILE_CRATE};
			G.Tiles[3+4*p][1]={TILE_FLOOR,0,0,BLOCKED_BY_BLAST};
		}
		CountBlasts(G);
		RemovePlayer(G,Leaver);

		CHECK(G.NumPlayers==MAX_PLAYERS-1);
		for(int p=0;p<MAX_PLAYERS;p++)
		{
			const bool IsHere=p!=Leaver;
			CHECK(G.Tiles[2+4*p][7].Blocked==(IsHere?BLOCKED_BY_BOMB:0));
			CHECK(G.Tiles[3+4*p][1].Blocked==(IsHere?BLOCKED_BY_BLAST:0));
		}
		for(int p=0;p<G.NumPlayers;p++)
		{
			const int Old=p<Leaver?p:p+1;
			const Bomber& P=G.Bombers[p];
			CHECK((P.Kills==10+Old)&&(P.Keys==Old)&&(P.Color==p)&&(G.Bots[p].X==20+Old));
			CHECK((FindBomb(G,p,2+4*Old,7)==0)&&(G.NumBombs[p]==1));
			CHECK(G.Blasts[p][5].InUse&&(G.Blasts[p][5].X==3+4*Old)&&(G.NumBlasts[p]==6));
		}
		const int FREE=MAX_PLAYERS-1;
		CHECK(!G.Bombers[FREE].InGame&&!G.Bombs[FREE][0].InUse&&!G.Blasts[FREE][5].InUse);
		CHECK((G.NumBombs[FREE]==0)&&(G.NumBlasts[FREE]==0));

		//The match goes on, and the bombs of the others free their cells
		Step(400);
		for(int p=0;p<MAX_PLAYERS;p++)
		{
			CHECK((G.Tiles[2+4*p][7].Blocked==0)&&(G.Tiles[3+4*p][1].Blocked==0));
		}
	}
}

static void TestStepLength(void)
{
	CHECK((LimitStep(0.02f)==0.02f)&&(LimitStep(0.1f)==0.1f));
	CHECK((LimitStep(0.13f)==0.1f)&&(LimitStep(0)==0.0001f)); //0 would divide by 0
}

static void Kill(int Num)
{
	G.Bombers[Num].Look=LOOK_DEAD;
}

//How long after now the round ends, or 0 when it goes on
static int TimeToEnd(void)
{
	G.Events.clear();
	for(int Ms=0;Ms<10000;Ms+=10)
	{
		Step(1);
		if(CountEvents(EventType::RoundOver)!=0)
		{
			return Ms;
		}
	}
	return 0;
}

static void SetupRound(void)
{
	SetupMatch();
	Rules.EndsRounds=true;
}

static void TestLastPlayerWins(void)
{
	SetupRound();
	Kill(0);
	Kill(1);
	CHECK(TimeToEnd()==0);
	Kill(3);
	CHECK(TimeToEnd()==3000);

	SetupRound();
	for(int p=0;p<MAX_PLAYERS;p++)
		Kill(p); //Nobody wins
	CHECK(TimeToEnd()==3000);

	Rules.EndsRounds=false;
	CHECK(TimeToEnd()==0);
}

static void TestLastTeamWins(void)
{
	SetupRound();
	Rules.IsTeamPlay=true;
	G.Bombers[0].Team=G.Bombers[2].Team=RED_TEAM;
	G.Bombers[1].Team=G.Bombers[3].Team=BLUE_TEAM;
	Kill(1);
	Kill(2);
	CHECK((TimeToEnd()==0)&&(CountSides(G,Among::Living)==2));
	Kill(3);
	CHECK(TimeToEnd()==3000);
	G.Bombers[2].Look=LOOK_RIGHT; //Two of the same team
	CHECK(TimeToEnd()==3000);
	Rules.IsTeamPlay=false;
	CHECK(TimeToEnd()==0);
}

static void TestLonePlayers(void)
{
	SetupRound();
	Rules.IsTeamPlay=true;
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	CHECK((CountSides(G,Among::Players)==3)&&(CountSides(G,Among::Living)==3));
	Kill(0);
	Kill(1);
	CHECK((CountSides(G,Among::Players)==3)&&(CountSides(G,Among::Living)==2));
	CHECK(TimeToEnd()==0); //Players without a team fight each other
	Kill(2);
	CHECK(TimeToEnd()==3000);
}

static void TestPractice(void)
{
	SetupRound();
	G.NumPlayers=1;
	CHECK(TimeToEnd()==0);
	Kill(0);
	CHECK(TimeToEnd()==3000);
}

static void TestNewMatch(void)
{
	SetStartRules();
	G.Round=4;
	G.BotMovedAt=300000;
	G.Bombers[1].Rounds=4;
	StartMatch(G);
	CHECK((G.Round==0)&&(G.BotMovedAt==0)&&(G.Bombers[1].Rounds==0));
	StartRound(G,Rules);
	CHECK((G.Round==1)&&(G.Bombers[1].Rounds==1));
}

static void TestNextRound(void)
{
	SetStartRules();
	Rules.EndsRounds=true;
	Rules.SuddenDeathMs=5000;
	PlaceBomb(G,0,BOMB_NORMAL);
	Step(600);
	CHECK(G.IsSudden);
	StartRound(G,Rules);
	CHECK((G.Round==1)&&!G.IsSudden&&(G.WonAt==0)&&(G.StartedAt==G.Now)&&!G.Bombs[0][0].InUse);
	for(int p=0;p<MAX_PLAYERS;p++)
		CHECK(HasStartKit(G.Bombers[p])&&(G.Bombers[p].Look==LOOK_RIGHT));
	StartRound(G,Rules);
	CHECK(G.Round==2);
}

//A match on the default map: bombs, crates, sudden death, then the next round
static void TestWholeMatch(void)
{
	const uint8_t WEIGHTS[NUM_BONUS+1]={1,1,1,1};
	SetupRound();
	const struct MapPlan Plan=DefaultMap();
	memcpy(Rules.Starts,Plan.Starts,sizeof(Rules.Starts));
	Rules.StartBombs=Rules.StartReach=2;
	Rules.MostBombs=8;
	Rules.SuddenDeathMs=20000;
	LayMap(G,Plan);
	AddCrates(G,Rules.Starts,50,WEIGHTS);
	StartRound(G,Rules);

	int NbExploded=0;
	int NbSteps=0;
	int NbOver=0;
	for(;(NbOver==0)&&(NbSteps<4000);NbSteps++)
	{
		for(int p=0;p<MAX_PLAYERS;p++)
		{
			In.Held[p]={};
			In.Held[p].Right=NextRandom(G.Dice)%2!=0;
			In.Held[p].Down=NextRandom(G.Dice)%2!=0;
			In.Held[p].Bomb=NextRandom(G.Dice)%50==0;
		}
		Step(1);
		NbExploded+=CountEvents(EventType::BombExploded);
		NbOver+=CountEvents(EventType::RoundOver);
		G.Events.clear();
	}
	CHECK((NbExploded>0)&&(NbOver==1)&&(NbSteps<2400)); //The walls leave nobody
	StartRound(G,Rules);
	CHECK((G.Round==2)&&(CountSides(G,Among::Living)==MAX_PLAYERS));
}

static void TestDeeds(void)
{
	SetupMatch();
	struct Bomber& P=G.Bombers[0];
	P.Does.Detonator=true;
	CHECK(ChooseDeed(G,0)==Deed::None);
	P.MinesLeft=1;
	CHECK(ChooseDeed(G,0)==Deed::Mine);
	P.HasRemote=true;
	DoDeed(G,0,Deed::Bomb);
	CHECK((G.Bombs[0][0].FirstPicture==PICTURE_REMOTE)&&(ChooseDeed(G,0)==Deed::Mine)); //Too early to blow it up
	G.Now+=10;
	CHECK(ChooseDeed(G,0)==Deed::Detonator);
	P.Does.Fake=true;
	CHECK(ChooseDeed(G,0)==Deed::Detonator);
	P.Does.Detonator=false;
	CHECK(ChooseDeed(G,0)==Deed::None);
	P.HasFakes=true;
	CHECK(ChooseDeed(G,0)==Deed::FakeBomb);
	P.Does.Bomb=true;
	CHECK(ChooseDeed(G,0)==Deed::Bomb);
}

//Another computer may ask for anything
static void TestDeedsWithoutKit(void)
{
	SetupMatch();
	G.Bombers[0].BombsLeft=0;
	for(const Deed D: {Deed::None,Deed::Bomb,Deed::Detonator,Deed::Mine,Deed::FakeBomb})
	{
		DoDeed(G,0,D);
		CHECK((FindBomb(G,0,0,0)<0)&&(G.Bombers[0].MinesLeft==0)&&(G.Bombers[0].BombsLeft==0)&&G.Events.empty());
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestKeysMovePlayers);
	RUN(TestBotMoves);
	RUN(TestBombKinds);
	RUN(TestDetonatorOrMine);
	RUN(TestDiesFirst);
	RUN(TestRemote);
	RUN(TestTellsPosition);
	RUN(TestTellsTeleport);
	RUN(TestOwnMineWaits);
	RUN(TestNewRound);
	RUN(TestNewPlayer);
	RUN(TestPlayerLeaves);
	RUN(TestStepLength);
	RUN(TestLastPlayerWins);
	RUN(TestLastTeamWins);
	RUN(TestLonePlayers);
	RUN(TestPractice);
	RUN(TestNewMatch);
	RUN(TestNextRound);
	RUN(TestWholeMatch);
	RUN(TestDeeds);
	RUN(TestDeedsWithoutKit);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
