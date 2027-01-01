#include "ui/matchview.h"
#include "core/scores.h"
#include "platform/drawing.h"
#include "ui/textline.h"
#include <algorithm>
#include <cmath>
#include <string>

struct Place
{
	int X,Y;
};

//In the picture of all sprites
const Place WALL_SPRITE={0,0};
const Place MARK_SPRITE={32,0}; //One for each team
const Place BOMB_SPRITE={0,32};
const Place FLOOR_SPRITE={0,64};
const Place BLAST_SPRITE={0,96};
const Place CRATE_SPRITE={0,128}; //Then the crate that burns
const Place BONUS_SPRITE={0,192};
const Place DOWN_SPRITE={160,224};
const Place LEFT_SPRITE={320,224};
const Place RIGHT_SPRITE={0,224};
const Place UP_SPRITE={0,256};
const Place DEAD_SPRITE={160,256};
const int PLAYER_HEIGHT=64; //From a player to the next one
const int LAST_BOMB=14;

static void DrawPart(Place From,int Number,int X,int Y,ColorKey Key=ColorKey::Used)
{
	DrawSprite(From.X+SPRITE_SIZE*Number,From.Y,X,Y,Key);
}

void DrawCells(const Game& G,struct Cells Part)
{
	for(int x=Part.Left;x<Part.Left+Part.Width;x++)
	{
		for(int y=Part.Top;y<Part.Top+Part.Height;y++)
		{
			const Tile& T=G.Tiles[x][y];
			const int X=x*SPRITE_SIZE,Y=y*SPRITE_SIZE;
			if(T.Type==TILE_WALL)
			{
				DrawPart(WALL_SPRITE,0,X,Y,ColorKey::Ignored);
				continue;
			}
			DrawPart(FLOOR_SPRITE,T.FloorPicture,X,Y,ColorKey::Ignored);
			if(T.Type==TILE_CRATE)
			{
				DrawPart(CRATE_SPRITE,0,X,Y);
			}
			else if(T.Bonus!=0)
			{
				DrawPart(BONUS_SPRITE,T.Bonus-1,X,Y);
			}
		}
	}
}

void DrawBoard(const Game& G)
{
	DrawCells(G,{0,0,BOARD_WIDTH,BOARD_HEIGHT});
}

static void DrawMark(int Team,int X,int Y)
{
	if(Team!=VOID_TEAM)
	{
		DrawPart(MARK_SPRITE,Team-1,X,Y);
	}
}

void DrawBlast(const Blast& B)
{
	DrawPart(B.Type==TILE_CRATE?CRATE_SPRITE:BLAST_SPRITE,B.Picture,B.X*SPRITE_SIZE,B.Y*SPRITE_SIZE);
}

void DrawBomb(const Game& G,int Owner,const Bomb& B,TeamMarks Marks)
{
	if(G.Tiles[B.X][B.Y].Type==TILE_WALL)
	{
		return;
	}
	const int X=B.X*SPRITE_SIZE,Y=B.Y*SPRITE_SIZE;
	DrawPart(BOMB_SPRITE,std::min<int>(B.Picture,LAST_BOMB),X,Y);
	if(Marks.OnBombs)
	{
		DrawMark(G.Bombers[Owner].Team,X,Y);
	}
}

void DrawPlayer(const Bomber& P,TeamMarks Marks)
{
	if(!P.InGame)
	{
		return;
	}
	const int X=(int)lrintf(P.X)-SPRITE_SIZE/2,Y=(int)lrintf(P.Y)-SPRITE_SIZE/2;
	Place From=DEAD_SPRITE;
	int Step=P.Sprite;
	switch(P.Look)
	{
	case LOOK_RIGHT: From=RIGHT_SPRITE; break;
	case LOOK_LEFT: From=LEFT_SPRITE; break;
	case LOOK_UP: From=UP_SPRITE; break;
	case LOOK_DOWN: From=DOWN_SPRITE; break;
	case LOOK_DEAD: Step=0; break;
	default: return;
	}
	From.Y+=PLAYER_HEIGHT*P.Color;
	DrawPart(From,Step,X,Y);
	if(Marks.OnPlayers)
	{
		DrawMark(P.Team,X,Y);
	}
}

