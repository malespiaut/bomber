#include "core/walk.h"
#include <cmath>
#include "core/bonus.h"
#include "core/rules.h"
#include "testgame.h"

static const float STEP=0.01f;
static const float STEP_PIXELS=2.88f; //At full speed

static const int DX[]={1,-1,0,0};
static const int DY[]={0,0,1,-1};
static const uint8_t LOOKS[]={LOOK_RIGHT,LOOK_LEFT,LOOK_DOWN,LOOK_UP};

static void Walk(int Num,int Right,int Down,int NbSteps)
{
	const struct GameRules Rules={};
	for(int s=0;s<NbSteps;s++)
	{
		G.StepSeconds=STEP;
		G.Now+=10;
		WalkPlayer(G,Num,WALK_SPEED*Right,WALK_SPEED*Down,Rules);
	}
}

static bool IsAt(int Num,float X,float Y)
{
	return (fabsf(G.Bombers[Num].X-X)<0.01f)&&(fabsf(G.Bombers[Num].Y-Y)<0.01f);
}

//In the middle of the cell, or half a pixel away
static bool IsInCell(int Num,int X,int Y)
{
	return (fabsf(G.Bombers[Num].X-(X*32+16))<=0.5f)&&(fabsf(G.Bombers[Num].Y-(Y*32+16))<=0.5f);
}

static void TestSpeed(void)
{
	for(int d=0;d<4;d++)
	{
		MoveTo(0,10,7);
		Walk(0,DX[d],DY[d],10);
		CHECK(IsAt(0,10*32+16+10*STEP_PIXELS*DX[d],7*32+16+10*STEP_PIXELS*DY[d]));
		CHECK(G.Bombers[0].Look==LOOKS[d]);
	}
	MoveTo(0,10,7);
	Walk(0,0,0,10);
	CHECK(IsAt(0,10*32+16,7*32+16));
}

static void TestBlocked(void)
{
	for(int d=0;d<4;d++)
		for(int Kind=0;Kind<4;Kind++)
		{
			Setup();
			struct Tile& T=G.Tiles[10+2*DX[d]][7+2*DY[d]];
			if(Kind==0)
				T.Type=TILE_WALL;
			if(Kind==1)
				T.Type=TILE_CRATE;
			if(Kind==2)
				T.Blocked=BLOCKED_BY_BOMB;
			if(Kind==3)
				T.Blocked=BLOCKED_BY_BLAST;
			MoveTo(0,10,7);
			Walk(0,DX[d],DY[d],50);

			//The last step can end a little after the middle
			const float X=(G.Bombers[0].X-((10+DX[d])*32+16))*DX[d];
			const float Y=(G.Bombers[0].Y-((7+DY[d])*32+16))*DY[d];
			CHECK((X>=-0.5f)&&(X<STEP_PIXELS)&&(Y>=-0.5f)&&(Y<STEP_PIXELS));
			CHECK(G.Bombers[0].Look==LOOKS[d]);
		}
}

static void TestLeavesOwnBomb(void)
{
	MoveTo(0,10,7);
	PlaceBomb(G,0,BOMB_NORMAL);
	Walk(0,1,0,50);
	CHECK(G.Bombers[0].X>12*32);
	Walk(0,-1,0,100);
	CHECK(TileOf(G.Bombers[0].X)==11); //He can not come back
}

static void TestBoardEdges(void)
{
	for(int d=0;d<4;d++)
	{
		MoveTo(0,10,7);
		Walk(0,DX[d],DY[d],200);
		CHECK(IsInCell(0,DX[d]==0?10:DX[d]>0?19:0,DY[d]==0?7:DY[d]>0?14:0));
	}
}

//The only way down is in column 10
static void TestCorner(void)
{
	for(int x=0;x<BOARD_WIDTH;x++)
		if(x!=10)
			G.Tiles[x][8].Type=TILE_WALL;

	const float OFFSETS[]={-15,-7,-1,1,7,15}; //Early and late
	for(float Offset: OFFSETS)
	{
		MoveTo(0,10,7);
		G.Bombers[0].X+=Offset;
		Walk(0,0,1,1);
		CHECK(G.Bombers[0].Y==7*32+16); //First to the middle
		CHECK(IsAt(0,10*32+16+(fabsf(Offset)<STEP_PIXELS?0:Offset-copysignf(STEP_PIXELS,Offset)),7*32+16));
		Walk(0,0,1,20);
		CHECK((G.Bombers[0].Y>8*32)&&(fabsf(G.Bombers[0].X-(10*32+16))<=0.5f));
	}

	//Too early: this is another cell
	MoveTo(0,9,7);
	Walk(0,0,1,20);
	CHECK(IsInCell(0,9,7));
}

static void TestTwoKeys(void)
{
	G.Bombers[0].LastAxis=Axis::Horizontal;
	MoveTo(0,10,7);
	Walk(0,1,1,5);
	CHECK(IsAt(0,10*32+16+5*STEP_PIXELS,7*32+16));
	G.Bombers[0].LastAxis=Axis::Vertical;
	MoveTo(0,10,7);
	Walk(0,1,1,5);
	CHECK(IsAt(0,10*32+16,7*32+16+5*STEP_PIXELS));

	//The last one leads into a wall
	G.Tiles[10][8].Type=TILE_WALL;
	MoveTo(0,10,7);
	Walk(0,1,1,5);
	CHECK(IsAt(0,10*32+16+5*STEP_PIXELS,7*32+16));
}

