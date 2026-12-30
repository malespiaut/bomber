#include "core/botview.h"
#include "core/bonus.h"
#include "core/rules.h"
#include "testgame.h"

static struct GameRules Rules;

//Two players: the bot is number 0
static void SetupBot(int X,int Y,int EnemyX,int EnemyY)
{
	G.NumPlayers=2;
	MoveTo(0,X,Y);
	MoveTo(1,EnemyX,EnemyY);
	Rules={};
	Rules.KillPoints=3;
	Rules.SuicidePoints=1;
	G.Now=1000;
}

static void LayBomb(int Num,int b,int X,int Y,int Picture,int Reach)
{
	struct Bomb& B=G.Bombs[Num][b];
	B={};
	B.InUse=true;
	B.Picture=B.FirstPicture=Picture;
	B.X=X;
	B.Y=Y;
	B.Reach=Reach;
	G.Tiles[X][Y].Blocked|=BLOCKED_BY_BOMB;
	CountBombs(G);
}

static struct BotView Look(void)
{
	return LookAround(G,0,Rules);
}

static void TestNearIsBest(void)
{
	SetupBot(5,5,19,14);
	G.Bombers[1].InGame=false;
	const struct BotView V=Look();
	CHECK((V.Num==0)&&(V.X==5)&&(V.Y==5));
	CHECK((V.Cells[5][5].Interest==0)&&(V.Cells[6][5].Interest==-1)&&(V.Cells[3][9].Interest==-6));
	CHECK((V.Cells[0][0].Danger==NO_DANGER)&&!V.Cells[0][0].HasTarget&&!V.Cells[0][0].IsBlocked);
}

static void TestTargets(void)
{
	SetupBot(15,12,5,5);
	G.Bombers[0].Reach=3;
	G.Tiles[4][5].Type=TILE_WALL;
	for(int Team=0;Team<2;Team++)
	{
		Rules.IsTeamPlay=Team;
		G.Bombers[0].Team=Team?RED_TEAM:VOID_TEAM;
		G.Bombers[1].Team=Team?BLUE_TEAM:VOID_TEAM;
		const struct BotView V=Look();
		CHECK(V.Cells[5][5].HasTarget&&V.Cells[6][5].HasTarget&&V.Cells[8][5].HasTarget);
		CHECK(!V.Cells[9][5].HasTarget&&!V.Cells[3][5].HasTarget);
		CHECK(V.Cells[5][2].HasTarget&&!V.Cells[5][1].HasTarget);
		CHECK(V.Cells[5][8].HasTarget&&!V.Cells[5][9].HasTarget);
		CHECK((V.Cells[6][5].Interest==15-9-7)&&(V.Cells[5][5].Interest==2*15-10-7));
	}

	//Not for a player of its own team
	G.Bombers[1].Team=RED_TEAM;
	CHECK(!Look().Cells[6][5].HasTarget);
	G.Bombers[1].Team=BLUE_TEAM;
	G.Bombers[1].Look=LOOK_DEAD;
	CHECK(!Look().Cells[6][5].HasTarget);
}

static void TestCrates(void)
{
	SetupBot(5,5,19,14);
	G.Bombers[1].InGame=false;
	G.Bombers[0].Reach=2;
	G.Tiles[8][5].Type=TILE_CRATE;
	G.Tiles[7][6].Type=TILE_CRATE;
	const struct BotView V=Look();
	CHECK((V.Cells[7][5].Interest==2*9-2)&&(V.Cells[6][5].Interest==9-1)&&(V.Cells[5][5].Interest==0));
	CHECK(V.Cells[7][5].HasTarget&&!V.Cells[5][5].HasTarget&&V.Cells[8][5].HasTarget);
	CHECK(V.Cells[8][5].IsBlocked&&!V.Cells[7][5].IsBlocked);
}

