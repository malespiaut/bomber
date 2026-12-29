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

//A bomb of player 1 in the middle, already lit
static void LayBomb(int X,int Y,int Reach)
{
	MoveTo(0,X,Y);
	G.Bombers[0].MaxBombs++;
	G.Bombers[0].BombsLeft++;
	G.Bombers[0].Reach=Reach;
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	MoveTo(0,0,0);
	G.Events.clear();
}

static bool HasBlast(int X,int Y)
{
	for(const auto& OfPlayer: G.Blasts)
		for(const struct Blast& B: OfPlayer)
			if(B.InUse&&(B.X==X)&&(B.Y==Y))
				return true;
	return false;
}

static int CountAllBlasts(void)
{
	int Nb=0;
	for(int x=0;x<BOARD_WIDTH;x++)
		for(int y=0;y<BOARD_HEIGHT;y++)
			Nb+=HasBlast(x,y);
	return Nb;
}

static void TestFuseTimes(void)
{
	const uint8_t KINDS[]={BOMB_LONG,BOMB_NORMAL,BOMB_SHORT};
	const uint32_t TIMES[]={6000,3500,1500};
	for(int k=0;k<3;k++)
	{
		Setup();
		PlaceBomb(G,0,KINDS[k],1000);
		BurnBombs(G,1000+TIMES[k]-1);
		CHECK(G.Bombs[0][0].InUse&&(G.Bombs[0][0].Picture==PICTURE_LAST));
		BurnBombs(G,1000+TIMES[k]);
		CHECK(!G.Bombs[0][0].InUse&&!IsBlocked(G,0,0)&&(G.Bombers[0].BombsLeft==1));
		CHECK(HasBlast(0,0)&&(CountEvents(EventType::BombExploded)==1));
	}
}

static void TestBlastReach(void)
{
	LayBomb(10,7,2);
	ExplodeBomb(G,0,0,5000);
	CHECK(CountAllBlasts()==9);
	CHECK(HasBlast(8,7)&&HasBlast(12,7)&&HasBlast(10,5)&&HasBlast(10,9));
	CHECK(G.Blasts[0][0].IsCentre&&!G.Blasts[0][1].IsCentre);

	//The edges of the board
	Setup();
	LayBomb(0,0,20);
	ExplodeBomb(G,0,0,5000);
	CHECK(CountAllBlasts()==BOARD_WIDTH+BOARD_HEIGHT-1);
}

static void TestWallsStopBlast(void)
{
	LayBomb(10,7,5);
	G.Tiles[8][7].Type=TILE_WALL;
	G.Tiles[11][7].Type=TILE_WALL;
	G.Tiles[10][5].Type=TILE_WALL;
	G.Tiles[10][8].Type=TILE_WALL;
	ExplodeBomb(G,0,0,5000);
	CHECK((CountAllBlasts()==3)&&HasBlast(9,7)&&HasBlast(10,7)&&HasBlast(10,6));
	CHECK((G.Tiles[8][7].Type==TILE_WALL)&&(CountEvents(EventType::TileChanged)==0));
}

//Two crates on each side: only the nearest goes
static void TestFirstCrates(void)
{
	const int DX[]={-1,1,0,0};
	const int DY[]={0,0,-1,1};
	LayBomb(10,7,5);
	for(int d=0;d<4;d++)
		for(int n=2;n<=3;n++)
		{
			G.Tiles[10+n*DX[d]][7+n*DY[d]].Type=TILE_CRATE;
			G.Tiles[10+n*DX[d]][7+n*DY[d]].Bonus=4;
		}
	ExplodeBomb(G,0,0,5000);
	CHECK((CountAllBlasts()==9)&&(CountEvents(EventType::TileChanged)==4)&&(CountEvents(EventType::BonusBurnt)==0));
	for(int d=0;d<4;d++)
	{
		const struct Tile& Near=G.Tiles[10+2*DX[d]][7+2*DY[d]];
		CHECK((Near.Type==TILE_FLOOR)&&(Near.Bonus==4)&&(Near.Blocked==BLOCKED_BY_BLAST));
		CHECK(G.Tiles[10+3*DX[d]][7+3*DY[d]].Type==TILE_CRATE);
	}

	//The other blasts end first
	BurnBlasts(G,5000+90+4*17);
	CHECK((CountAllBlasts()==4)&&IsBlocked(G,8,7));
	BurnBlasts(G,5000+90+6*17-1);
	CHECK((CountAllBlasts()==4)&&IsBlocked(G,8,7));
	BurnBlasts(G,5000+90+6*17);
	CHECK((CountAllBlasts()==0)&&!IsBlocked(G,8,7)&&(G.Tiles[8][7].Bonus==4));
}

