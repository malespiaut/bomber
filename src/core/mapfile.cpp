#include "core/mapfile.h"
#include "core/game.h"

static const int NO_CHAR=-1;

MapPlan DefaultMap(void)
{
	MapPlan Plan={{},{
		0,0,
		BOARD_WIDTH-1,BOARD_HEIGHT-1,
		BOARD_WIDTH-1,0,
		0,BOARD_HEIGHT-1
	}};

	//Columns 1,3,5,7,9 then 10,12,14,16,18: the same from both sides
	for(int x=1;x<BOARD_WIDTH/2;x+=2)
	{
		for(int y=1;y<BOARD_HEIGHT;y+=2)
		{
			Plan.IsWall[x][y]=true;
			Plan.IsWall[BOARD_WIDTH-1-x][y]=true;
		}
	}
	return Plan;
}

//The next character that stands for a cell. Moves Pos after it
static int NextCell(const std::string& Text,size_t& Pos)
{
	while(Pos<Text.size())
	{
		const uint8_t c=Text[Pos++];
		if((c=='\n')||(c=='\r'))
		{
			continue;
		}
		if(c==';') //Comment until the end of the line
		{
			Pos=Text.find('\n',Pos);
			continue;
		}
		return c;
	}
	return NO_CHAR;
}

static bool IsText(int c)
{
	return (c=='\t')||((c>=' ')&&(c<0xff));
}

static bool ReadCells(const std::string& Text,MapPlan& Plan)
{
	size_t Pos=0;
	for(int y=0;y<BOARD_HEIGHT;y++)
	{
		for(int x=0;x<BOARD_WIDTH;x++)
		{
			const int c=NextCell(Text,Pos);
			if(!IsText(c))
			{
				return false;
			}
			Plan.IsWall[x][y]=(c=='x')||(c=='X');
			if((c>='1')&&(c<'1'+MAX_PLAYERS))
			{
				Plan.Starts[2*(c-'1')]=x;
				Plan.Starts[2*(c-'1')+1]=y;
			}
		}
	}
	return true;
}

bool ReadMap(const std::string& Text,MapPlan& Plan)
{
	Plan=DefaultMap();
	if(ReadCells(Text,Plan))
	{
		return true;
	}
	Plan=DefaultMap();
	return false;
}

void LayMap(Game& G,const MapPlan& Plan)
{
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			G.Tiles[x][y]={Plan.IsWall[x][y]?TILE_WALL:TILE_FLOOR,0,0,0};
		}
	}
	SetFloorPictures(G);
}