static void TestBonuses(void)
{
	SetupBot(5,5,19,14);
	G.Bombers[1].InGame=false;
	G.Tiles[6][5].Bonus=BONUS_LONGEST_BLAST;
	G.Tiles[4][5].Bonus=BONUS_MORE_MINES; //Bots do not use them
	G.Tiles[5][6].Bonus=BONUS_BLOW_UP_ALL;
	const struct BotView V=Look();
	CHECK((V.Cells[6][5].Interest==45-1)&&(V.Cells[4][5].Interest==-1));
	CHECK((V.Cells[5][6].Interest<-9000)&&V.Cells[5][6].IsBlocked);
	CHECK(CanEnter(V,1,0)&&CanEnter(V,-1,0)&&!CanEnter(V,0,1));
}

static void TestDangers(void)
{
	SetupBot(5,5,19,14);
	LayBomb(1,0,10,5,PICTURE_NORMAL,2);
	struct BotView V=Look();
	CHECK((V.Cells[10][5].Danger==7)&&(V.Cells[12][5].Danger==7)&&(V.Cells[10][3].Danger==7));
	CHECK((V.Cells[13][5].Danger==NO_DANGER)&&(V.Cells[11][6].Danger==NO_DANGER)&&V.Cells[10][5].HasBomb);
	CHECK(V.Cells[11][5].Interest<V.Cells[12][5].Interest); //Far from it is better

	G.Bombs[1][0].Picture=PICTURE_LAST;
	CHECK(Look().Cells[11][5].Danger==1);
	G.Bombs[1][0].Picture=PICTURE_LONG;
	CHECK(Look().Cells[11][5].Danger==12);
	G.Bombs[1][0].MustExplode=1;
	CHECK(Look().Cells[11][5].Danger==BURNS_NOW);

	LayBomb(1,0,10,5,PICTURE_REMOTE,2);
	CHECK(Look().Cells[11][5].Danger==BURNS_SOON);
	G.Bombers[1].Look=LOOK_DEAD; //Nobody will set it off
	CHECK(Look().Cells[11][5].Danger==BURNS_LATE);
	LayBomb(0,0,10,5,PICTURE_REMOTE,2);
	G.Bombs[1][0].InUse=false;
	CHECK(Look().Cells[11][5].Danger==BURNS_SOON+1);
}

static void TestDangerOfMate(void)
{
	SetupBot(5,5,19,14);
	Rules.IsTeamPlay=true;
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	LayBomb(1,0,10,5,PICTURE_LAST,2);
	CHECK(Look().Cells[11][5].Danger==BURNS_LATE);
	LayBomb(0,0,10,9,PICTURE_LAST,2);
	CHECK(Look().Cells[11][9].Danger==1);

	G.NumBlasts[0]=G.NumBlasts[1]=1;
	G.Blasts[0][0]={1,1,0,true,0,0,true,TILE_FLOOR};
	G.Blasts[1][0]={2,2,0,true,0,0,true,TILE_FLOOR};
	CHECK((Look().Cells[1][1].Danger==BURNS_NOW)&&(Look().Cells[2][2].Danger==NO_DANGER));
	Rules.IsTeamPlay=false;
	CHECK((Look().Cells[1][1].Danger==BURNS_NOW)&&(Look().Cells[2][2].Danger==BURNS_NOW));
}

//A slow bomb burns with the fast one that hits it
static void TestDangerOfChain(void)
{
	SetupBot(5,5,19,14);
	LayBomb(0,0,10,5,PICTURE_LONG,2);
	LayBomb(1,0,8,5,PICTURE_LAST,2);
	struct BotView V=Look();
	CHECK((V.Cells[12][5].Danger==1)&&(V.Cells[10][5].Danger==1)&&(V.Cells[6][5].Danger==1));
	G.Bombs[1][0].Reach=1; //Too short
	const struct BotView Next=Look();
	CHECK((Next.Cells[12][5].Danger==12)&&(Next.Cells[9][5].Danger==1)&&(Next.Cells[6][5].Danger==NO_DANGER));

	G.Tiles[0][0].Bonus=BONUS_BLOW_UP_ALL; //Somebody may take it
	const struct BotView Last=Look();
	CHECK((Last.Cells[12][5].Danger==BURNS_SOON)&&(Last.Cells[8][5].Danger==BURNS_SOON));
}

