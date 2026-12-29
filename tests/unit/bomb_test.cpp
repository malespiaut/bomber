#include "core/game.h"
#include "check.h"

static struct Game G;

//Four players in the corners of a floor without walls. They have one bomb
static void Setup(void)
{
	const int COLUMNS[]={0,19,19,0};
	const int ROWS[]={0,14,0,14};
	G={};
	for(auto& Column: G.Tiles)
		for(struct Tile& T: Column)
			T.Type=TILE_FLOOR;
	G.NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		struct Bomber& P=G.Bombers[p];
		P.InGame=true;
		P.Look=LOOK_RIGHT;
		P.X=COLUMNS[p]*32+16;
		P.Y=ROWS[p]*32+16;
		P.MaxBombs=P.BombsLeft=1;
		P.Reach=2;
		P.FuseType=BOMB_NORMAL;
		P.Steering=1;
	}
}

static void MoveTo(int Num,int X,int Y)
{
	G.Bombers[Num].X=X*32+16;
	G.Bombers[Num].Y=Y*32+16;
}

static int CountEvents(EventType Type)
{
	int Nb=0;
	for(const struct Event& E: G.Events)
		Nb+=E.Type==Type;
	return Nb;
}

static void TestPlaceBomb(void)
{
	MoveTo(1,5,6);
	G.Bombers[1].Reach=3;
	PlaceBomb(G,1,BOMB_NORMAL,1000);
	const struct Bomb& B=G.Bombs[1][0];
	CHECK(B.InUse&&(B.X==5)&&(B.Y==6)&&(B.Reach==3)&&(B.LitAt==1000)&&(B.Picture==PICTURE_NORMAL));
	CHECK((G.NumBombs[1]==1)&&(G.Bombers[1].BombsLeft==0));
	CHECK(IsBlocked(G,5,6));
	CHECK((G.Events.size()==1)&&(G.Events[0].Type==EventType::BombPlaced));
	CHECK((G.Events[0].Player==1)&&(G.Events[0].Index==0));
}

static void TestNoBombLeft(void)
{
	G.Bombers[0].BombsLeft=0;
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	PlaceBomb(G,0,BOMB_REMOTE,1000);
	CHECK((G.NumBombs[0]==0)&&!IsBlocked(G,0,0)&&G.Events.empty());

	//These do not count
	PlaceBomb(G,0,BOMB_FAKE,1000);
	CHECK((G.Bombs[0][0].Reach==0)&&(G.Bombs[0][0].Picture==PICTURE_NORMAL));
	MoveTo(0,1,0);
	G.Bombers[0].MinesLeft=2;
	PlaceBomb(G,0,BOMB_MINE,1000);
	CHECK((G.Bombs[0][1].Reach==20)&&(G.Bombs[0][1].Picture==PICTURE_MINE)&&(G.Bombs[0][1].TriggerReach==4));
	CHECK((G.Bombers[0].MinesLeft==1)&&(G.Bombers[0].BombsLeft==0)&&(G.NumBombs[0]==2));
}

static void TestOneBombOnCell(void)
{
	G.Bombers[0].BombsLeft=2;
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	CHECK((G.NumBombs[0]==1)&&(G.Bombers[0].BombsLeft==1));
}

static void TestFuses(void)
{
	const uint8_t KINDS[]={BOMB_LONG,BOMB_NORMAL,BOMB_SHORT,BOMB_REMOTE};
	const uint8_t PICTURES[]={PICTURE_LONG,PICTURE_NORMAL,PICTURE_SHORT,PICTURE_REMOTE};
	G.Bombers[0].BombsLeft=4;
	for(int k=0;k<4;k++)
	{
		MoveTo(0,k,0);
		PlaceBomb(G,0,KINDS[k],1000);
		CHECK((G.Bombs[0][k].Picture==PICTURES[k])&&(G.Bombs[0][k].FirstPicture==PICTURES[k]));
	}
}

static void TestTooManyBombs(void)
{
	for(struct Bomb& B: G.Bombs[0])
		B.InUse=true;
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	CHECK((G.Bombers[0].BombsLeft==1)&&!IsBlocked(G,0,0)&&G.Events.empty());

	//The place of an old bomb is used again
	G.Bombs[0][7].InUse=false;
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	CHECK(G.Bombs[0][7].InUse&&(CountEvents(EventType::BombPlaced)==1)&&(G.Events[0].Index==7));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestPlaceBomb);
	RUN(TestNoBombLeft);
	RUN(TestOneBombOnCell);
	RUN(TestFuses);
	RUN(TestTooManyBombs);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
