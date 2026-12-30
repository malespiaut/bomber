#include "core/match.h"
#include "core/bonus.h"
#include "core/rules.h"
#include "core/walk.h"
#include "testgame.h"

static struct GameRules Rules;
static struct StepInput In;
static int NbBotMoves;

static void WalkBotRight(int Num)
{
	NbBotMoves++;
	G.Bombers[Num].Does={};
	G.Bombers[Num].Does.Right=true;
}

static void SetupMatch(void)
{
	Setup();
	In={};
	In.MoveBot=WalkBotRight;
	NbBotMoves=0;
	Rules={};
	Rules.FuseMs=Rules.ReversedMs=1000000;
	Rules.TellMs=200;
	G.Now=1000;
	G.StepSeconds=0.01f;
}

static void Step(int NbSteps)
{
	for(int s=0;s<NbSteps;s++)
	{
		G.Now+=10;
		StepPlayers(G,In,Rules);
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
	CHECK((G.Bombers[2].X==19*32+16)&&(NbBotMoves==0));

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
	In.Held[3].Left=true;
	Step(5);
	CHECK((NbBotMoves==5)&&(G.Bombers[3].X>16));
	G.Bombers[3].Look=LOOK_DEAD;
	Step(5);
	CHECK(NbBotMoves==5);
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
	CHECK(CountAlive(G)==3);
	Step(5);
	CHECK(G.Bombers[1].Kills==1); //Only once
	G.Bombers[2].InGame=false;
	CHECK(CountAlive(G)==2);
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
	AddPlayer(G,3,"\xC9milie",Rules);
	CHECK(HasStartKit(P)&&(P.X==7*32+16)&&(P.Y==8*32+16)&&(strcmp(P.Name,"\xC9milie")==0));
	CHECK((P.Kills==0)&&(P.Suicides==0)&&(P.Rounds==0)&&(P.Keys==3)&&(P.Color==3)&&(P.LastAxis==Axis::None));
	AddPlayer(G,3,"a name of more than thirty-one characters",Rules);
	CHECK(strcmp(P.Name,"a name of more than thirty-one ")==0);
}

static void TestNextRound(void)
{
	SetStartRules();
	PlaceBomb(G,0,BOMB_NORMAL);
	G.IsSudden=true;
	G.SecondsLeft=1;
	G.Bombers[1].Look=LOOK_DEAD;
	StartRound(G,Rules);
	CHECK((G.Round==1)&&!G.IsSudden&&(G.SecondsLeft==0)&&(G.StartedAt==G.Now)&&!G.Bombs[0][0].InUse);
	for(int p=0;p<MAX_PLAYERS;p++)
		CHECK(HasStartKit(G.Bombers[p])&&(G.Bombers[p].Look==LOOK_RIGHT));
	StartRound(G,Rules);
	CHECK(G.Round==2);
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
	RUN(TestNextRound);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