static void TestCluster(void)
{
	const int SIDE=7;
	SetupBot(5,5,19,14);
	for(int b=0;b<SIDE*SIDE;b++)
		LayBomb(0,b,5+b%SIDE,5+b/SIDE,b==0?PICTURE_REMOTE:PICTURE_NORMAL,3);
	struct BotView V=Look();
	ImagineBlast(V,0,0);
	for(int c=0;c<SIDE*SIDE;c++)
		CHECK(V.Cells[5+c%SIDE][5+c/SIDE].IsHit&&V.Cells[5+c%SIDE][5+c/SIDE].HasBomb);
	CHECK(V.Cells[2][5].IsHit&&!V.Cells[1][5].IsHit&&V.Cells[14][11].IsHit&&!V.Cells[15][11].IsHit);
}

//The second bomb is of another player, and a wall stops it below
static void TestImaginedChain(void)
{
	SetupBot(0,0,19,14);
	LayBomb(0,0,5,5,PICTURE_REMOTE,2);
	LayBomb(1,0,7,5,PICTURE_NORMAL,1);
	G.Tiles[7][6].Type=TILE_WALL;
	struct BotView V=Look();
	ImagineBlast(V,0,0);
	int NbHit=0;
	for(const auto& Column: V.Cells)
		for(const struct BotCell& C: Column)
			NbHit+=C.IsHit;
	CHECK(NbHit==8+4); //7,6 is counted: the wall itself is hit
	CHECK((V.Cells[8][5].HitBy==1)&&(V.Cells[3][5].HitBy==0));
}

static void TestUsefulBlast(void)
{
	SetupBot(5,5,7,5);
	LayBomb(0,0,6,5,PICTURE_REMOTE,2);
	Rules.IsTeamPlay=true;
	G.Bombers[0].Team=RED_TEAM;
	G.Bombers[1].Team=BLUE_TEAM;
	CHECK(IsBlastUseful(Look(),0)); //3 points for the enemy, 1 lost
	G.Bombers[1].Team=RED_TEAM;
	CHECK(!IsBlastUseful(Look(),0));
	MoveTo(0,0,0);
	CHECK(IsBlastUseful(Look(),0)); //It costs nothing

	//The bomb of the enemy would kill him, or give him the kill
	Rules.IsTeamPlay=false;
	SetupBot(0,0,11,5);
	LayBomb(1,0,8,5,PICTURE_NORMAL,3);
	CHECK(IsBlastUseful(Look(),0));
	MoveTo(0,8,7);
	MoveTo(1,19,14);
	CHECK(!IsBlastUseful(Look(),0));
}

static void TestCanEnter(void)
{
	SetupBot(5,5,19,14);
	LayBomb(1,0,8,5,PICTURE_SHORT-1,2); //Burns 6,5 and 7,5 in 4 pictures
	struct BotView V=Look();
	CHECK((V.Cells[6][5].Danger==4)&&!CanEnter(V,1,0)&&CanEnter(V,-1,0)&&CanEnter(V,0,1));
	G.Bombs[1][0].Picture=PICTURE_NORMAL; //Enough time to pass
	CHECK(CanEnter(Look(),1,0));
	G.Bombs[1][0].Picture=PICTURE_NORMAL+1;
	CHECK(!CanEnter(Look(),1,0));

	//In danger itself, it may stay in the same danger, but not go to a worse one
	MoveTo(0,6,5);
	CHECK(CanEnter(Look(),1,0));
	G.Bombs[1][0].Picture=PICTURE_SHORT;
	LayBomb(1,1,6,8,PICTURE_LAST,2);
	const struct BotView Next=Look();
	CHECK((Next.Cells[6][5].Danger==3)&&(Next.Cells[6][6].Danger==1)&&!CanEnter(Next,0,1)&&CanEnter(Next,1,0)&&CanEnter(Next,0,-1));

	G.Tiles[6][4].Type=TILE_WALL;
	LayBomb(0,0,5,5,PICTURE_LONG,1);
	const struct BotView Last=Look();
	CHECK(!CanEnter(Last,0,-1)&&!CanEnter(Last,-1,0));
}