static void TestBlastTime(void)
{
	LayBomb(10,7,2);
	ExplodeBomb(G,0,0,5000);
	G.Events.clear();
	BurnBlasts(G,5000+90-1);
	CHECK((G.Blasts[0][0].Picture==0)&&(CountAllBlasts()==9));
	BurnBlasts(G,5000+90+4*17-1);
	CHECK((G.Blasts[0][0].Picture==3)&&(CountAllBlasts()==9)&&(CountEvents(EventType::CrossMoved)==0));
	BurnBlasts(G,5000+90+4*17);
	CHECK((CountAllBlasts()==0)&&(CountEvents(EventType::CrossMoved)==1));
}

static void TestBlastBurnsBonus(void)
{
	LayBomb(10,7,3);
	G.Tiles[11][7].Bonus=4;
	G.Tiles[12][7].Bonus=5;
	ExplodeBomb(G,0,0,5000);
	CHECK((G.Tiles[11][7].Bonus==0)&&(G.Tiles[12][7].Bonus==0)&&HasBlast(13,7));
	CHECK((CountEvents(EventType::BonusBurnt)==2)&&(CountEvents(EventType::TileChanged)==2));
}

static void TestChain(void)
{
	LayBomb(5,7,3);
	MoveTo(1,8,7);
	PlaceBomb(G,1,BOMB_NORMAL,4000);
	MoveTo(2,10,7); //Only the second bomb reaches it
	PlaceBomb(G,2,BOMB_REMOTE,4000);
	MoveTo(3,5,11); //Out of reach
	PlaceBomb(G,3,BOMB_NORMAL,4000);

	BurnBombs(G,4500);
	CHECK(!G.Bombs[0][0].InUse&&G.Bombs[1][0].InUse&&G.Bombs[2][0].InUse);
	CHECK(!HasBlast(8,7)); //The bomb stops the blast
	BurnBombs(G,4510);
	CHECK(!G.Bombs[1][0].InUse&&G.Bombs[2][0].InUse);
	BurnBombs(G,4520);
	CHECK(!G.Bombs[2][0].InUse&&G.Bombs[3][0].InUse);

	//Each bomb keeps its owner
	CHECK((G.NumBlasts[0]>0)&&(G.NumBlasts[1]>0)&&(G.NumBlasts[2]>0)&&(G.NumBlasts[3]==0));
	for(int p=0;p<3;p++)
		CHECK(G.Bombers[p].BombsLeft==G.Bombers[p].MaxBombs);
}

//The first bomb comes later in the list than the one that it hits
static void TestChainBackwards(void)
{
	MoveTo(0,8,7);
	PlaceBomb(G,0,BOMB_REMOTE,4000);
	MoveTo(1,7,7);
	PlaceBomb(G,1,BOMB_NORMAL,1000);
	BurnBombs(G,4500);
	CHECK(G.Bombs[0][0].InUse&&!G.Bombs[1][0].InUse);
	BurnBombs(G,4510);
	CHECK(G.Bombs[0][0].InUse&&(G.Bombs[0][0].Picture==PICTURE_LAST));
	BurnBombs(G,4520);
	CHECK(!G.Bombs[0][0].InUse);
}

