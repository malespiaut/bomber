//Draws the real game in memory, without window
#include "general.h"
#include "softddraw.h"
#include "bomber.h"
#include "loadfile.h"
#include "skins.h"
#include "picturedriver.h"
#include <dinput.h>
#include <algorithm>
#include <stdexcept>

extern struct SETTINGS Settings;
extern struct Bomber Bombers[MAX_PLAYERS];
extern struct Bloc Blocs[20][15];
extern struct Bomb Bombs[MAX_PLAYERS][TOT_BOMB];
extern struct Blast Blasts[MAX_PLAYERS][TOT_BLAST];
extern BYTE Keyboard[256];
extern float dt;
extern int XperScore,YperScore,AffScoreX,NumPlayers;
extern char szWorkingDirectory[MAX_PATH];
extern LPDIRECTDRAW7 lpDD;
extern LPDIRECTDRAWSURFACE7 lpDDSPrimary,lpDDSBack,lpDDSScore;

static const int CELL_SIZE=32;
static const RECT WHOLE_SCREEN={0,0,640,480};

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
	EnumSkins((std::string(szWorkingDirectory)+"Skins\\").c_str());
	if(!DoesSkinExist(Skin.c_str()))
		throw std::runtime_error("no skin "+Skin);
	strcpy(Settings.szSelSkin,Skin.c_str());
	InitFileSystem();

	SoftDDraw* const pScreen=new SoftDDraw;
	pScreen->dwRefreshRate=100;
	lpDD=pScreen;
	InitDDraw();
	LoadSprites();
	UpdateAll();
}

struct Picture TakeScreen(void)
{
	return Take(lpDDSPrimary,WHOLE_SCREEN.right,WHOLE_SCREEN.bottom);
}

static void DrawBomb(int X,int Y,int Frame)
{
	Bombs[0][0].X=X;
	Bombs[0][0].Y=Y;
	Bombs[0][0].NSpr=Frame;
	BltBomb(0,0);
}

static void DrawBlast(int X,int Y,int Type,int Frame)
{
	Blasts[0][0].X=X;
	Blasts[0][0].Y=Y;
	Blasts[0][0].Type=Type;
	Blasts[0][0].NSpr=Frame;
	BltBlast(0,0);
}

static void DrawPlayer(int X,int Y,int Color,int Direction,int Step)
{
	Bombers[0].X=float(X*CELL_SIZE+CELL_SIZE/2);
	Bombers[0].Y=float(Y*CELL_SIZE+CELL_SIZE/2);
	Bombers[0].Color=Color;
	Bombers[0].Sens=Direction;
	Bombers[0].Sprite=Step;
	BltBomber(0);
}

static void LayBoard(void)
{
	const struct Bloc Floor={SOL,0,0,0,0};
	std::fill(&Blocs[0][0],&Blocs[0][0]+20*15,Floor);
	for(int f=0;f<NB_FLOORS;f++)
		Blocs[f][FLOOR_ROW].TypeSol=f;
	Blocs[NB_FLOORS][FLOOR_ROW].Type=MUR;
	Blocs[NB_FLOORS+1][FLOOR_ROW].Type=CAISSE;
	for(int b=BN_BLAST;b<=BN_REVERSE;b++)
		if(b!=NO_BONUS)
			Blocs[b-BN_BLAST][BONUS_ROW].TypeBonus=b;
	UpdateAll();
	ClearSurface(lpDDSBack,PLAIN);
	const RECT Laid={0,0,WHOLE_SCREEN.right,BOMB_ROW*CELL_SIZE};
	UpdateScreen(Laid);
}

struct Picture DrawAllSprites(void)
{
	LayBoard();
	for(int f=0;f<NB_BOMBS;f++)
		DrawBomb(f,BOMB_ROW,f);
	for(int f=0;f<NB_BLASTS;f++)
		DrawBlast(f,BLAST_ROW,SOL,f);
	for(int f=0;f<NB_BURNS;f++)
		DrawBlast(NB_BLASTS+f,BLAST_ROW,CAISSE,f);

	const int DIRECTIONS[]={B_GAUCHE,B_DROITE,B_HAUT,B_BAS};
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int d=0;d<4;d++)
			for(int s=0;s<NB_STEPS;s++)
				DrawPlayer(d*NB_STEPS+s,PLAYER_ROW+p,p,DIRECTIONS[d],s);
		DrawPlayer(p,LAST_ROW,p,B_MORT,0);
	}

	Settings.GO.TEAMPLAY=Settings.BOMBTCOLOR=Settings.PLAYERTCOLOR=TRUE;
	for(int t=RED_TEAM;t<=BLUE_TEAM;t++)
	{
		Bombers[0].Team=t;
		DrawBomb(MAX_PLAYERS+2*(t-RED_TEAM),LAST_ROW,BB_STDSPR);
		DrawPlayer(MAX_PLAYERS+2*(t-RED_TEAM)+1,LAST_ROW,0,B_BAS,0);
	}
	return Take(lpDDSBack,WHOLE_SCREEN.right,(LAST_ROW+1)*CELL_SIZE);
}

struct Picture DrawScorePanel(void)
{
	//Without the size of a font, the game takes a fixed one
	SoftSurface& Back=*static_cast<SoftSurface*>(lpDDSBack);
	Back.hrGetDC=DDERR_SURFACELOST;
	AllocScoreSurface();
	Back.hrGetDC=DD_OK;
	static_cast<SoftSurface*>(lpDDSScore)->HideText();

	//It slides in while the key is down
	UpdateScreen(WHOLE_SCREEN);
	Keyboard[DIK_TAB]=0x80;
	dt=0.1f;
	while(AffScoreX<XperScore)
		GereAffScore();
	return Take(lpDDSBack,XperScore+CELL_SIZE,WHOLE_SCREEN.bottom);
}