//Walls on both sides of row 5, from column 5 on
static void LayCorridor(int Length)
{
	for(int x=5;x<5+Length;x++)
		G.Tiles[x][4].Type=G.Tiles[x][6].Type=TILE_WALL;
}

static void TestDeadEnds(void)
{
	SetupBot(5,5,19,14);
	LayCorridor(4);
	struct BotView V=Look();
	CHECK(!IsDeadEnd(V,5,5,1,0,2)); //Burns 6 and 7, but not 8
	CHECK(!IsDeadEnd(V,5,5,1,0,4)); //Beside 9
	CHECK(!IsDeadEnd(V,5,5,-1,0,2)&&IsDeadEnd(V,5,5,0,1,2)&&IsDeadEnd(V,5,5,0,-1,2));
	CHECK(!IsDeadEnd(V,5,5,0,1,0)); //A fake bomb

	G.Tiles[8][5].Type=TILE_CRATE;
	CHECK(IsDeadEnd(Look(),5,5,1,0,2)&&IsDeadEnd(Look(),5,5,1,0,4));
	CHECK(IsDeadEnd(Look(),0,0,-1,0,1));
}

static void TestUsefulBomb(void)
{
	SetupBot(5,5,9,5);
	G.Bombers[0].Reach=4;
	LayCorridor(6);
	CHECK(IsBombUseful(Look(),0,0)&&IsBombUseful(Look(),-1,0)&&!IsBombUseful(Look(),0,1));
	G.Bombers[0].BombsLeft=0;
	CHECK(!IsBombUseful(Look(),0,0));
	G.Bombers[0].BombsLeft=1;
	G.Bombers[0].Reach=3; //Too far from the enemy
	CHECK(!IsBombUseful(Look(),0,0));
	G.Bombers[0].Reach=4;
	G.Tiles[4][5].Type=G.Tiles[8][5].Type=TILE_CRATE; //No way out
	CHECK(!IsBombUseful(Look(),0,0));
	G.Tiles[8][5].Type=TILE_FLOOR;
	G.Tiles[10][5].Type=TILE_WALL;
	CHECK(!IsBombUseful(Look(),0,0)&&Look().Cells[5][5].HasTarget);
}

static void TestWaysEqual(void)
{
	SetupBot(5,5,19,14);
	CHECK(AreWaysEqual(Look()));
	G.Tiles[5][4].Bonus=BONUS_NUCLEAR;
	CHECK(!AreWaysEqual(Look()));
	G.Tiles[5][4].Bonus=0;
	MoveTo(0,0,5); //One way less
	CHECK(!AreWaysEqual(Look()));

	//As interesting, but it burns
	MoveTo(0,5,5);
	struct BotView V=Look();
	V.Cells[4][5].Danger=BURNS_LATE;
	CHECK(!AreWaysEqual(V));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestNearIsBest);
	RUN(TestTargets);
	RUN(TestCrates);
	RUN(TestBonuses);
	RUN(TestDangers);
	RUN(TestDangerOfMate);
	RUN(TestDangerOfChain);
	RUN(TestCluster);
	RUN(TestImaginedChain);
	RUN(TestUsefulBlast);
	RUN(TestCanEnter);
	RUN(TestDeadEnds);
	RUN(TestUsefulBomb);
	RUN(TestWaysEqual);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
