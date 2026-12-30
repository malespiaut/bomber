//Draws the game in memory, without window
#include "core/bonus.h"
#include "platform/drawing.h"
#include "core/bomb.h"
#include "driverparts.h"
#include "picturedriver.h"
#include "textpicture.h"
#include "ui/matchview.h"
#include "core/scores.h"
#include <algorithm>

//The rows of the picture of all sprites
static const int FLOOR_ROW=0; //Then a wall and a crate
static const int BONUS_ROW=1;
static const int BOMB_ROW=2;
static const int BLAST_ROW=3; //Then a burning crate
static const int PLAYER_ROW=4; //One row for each player
static const int LAST_ROW=8; //Dead players, then teams

static const int NB_FLOORS=16;
static const int NB_BOMBS=15;
static const int NB_BLASTS=4;
static const int NB_BURNS=6;
static const int NB_STEPS=5;
static const int NO_BONUS=13; //A number without bonus

static const uint32_t PLAIN=0x80a040; //Behind the moving sprites

static struct Picture Take(int Width,int Height)
{
	const uint32_t* const pPixels=GetPicture();
	struct Picture P={Width,Height,{}};
	for(int y=0;y<Height;y++)
		for(int x=0;x<Width;x++)
			for(int c=0;c<3;c++) //Red is the lowest byte
				P.Colors.push_back((unsigned char)(pPixels[y*PICTURE_WIDTH+x]>>8*c));
	return P;
}

struct Picture TakeScreen(void)
{
	return Take(PICTURE_WIDTH,PICTURE_HEIGHT);
}

static const struct TeamMarks MARKS={true,true}; //Players without a team have none

static void DrawBomb(int X,int Y,int Frame)
{
	TheGame.Bombs[0][0].X=X;
	TheGame.Bombs[0][0].Y=Y;
	TheGame.Bombs[0][0].Picture=Frame;
	DrawBomb(TheGame,0,TheGame.Bombs[0][0],MARKS);
}

static void DrawBlast(int X,int Y,int Type,int Frame)
{
	TheGame.Blasts[0][0].X=X;
	TheGame.Blasts[0][0].Y=Y;
	TheGame.Blasts[0][0].Type=Type;
	TheGame.Blasts[0][0].Picture=Frame;
	DrawBlast(TheGame.Blasts[0][0]);
}

static void DrawPlayer(int X,int Y,int Color,int Direction,int Step)
{
	TheGame.Bombers[0].X=float(X*SPRITE_SIZE+SPRITE_SIZE/2);
	TheGame.Bombers[0].Y=float(Y*SPRITE_SIZE+SPRITE_SIZE/2);
	TheGame.Bombers[0].Color=Color;
	TheGame.Bombers[0].Look=Direction;
	TheGame.Bombers[0].Sprite=Step;
	DrawPlayer(TheGame.Bombers[0],MARKS);
}

static void LayBoard(void)
{
	struct Tile Floor={};
	Floor.Type=TILE_FLOOR;
	std::fill(&TheGame.Tiles[0][0],&TheGame.Tiles[0][0]+BOARD_WIDTH*BOARD_HEIGHT,Floor);
	for(int f=0;f<NB_FLOORS;f++)
		TheGame.Tiles[f][FLOOR_ROW].FloorPicture=f;
	TheGame.Tiles[NB_FLOORS][FLOOR_ROW].Type=TILE_WALL;
	TheGame.Tiles[NB_FLOORS+1][FLOOR_ROW].Type=TILE_CRATE;
	for(int b=BONUS_LONGER_BLAST;b<=BONUS_REVERSED_KEYS;b++)
		if(b!=NO_BONUS)
			TheGame.Tiles[b-BONUS_LONGER_BLAST][BONUS_ROW].Bonus=b;
	DrawBoard(TheGame);
	FillArea(0,BOMB_ROW*SPRITE_SIZE,PICTURE_WIDTH,PICTURE_HEIGHT,PLAIN);
}

struct Picture DrawAllSprites(void)
{
	LayBoard();
	for(int f=0;f<NB_BOMBS;f++)
		DrawBomb(f,BOMB_ROW,f);
	for(int f=0;f<NB_BLASTS;f++)
		DrawBlast(f,BLAST_ROW,TILE_FLOOR,f);
	for(int f=0;f<NB_BURNS;f++)
		DrawBlast(NB_BLASTS+f,BLAST_ROW,TILE_CRATE,f);

	const int DIRECTIONS[]={LOOK_LEFT,LOOK_RIGHT,LOOK_UP,LOOK_DOWN};
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int d=0;d<4;d++)
			for(int s=0;s<NB_STEPS;s++)
				DrawPlayer(d*NB_STEPS+s,PLAYER_ROW+p,p,DIRECTIONS[d],s);
		DrawPlayer(p,LAST_ROW,p,LOOK_DEAD,0);
	}

	for(int t=RED_TEAM;t<=BLUE_TEAM;t++)
	{
		TheGame.Bombers[0].Team=t;
		DrawBomb(MAX_PLAYERS+2*(t-RED_TEAM),LAST_ROW,PICTURE_NORMAL);
		DrawPlayer(MAX_PLAYERS+2*(t-RED_TEAM)+1,LAST_ROW,0,LOOK_DOWN,0);
	}
	return Take(PICTURE_WIDTH,(LAST_ROW+1)*SPRITE_SIZE);
}

struct Picture DrawLetters(void)
{
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,0x40a080);
	DrawTexts();
	return TakeScreen();
}

struct Picture DrawScorePanel(void)
{
	//Without a font, the game writes nothing and takes a fixed size
	OpenDrawing();
	LoadSpriteFile("sprites.bmp");

	const char* const NO_TEAMS[NUM_TEAMS+1]={"","",""};
	const std::vector<SavedScore> Scores=CurrentScores(TheGame,NO_TEAMS,GetRules());
	const struct PanelSize Size=MeasurePanel(Scores,GetRules());
	DrawBoard(TheGame);
	for(const int Shown: {40,80,Size.Width}) //It slides in over the same board
		DrawPanel(Scores,GetRules(),Size,Shown-Size.Width);
	return Take(Size.Width+SPRITE_SIZE,PICTURE_HEIGHT);
}