void DrawMoving(const Game& G,TeamMarks Marks)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;G.Bombers[p].InGame&&(b<G.NumBlasts[p]);b++)
		{
			if(G.Blasts[p][b].InUse)
			{
				DrawBlast(G.Blasts[p][b]);
			}
		}
	}
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;G.Bombers[p].InGame&&(b<G.NumBombs[p]);b++)
		{
			if(G.Bombs[p][b].InUse)
			{
				DrawBomb(G,p,G.Bombs[p][b],Marks);
			}
		}
	}
	for(int p=0;p<G.NumPlayers;p++)
	{
		DrawPlayer(G.Bombers[p],Marks);
	}
}

const int PANEL_LINES=4; //For each player or team. The last one is empty

const int PANEL_MARGIN=10; //Beside the text: the corners are round

static std::vector<std::string> PanelTexts(const SavedScore& S,const GameRules& Rules)
{
	return {
		S.Name,
		std::to_string(Points(S,Rules))+" Points",
		"  "+std::to_string(S.Kills)+" K/"+std::to_string(S.Suicides)+" AK"};
}

//Wide enough for all numbers. Only a name can be too long
struct PanelSize MeasurePanel(const std::vector<SavedScore>& Scores,const GameRules& Rules)
{
	const struct PanelSize WITHOUT_FONT={96,16};
	const int LEAST_LETTERS=13,MOST_LETTERS=32;
	const struct TextSize Letters=GetTextSize();
	if(Letters.Height==0)
	{
		return WITHOUT_FONT;
	}
	int Widest=0;
	for(const SavedScore& S: Scores)
	{
		for(const std::string& Text: PanelTexts(S,Rules))
		{
			Widest=std::max(Widest,GetTextWidth(Text));
		}
	}
	return {std::clamp(Widest+2*PANEL_MARGIN,LEAST_LETTERS*Letters.Width,MOST_LETTERS*Letters.Width),Letters.Height};
}

void DrawPanel(std::vector<SavedScore> Scores,const GameRules& Rules,struct PanelSize Size,int Left)
{
	//Of a corner, line by line from the edge: the columns without colour
	const int CORNER[]={16,13,10,9,8,6,6,5,4,3,3,3,2,2,2};
	const int NB_LINES=sizeof(CORNER)/sizeof(CORNER[0]);
	const int TOP_MARGIN=4;
	const uint32_t BLUE=0x800000;
	const uint32_t GREEN=0x008000;
	if(Scores.empty())
	{
		return;
	}
	SortScores(Scores,Rules);
	const int Height=PANEL_LINES*Size.LineHeight*(int)Scores.size();
	const int Top=(PICTURE_HEIGHT-Height)/2,Bottom=Top+Height;
	for(int l=0;l<NB_LINES;l++)
	{
		const int First=Left+CORNER[l],Width=Size.Width-2*CORNER[l];
		FillArea(First,Top+1+l,Width,1,BLUE);
		FillArea(First,Bottom-2-l,Width,1,BLUE);
	}
	FillArea(Left+1,Top+1+NB_LINES,Size.Width-2,Height-2-2*NB_LINES,BLUE);

	int Line=Top+TOP_MARGIN;
	for(const SavedScore& S: Scores)
	{
		int TextTop=Line;
		for(const std::string& Text: PanelTexts(S,Rules))
		{
			WriteText(FitText(Text,Size.Width-2*PANEL_MARGIN),Left+Size.Width/2,TextTop,GREEN,Size.Width);
			TextTop+=Size.LineHeight;
		}
		Line+=PANEL_LINES*Size.LineHeight;
	}
}
