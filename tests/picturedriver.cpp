//Draws the real game in memory, without window
#include "general.h"
#include "softddraw.h"
#include "bomber.h"
#include "core/bonus.h"
#include "platform/drawing.h"
#include "skins.h"
#include "picturedriver.h"
#include "textpicture.h"
#include "ui/matchview.h"
#include "core/scores.h"
#include <algorithm>
#include <stdexcept>

extern struct SETTINGS Settings;
extern IDirectDraw7* pDirectDraw;
extern IDirectDrawSurface7* pPicture;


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

static const DWORD PLAIN=0x40a080; //Behind the moving sprites

static struct Picture Take(LPDIRECTDRAWSURFACE7 pFrom,int Width,int Height)
{
	const SoftSurface& From=*static_cast<SoftSurface*>(pFrom);
	struct Picture P={Width,Height,{}};
	for(int y=0;y<Height;y++)
		for(int x=0;x<Width;x++)
		{
			const DWORD Color=From.GetColor(x,y);
			P.Colors.push_back((Color>>16)&0xff);
			P.Colors.push_back((Color>>8)&0xff);
			P.Colors.push_back(Color&0xff);
		}
	return P;
}

//Does what MainGame does before its loop
void OpenScreen(const std::string& Skin)
{
	EnumSkins("skins/");
	if(!DoesSkinExist(Skin.c_str()))
		throw std::runtime_error("no skin "+Skin);
	strcpy(Settings.szSelSkin,Skin.c_str());
	InitFileSystem();

	pDirectDraw=new SoftDDraw;
	InitDrawing();
	LoadSprites();
}

struct Picture TakeScreen(void)
{
	return Take(pPicture,PICTURE_WIDTH,PICTURE_HEIGHT);
}

static const struct TeamMarks MARKS={true,true}; //Players without a team have none

static void DrawBomb(int X,int Y,int Frame)
{
	Bombs[0][0].X=X;
	Bombs[0][0].Y=Y;
	Bombs[0][0].Picture=Frame;
	DrawBomb(TheGame,0,Bombs[0][0],MARKS);
}

static void DrawBlast(int X,int Y,int Type,int Frame)
{
	Blasts[0][0].X=X;
	Blasts[0][0].Y=Y;
	Blasts[0][0].Type=Type;
	Blasts[0][0].Picture=Frame;
	DrawBlast(Blasts[0][0]);
}

static void DrawPlayer(int X,int Y,int Color,int Direction,int Step)
{
	Bombers[0].X=float(X*SPRITE_SIZE+SPRITE_SIZE/2);
	Bombers[0].Y=float(Y*SPRITE_SIZE+SPRITE_SIZE/2);
	Bombers[0].Color=Color;
	Bombers[0].Look=Direction;
	Bombers[0].Sprite=Step;
	DrawPlayer(Bombers[0],MARKS);
}

static void LayBoard(void)
{
	const struct Tile Floor={TILE_FLOOR,0,0,0};
	std::fill(&Blocs[0][0],&Blocs[0][0]+20*15,Floor);
	for(int f=0;f<NB_FLOORS;f++)
		Blocs[f][FLOOR_ROW].FloorPicture=f;
	Blocs[NB_FLOORS][FLOOR_ROW].Type=TILE_WALL;
	Blocs[NB_FLOORS+1][FLOOR_ROW].Type=TILE_CRATE;
	for(int b=BONUS_LONGER_BLAST;b<=BONUS_REVERSED_KEYS;b++)
		if(b!=NO_BONUS)
			Blocs[b-BONUS_LONGER_BLAST][BONUS_ROW].Bonus=b;
	DrawBoard(TheGame);
	static_cast<SoftSurface*>(pPicture)->FillFrom(BOMB_ROW*SPRITE_SIZE,PLAIN);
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
		Bombers[0].Team=t;
		DrawBomb(MAX_PLAYERS+2*(t-RED_TEAM),LAST_ROW,PICTURE_NORMAL);
		DrawPlayer(MAX_PLAYERS+2*(t-RED_TEAM)+1,LAST_ROW,0,LOOK_DOWN,0);
	}
	return Take(pPicture,PICTURE_WIDTH,(LAST_ROW+1)*SPRITE_SIZE);
}

struct Picture DrawLetters(void)
{
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,PLAIN);
	DrawTexts();
	return TakeScreen();
}

struct Picture DrawScorePanel(void)
{
	//Without a font, the game writes nothing and takes a fixed size
	CloseDrawing();
	pDirectDraw=new SoftDDraw;
	OpenDrawing(NULL,ScreenMode::Full);
	LoadSprites();

	const char* const NO_TEAMS[NUM_TEAMS+1]={"","",""};
	const struct PanelSize Size=MeasurePanel(TheGame);
	DrawBoard(TheGame);
	for(const int Shown: {40,80,Size.Width}) //It slides in over the same board
		DrawPanel(CurrentScores(TheGame,NO_TEAMS,GetRules()),GetRules(),Size,Shown-Size.Width);
	return Take(pPicture,Size.Width+SPRITE_SIZE,PICTURE_HEIGHT);
}
