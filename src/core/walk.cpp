#include "core/walk.h"
#include <cmath>
#include "core/bonus.h"
#include "core/game.h"

static const float PIXELS_PER_SPEED=48; //In one second
static const float HALF_TILE=TILE_PIXELS/2;
static const float MOST_PIXELS=HALF_TILE; //In one step, or a slow computer would go through walls
static const uint32_t PICTURE_MS=80;
static const int NUM_PICTURES=5;

static int Sign(float Value)
{
	return (Value>0)-(Value<0);
}

static int Middle(int Tile)
{
	return Tile*TILE_PIXELS+TILE_PIXELS/2;
}

static void ChangePicture(Bomber& P,float DX,float DY,uint32_t Now)
{
	if((DX==0)&&(DY==0))
	{
		return;
	}
	const uint8_t Look=DX>0?LOOK_RIGHT:DX<0?LOOK_LEFT:DY>0?LOOK_DOWN:LOOK_UP;
	if(P.Look!=Look)
	{
		P.Look=Look;
		P.Sprite=0;
	}
	else if(Now-P.PictureAt>=PICTURE_MS)
	{
		P.Sprite=(P.Sprite+1)%NUM_PICTURES;
		P.PictureAt=Now;
	}
}

//One axis. A player walks along the middle of the tiles only: when he is
//beside it, he first goes there on the other axis
//
//  Along ->  P       |  turns early or late: goes to the
//            - - - - |  middle line, then along it
static void Steer(float Position,int Tile,bool IsNextBlocked,float Other,int OtherTile,float StepSeconds,float& Along,float& Across)
{
	if(Along==0)
	{
		return;
	}
	if(IsNextBlocked&&(lrintf(Position)*Sign(Along)>=Middle(Tile)*Sign(Along)))
	{
		Along=0;
		return;
	}
	if(lrintf(Other)==Middle(OtherTile))
	{
		return;
	}

	//The order of these operations decides the last bits of a position
	const float Most=StepSeconds*WALK_SPEED*PIXELS_PER_SPEED;
	float Missing=Middle(OtherTile)-Other;
	if(fabsf(Missing)>Most)
	{
		Missing=copysignf(Most,Missing);
	}
	Across=Missing/(StepSeconds*PIXELS_PER_SPEED);
	Along=0;
}

static float NextPosition(float Position,float Speed,float StepSeconds,int NumTiles)
{
	float Pixels=Speed*StepSeconds*PIXELS_PER_SPEED;
	if(fabsf(Pixels)>MOST_PIXELS)
	{
		Pixels=copysignf(MOST_PIXELS,Pixels);
	}
	Position+=Pixels;

	const float Last=NumTiles*TILE_PIXELS-HALF_TILE;
	return Position<HALF_TILE?HALF_TILE:Position>Last?Last:Position;
}

static void Walk(Game& G,Bomber& P,float DX,float DY)
{
	const int X=TileOf(P.X);
	const int Y=TileOf(P.Y);
	ChangePicture(P,DX,DY,G.Now);
	Steer(P.X,X,IsBlocked(G,X+Sign(DX),Y),P.Y,Y,G.StepSeconds,DX,DY);
	Steer(P.Y,Y,IsBlocked(G,X,Y+Sign(DY)),P.X,X,G.StepSeconds,DY,DX);
	P.X=NextPosition(P.X,DX,G.StepSeconds,BOARD_WIDTH);
	P.Y=NextPosition(P.Y,DY,G.StepSeconds,BOARD_HEIGHT);
}

struct Speed SpeedOf(const Bomber& P)
{
	const int Most=WALK_SPEED*P.Steering;
	return {P.Does.Left?-Most:P.Does.Right?Most:0,P.Does.Up?-Most:P.Does.Down?Most:0};
}

void MovePlayer(Game& G,int Num,float DX,float DY)
{
	Bomber& P=G.Bombers[Num];
	if(!P.InGame||(P.Look==LOOK_DEAD))
	{
		return;
	}

	//Two keys: the last one, if that way is free
	if((DX!=0)&&(DY!=0))
	{
		const int X=TileOf(P.X);
		const int Y=TileOf(P.Y);
		if((P.LastAxis==Axis::Horizontal)&&!IsBlocked(G,X+Sign(DX),Y))
		{
			DY=0;
		}
		else if((P.LastAxis==Axis::Vertical)&&!IsBlocked(G,X,Y+Sign(DY)))
		{
			DX=0;
		}
	}

	Walk(G,P,DX,DY);
}

void WalkPlayer(Game& G,int Num,float DX,float DY,const GameRules& Rules)
{
	const Bomber& P=G.Bombers[Num];
	if(P.InGame&&(P.Look!=LOOK_DEAD))
	{
		MovePlayer(G,Num,DX,DY);
		TakeBonus(G,Num,Rules);
	}
}

void GuessWalk(Game& G,int Num)
{
	Bomber& P=G.Bombers[Num];
	if(P.InGame&&(P.Look!=LOOK_DEAD))
	{
		Walk(G,P,P.DX,P.DY);
	}
}