static void TestBlastsMeet(void)
{
	LayBomb(5,7,1);
	LayBomb(7,7,1);
	ExplodeBomb(G,0,0,5000);
	BurnBlasts(G,5100);
	ExplodeBomb(G,0,1,5100);
	CHECK(G.NumBlasts[0]==9); //They share 6,7
	BurnBlasts(G,5000+90+4*17);
	CHECK((CountAllBlasts()==5)&&HasBlast(6,7)&&!HasBlast(5,7));
}

static void TestTooManyBlasts(void)
{
	LayBomb(10,7,5);
	G.Tiles[11][7].Type=TILE_CRATE;
	for(struct Blast& B: G.Blasts[0])
		B={0,0,0,true,5000,17,false,TILE_FLOOR};
	ExplodeBomb(G,0,0,5000);
	CHECK(!G.Bombs[0][0].InUse&&(CountAllBlasts()==1)&&(G.Tiles[11][7].Type==TILE_CRATE));
}

static void TestFakeAndMine(void)
{
	PlaceBomb(G,0,BOMB_FAKE,1000);
	BurnBombs(G,4500);
	CHECK((CountAllBlasts()==1)&&HasBlast(0,0)&&(G.Bombers[0].BombsLeft==1));

	BurnBlasts(G,5000);
	MoveTo(0,5,5);
	PlaceBomb(G,0,BOMB_MINE,5000);
	BurnBombs(G,9000);
	CHECK(G.Bombs[0][0].Picture==PICTURE_MINE);
	BurnBombs(G,9001);
	CHECK(G.Bombs[0][0].Picture==PICTURE_MINE+1);
	BurnBombs(G,1000000);
	CHECK(G.Bombs[0][0].InUse&&(G.Bombs[0][0].Picture==PICTURE_MINE+1));
	ExplodeBomb(G,0,0,1000000);
	CHECK((CountAllBlasts()==BOARD_WIDTH+BOARD_HEIGHT-1)&&(G.Bombers[0].BombsLeft==1));
}

//The clock starts again at 0 after 49 days
static void TestClockWraps(void)
{
	PlaceBomb(G,0,BOMB_NORMAL,0xffffff00);
	BurnBombs(G,0xffffff00u+3499);
	CHECK(G.Bombs[0][0].InUse);
	BurnBombs(G,0xffffff00u+3500);
	CHECK(!G.Bombs[0][0].InUse);
}

static void TestDetonator(void)
{
	CHECK(!UseDetonator(G,0,1000));

	const uint32_t TIMES[]={3000,2000,4000};
	G.Bombers[0].BombsLeft=4;
	for(int b=0;b<3;b++)
	{
		MoveTo(0,4*b,7);
		PlaceBomb(G,0,BOMB_REMOTE,TIMES[b]);
	}
	MoveTo(0,12,7);
	PlaceBomb(G,0,BOMB_NORMAL,1000);
	MoveTo(1,16,7);
	PlaceBomb(G,1,BOMB_REMOTE,1000);
	G.Events.clear();

	CHECK(OldestRemoteBomb(G,0,5000)==1);
	CHECK(UseDetonator(G,0,5000));
	CHECK(G.Bombs[0][0].InUse&&!G.Bombs[0][1].InUse&&G.Bombs[0][2].InUse&&G.Bombs[1][0].InUse);
	const struct Event& E=G.Events[0];
	CHECK((E.Type==EventType::BombSetOff)&&(E.Player==0)&&(E.Other==0)&&(E.X==4)&&(E.Y==7));
	CHECK(UseDetonator(G,0,5000)&&!G.Bombs[0][0].InUse);
	CHECK(UseDetonator(G,0,5000)&&!G.Bombs[0][2].InUse);
	CHECK(!UseDetonator(G,0,5000)&&G.Bombs[0][3].InUse);
}