static void TestPictures(void)
{
	MoveTo(0,2,7);
	G.Bombers[0].Look=LOOK_LEFT;
	G.Bombers[0].Sprite=3;
	G.Now=1000;
	Walk(0,1,0,1);
	CHECK((G.Bombers[0].Look==LOOK_RIGHT)&&(G.Bombers[0].Sprite==0));
	for(int n=1;n<=10;n++)
	{
		G.Now=1000+80*n-10; //Walk adds 10
		Walk(0,1,0,1);
		CHECK(G.Bombers[0].Sprite==n%5);
		Walk(0,1,0,1);
		CHECK(G.Bombers[0].Sprite==n%5);
	}

	Walk(0,0,0,20); //He stands
	CHECK((G.Bombers[0].Look==LOOK_RIGHT)&&(G.Bombers[0].Sprite==0));
}

static void TestDeadStays(void)
{
	MoveTo(0,10,7);
	G.Tiles[10][7].Bonus=BONUS_LONGER_BLAST;
	G.Bombers[0].Look=LOOK_DEAD;
	Walk(0,1,0,5);
	CHECK(IsAt(0,10*32+16,7*32+16)&&(G.Tiles[10][7].Bonus==BONUS_LONGER_BLAST));
	G.Bombers[0].Look=LOOK_RIGHT;
	G.Bombers[0].InGame=false;
	Walk(0,1,0,5);
	CHECK(IsAt(0,10*32+16,7*32+16));
}

//Half a cell at most, so nobody goes through a wall
static void TestLongStep(void)
{
	const struct GameRules Rules={};
	G.StepSeconds=0.1f;
	MoveTo(0,10,7);
	WalkPlayer(G,0,WALK_SPEED,0,Rules);
	CHECK(IsAt(0,10*32+16+16,7*32+16));
}

static void TestTakesBonus(void)
{
	MoveTo(0,10,7);
	G.Tiles[11][7].Bonus=BONUS_LONGER_BLAST;
	Walk(0,1,0,5);
	CHECK(G.Bombers[0].Reach==2);
	Walk(0,1,0,5);
	CHECK((G.Bombers[0].Reach==3)&&(G.Tiles[11][7].Bonus==0));
}

//As for a player whose bonus another computer gives
static void TestMovesWithoutBonus(void)
{
	G.StepSeconds=STEP;
	G.Tiles[11][7].Bonus=BONUS_LONGER_BLAST;
	MoveTo(0,10,7);
	MoveTo(1,10,7);
	for(int s=0;s<20;s++)
	{
		MovePlayer(G,0,WALK_SPEED,0);
		WalkPlayer(G,1,WALK_SPEED,0,GameRules{});
		CHECK(IsAt(0,G.Bombers[1].X,G.Bombers[1].Y));
	}
	CHECK((G.Bombers[0].Reach==2)&&(G.Bombers[1].Reach==3));
	G.Bombers[0].Look=LOOK_DEAD;
	const float X=G.Bombers[0].X;
	MovePlayer(G,0,WALK_SPEED,0);
	CHECK(G.Bombers[0].X==X);
}

static void TestSpeedOfKeys(void)
{
	struct Bomber P={};
	P.Steering=1;
	P.Does.Left=P.Does.Down=true;
	CHECK((SpeedOf(P).X==-WALK_SPEED)&&(SpeedOf(P).Y==WALK_SPEED));
	P.Steering=-1;
	CHECK((SpeedOf(P).X==WALK_SPEED)&&(SpeedOf(P).Y==-WALK_SPEED));
	P.Does={};
	CHECK((SpeedOf(P).X==0)&&(SpeedOf(P).Y==0));
}

static void TestRemotePlayer(void)
{
	G.StepSeconds=STEP;
	MoveTo(1,10,7);
	G.Tiles[11][7].Bonus=BONUS_LONGER_BLAST;
	G.Tiles[12][7].Type=TILE_WALL;
	G.Bombers[1].DX=WALK_SPEED;
	GuessWalk(G,1);
	CHECK(IsAt(1,10*32+16+STEP_PIXELS,7*32+16));
	for(int s=0;s<50;s++)
		GuessWalk(G,1);

	//His own computer tells what he takes
	CHECK((TileOf(G.Bombers[1].X)==11)&&(G.Tiles[11][7].Bonus==BONUS_LONGER_BLAST)&&G.Events.empty());
	G.Bombers[1].Look=LOOK_DEAD;
	MoveTo(1,10,7);
	GuessWalk(G,1);
	CHECK(IsAt(1,10*32+16,7*32+16));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestSpeed);
	RUN(TestBlocked);
	RUN(TestLeavesOwnBomb);
	RUN(TestBoardEdges);
	RUN(TestCorner);
	RUN(TestTwoKeys);
	RUN(TestPictures);
	RUN(TestDeadStays);
	RUN(TestLongStep);
	RUN(TestTakesBonus);
	RUN(TestMovesWithoutBonus);
	RUN(TestSpeedOfKeys);
	RUN(TestRemotePlayer);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
