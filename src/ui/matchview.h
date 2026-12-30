#ifndef _UI_MATCHVIEW_H_
#define _UI_MATCHVIEW_H_
#include <vector>
#include "core/game.h"
#include "core/rules.h"
#include "core/scorefile.h"

//Draws a match on the picture of platform/drawing.h
struct TeamMarks
{
	bool OnBombs;
	bool OnPlayers;
};

void DrawBoard(const Game& G); //Floor, walls, crates and bonuses
void DrawMoving(const Game& G,TeamMarks Marks); //Blasts, bombs, players
void DrawBlast(const Blast& B);
void DrawBomb(const Game& G,int Owner,const Bomb& B,TeamMarks Marks);
void DrawPlayer(const Bomber& P,TeamMarks Marks);

struct PanelSize
{
	int Width;
	int LineHeight;
};

struct PanelSize MeasurePanel(const std::vector<SavedScore>& Scores,const GameRules& Rules); //Without a font, the panel keeps its size
//The best first. Left: its place, outside of the picture while it slides in
void DrawPanel(std::vector<SavedScore> Scores,const GameRules& Rules,struct PanelSize Size,int Left);
#endif