static void TestFreeDistance(void)
{
	CHECK((FreeDistance(G,5,5,5,5)==0)&&(FreeDistance(G,5,5,9,5)==4)&&(FreeDistance(G,5,9,5,5)==4));
	CHECK(FreeDistance(G,5,5,6,6)==NO_FREE_WAY);
	G.Tiles[5][5].Blocked=G.Tiles[9][5].Blocked=BLOCKED_BY_BOMB; //The two ends
	CHECK(FreeDistance(G,5,5,9,5)==4);
	G.Tiles[7][5].Type=TILE_CRATE;
	CHECK(FreeDistance(G,5,5,9,5)==NO_FREE_WAY);
}

static void TestMines(void)
{
	MoveTo(0,10,7);
	G.Bombers[0].MinesLeft=1;
	PlaceBomb(G,0,BOMB_MINE,1000);
	G.Events.clear();
	MoveTo(1,14,7);
	TriggerMines(G,1,2000);
	CHECK(G.Bombs[0][0].InUse); //Not ready

	BurnBombs(G,6000);
	MoveTo(1,15,7);
	TriggerMines(G,1,6000);
	CHECK(G.Bombs[0][0].InUse); //Too far
	MoveTo(1,11,8);
	TriggerMines(G,1,6000);
	CHECK(G.Bombs[0][0].InUse); //Not in line
	MoveTo(1,14,7);
	G.Tiles[12][7].Type=TILE_WALL;
	TriggerMines(G,1,6000);
	CHECK(G.Bombs[0][0].InUse); //Hidden

	G.Tiles[12][7].Type=TILE_FLOOR;
	G.Events.clear();
	TriggerMines(G,1,6000);
	CHECK(!G.Bombs[0][0].InUse&&HasBlast(14,7));
	const struct Event& E=G.Events[0];
	CHECK((E.Type==EventType::BombSetOff)&&(E.Player==1)&&(E.Other==0)&&(E.X==10)&&(E.Y==7));
}

static void TestOwnMine(void)
{
	G.Bombers[0].MinesLeft=1;
	PlaceBomb(G,0,BOMB_MINE,1000);
	BurnBombs(G,6000);
	TriggerMines(G,0,6000);
	CHECK(!G.Bombs[0][0].InUse);
}

static void TestAddBomb(void)
{
	struct Bomb New={};
	New.X=19;
	New.Y=14;
	New.PictureMs=500;
	CHECK(AddBomb(G,1,3,New));
	CHECK(G.Bombs[1][3].InUse&&(G.NumBombs[1]==4)&&IsBlocked(G,19,14)&&G.Events.empty());
	CHECK((FindBomb(G,1,19,14)==3)&&(FindBomb(G,1,18,14)==-1)&&(FindBomb(G,0,19,14)==-1));

	//This place is taken here
	New.X=18;
	CHECK(AddBomb(G,1,3,New)&&(FindBomb(G,1,18,14)==0)&&(FindBomb(G,1,19,14)==3));

	for(struct Bomb& B: G.Bombs[1])
		B.InUse=true;
	New.X=17;
	CHECK(!AddBomb(G,1,3,New)&&!IsBlocked(G,17,14));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestPlaceBomb);
	RUN(TestNoBombLeft);
	RUN(TestOneBombOnCell);
	RUN(TestFuses);
	RUN(TestTooManyBombs);
	RUN(TestFuseTimes);
	RUN(TestBlastReach);
	RUN(TestWallsStopBlast);
	RUN(TestFirstCrates);
	RUN(TestBlastTime);
	RUN(TestBlastBurnsBonus);
	RUN(TestChain);
	RUN(TestChainBackwards);
	RUN(TestBlastsMeet);
	RUN(TestTooManyBlasts);
	RUN(TestFakeAndMine);
	RUN(TestClockWraps);
	RUN(TestDetonator);
	RUN(TestFreeDistance);
	RUN(TestMines);
	RUN(TestOwnMine);
	RUN(TestAddBomb);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
