#include "core/crates.h"
#include "core/game.h"
#include "core/mapfile.h"
#include "check.h"

static struct Game G;
static struct MapPlan Plan;
static uint8_t Weights[NUM_BONUS+1];

static void Setup(void)
{
	Plan=DefaultMap();
	LayMap(G,Plan);
	G.Dice.State=1;
	memset(Weights,0,sizeof(Weights));
	Weights[5]=1;
}

static int CountCrates(void)
{
	int Nb=0;
	for(const auto& Column: G.Tiles)
		for(const struct Tile& T: Column)
			Nb+=T.Type==TILE_CRATE;
	return Nb;
}

static bool HasCrate(int X,int Y)
{
	return G.Tiles[X][Y].Type==TILE_CRATE;
}

static void TestFullBoard(void)
{
	//Player 1 is not in a corner
	Plan.Starts[0]=6;
	Plan.Starts[1]=6;
	AddCrates(G,Plan.Starts,99,Weights);
	CHECK(HasCrate(0,0));
	CHECK(!HasCrate(6,6)&&!HasCrate(6,3)&&!HasCrate(4,5)&&!HasCrate(9,6)&&!HasCrate(7,8));
	CHECK(HasCrate(6,2)&&HasCrate(4,4)&&HasCrate(10,6));
	CHECK(!HasCrate(19,14)&&!HasCrate(16,14)&&HasCrate(15,14));
	CHECK(G.Tiles[1][1].Type==TILE_WALL);
	CHECK((G.Tiles[0][0].Bonus==5)&&(G.Tiles[6][6].Bonus==0)&&(G.Tiles[1][1].Bonus==0));

	//The walls are the same, so the floor too
	CHECK(G.Tiles[0][0].FloorPicture==0);
}

static void TestNoCrates(void)
{
	AddCrates(G,Plan.Starts,0,Weights);
	CHECK(CountCrates()==0);
}

static void TestChance(void)
{
	AddCrates(G,Plan.Starts,50,Weights);
	const int First=CountCrates();
	CHECK((First>60)&&(First<150));

	const struct Game Before=G;
	LayMap(G,Plan);
	AddCrates(G,Plan.Starts,50,Weights);
	CHECK(memcmp(Before.Tiles,G.Tiles,sizeof(G.Tiles))!=0);

	LayMap(G,Plan);
	G.Dice.State=1;
	AddCrates(G,Plan.Starts,50,Weights);
	CHECK(memcmp(Before.Tiles,G.Tiles,sizeof(G.Tiles))==0);
}

static void TestBonusWeights(void)
{
	int Count[NUM_BONUS+1]={};
	Weights[0]=2;
	Weights[5]=0;
	Weights[NUM_BONUS]=1;
	for(int d=0;d<3000;d++)
		Count[ChooseBonus(G.Dice,Weights)]++;
	CHECK((Count[0]>1800)&&(Count[NUM_BONUS]>800)&&(Count[0]+Count[NUM_BONUS]==3000));

	memset(Weights,0,sizeof(Weights));
	CHECK(ChooseBonus(G.Dice,Weights)==0);

	memset(Weights,255,sizeof(Weights));
	memset(Count,0,sizeof(Count));
	for(int d=0;d<3000;d++)
		Count[ChooseBonus(G.Dice,Weights)]++;
	for(int Nb: Count)
		CHECK(Nb>80);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestFullBoard);
	RUN(TestNoCrates);
	RUN(TestChance);
	RUN(TestBonusWeights);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
