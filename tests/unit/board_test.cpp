#include "core/game.h"
#include "check.h"

static struct Game G;

//Only floor
static void Setup(void)
{
	G={};
	for(auto& Column: G.Tiles)
		for(struct Tile& T: Column)
			T.Type=TILE_FLOOR;
}

static void TestBlocked(void)
{
	CHECK(!IsBlocked(G,0,0)&&!IsBlocked(G,BOARD_WIDTH-1,BOARD_HEIGHT-1));
	CHECK(IsBlocked(G,-1,0)&&IsBlocked(G,0,-1));
	CHECK(IsBlocked(G,BOARD_WIDTH,0)&&IsBlocked(G,0,BOARD_HEIGHT));

	G.Tiles[3][4].Type=TILE_WALL;
	G.Tiles[4][4].Type=TILE_CRATE;
	G.Tiles[5][4].Blocked=BLOCKED_BY_BOMB;
	G.Tiles[6][4].Blocked=BLOCKED_BY_BLAST;
	G.Tiles[7][4].Bonus=3;
	CHECK(IsBlocked(G,3,4)&&IsBlocked(G,4,4)&&IsBlocked(G,5,4)&&IsBlocked(G,6,4));
	CHECK(!IsBlocked(G,7,4));
}

//Which sides are open: up 1, right 2, down 4, left 8
static void TestFloorPictures(void)
{
	const int PICTURES[]={15,12,13,3,14,5,0,9,11,2,4,8,1,10,7,6};
	for(int Open=0;Open<16;Open++)
	{
		G.Tiles[5][4].Type=Open&1?TILE_FLOOR:TILE_WALL;
		G.Tiles[6][5].Type=Open&2?TILE_CRATE:TILE_WALL; //A crate may go away
		G.Tiles[5][6].Type=Open&4?TILE_FLOOR:TILE_WALL;
		G.Tiles[4][5].Type=Open&8?TILE_FLOOR:TILE_WALL;
		SetFloorPictures(G);
		CHECK(G.Tiles[5][5].FloorPicture==PICTURES[Open]);
	}

	//The edge of the board is closed
	CHECK(G.Tiles[0][0].FloorPicture==0);
	CHECK(G.Tiles[BOARD_WIDTH-1][0].FloorPicture==1);
	CHECK(G.Tiles[BOARD_WIDTH-1][BOARD_HEIGHT-1].FloorPicture==2);
	CHECK(G.Tiles[0][BOARD_HEIGHT-1].FloorPicture==3);
}

//As a computer receives it from the host
static void TestSetTile(void)
{
	G.Tiles[1][1]={TILE_FLOOR,0,0,BLOCKED_BY_BOMB};
	SetTile(G,1,1,TILE_CRATE,5);
	const struct Tile& T=G.Tiles[1][1];
	CHECK((T.Type==TILE_CRATE)&&(T.Bonus==5)&&(T.Blocked==0)&&(T.FloorPicture==6));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestBlocked);
	RUN(TestFloorPictures);
	RUN(TestSetTile);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
