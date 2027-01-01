#include "ui/matchview.h"
#include "drawntext.h"
#include "core/game.h"
#include "core/scores.h"
#include "core/text.h"
#include <cstdint>
#include <vector>

static const uint32_t BLUE=0x800000;
static const uint32_t GREEN=0x008000;
static const char* const TEAMS[]={"No Team","Red Team","Blue Team"};

static void Setup(void)
{
	OpenWithFont();
}

static struct SavedScore MakeScore(const std::string& Name,uint32_t Kills,uint32_t Suicides)
{
	struct SavedScore S={};
	CopyText(S.Name,sizeof(S.Name),Name.c_str());
	S.Kills=Kills;
	S.Suicides=Suicides;
	return S;
}

static struct GameRules UsualRules(void)
{
	struct GameOptions GO;
	SetDefaultGameOptions(&GO);
	return RulesOf(GO);
}

static int CountColor(uint32_t Color,int Left,int Top,int Right,int Bottom)
{
	int Nb=0;
	for(int y=Top;y<Bottom;y++)
	{
		for(int x=Left;x<Right;x++)
		{
			Nb+=ColorAt(x,y)==Color;
		}
	}
	return Nb;
}

//The panel without its text. Its text may only replace what is blue
static bool IsTextInside(const std::vector<struct SavedScore>& Scores,const struct GameRules& Rules,struct PanelSize Size)
{
	Erase();
	DrawPanel(Scores,Rules,Size,0);
	const std::vector<uint32_t> Written(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	CloseDrawing();
	OpenDrawing(); //No font
	Erase();
	DrawPanel(Scores,Rules,Size,0);
	bool IsInside=true;
	for(int p=0;p<PICTURE_WIDTH*PICTURE_HEIGHT;p++)
	{
		const uint32_t Color=Written[p]&0xffffff,Behind=GetPicture()[p]&0xffffff;
		IsInside=IsInside&&((Color==Behind)||((Color==GREEN)&&(Behind==BLUE)));
	}
	OpenWithFont();
	DrawPanel(Scores,Rules,Size,0);
	return IsInside;
}

//Name, points, and victims with suicides
static bool HasAllLines(int NbScores,struct PanelSize Size)
{
	const int Top=PICTURE_HEIGHT/2-2*Size.LineHeight*NbScores+4;
	bool HasAll=true;
	for(int s=0;s<NbScores;s++)
	{
		for(int l=0;l<3;l++)
		{
			const int Line=Top+(4*s+l)*Size.LineHeight;
			HasAll=HasAll&&(CountColor(GREEN,0,Line,Size.Width,Line+Size.LineHeight)>15);
		}
	}
	return HasAll;
}

static void TestLongNames(void)
{
	const struct GameRules Rules=UsualRules();
	for(int Nb=1;Nb<=MAX_PLAYERS;Nb++)
	{
		for(const std::string& Name: LONG_NAMES)
		{
			const std::vector<struct SavedScore> Scores(Nb,MakeScore(Name,3,1));
			const struct PanelSize Size=MeasurePanel(Scores,Rules);
			CHECK(Size.Width<=PICTURE_WIDTH/2);
			CHECK(IsTextInside(Scores,Rules,Size));
			CHECK(HasAllLines(Nb,Size));
		}
	}
}

//A digit that is missing would tell another number
static void TestLongNumbers(void)
{
	struct GameRules Rules=UsualRules();
	Rules.KillPoints=Rules.SuicidePoints=255;
	const uint32_t MOST=UINT16_MAX*MAX_PLAYERS; //Of a team
	for(const struct SavedScore& S: {MakeScore("a",MOST,0),MakeScore("a",0,MOST),MakeScore("a",MOST,MOST)})
	{
		const struct PanelSize Size=MeasurePanel({S},Rules);
		CHECK(IsTextInside({S},Rules,Size));
		const int Room=Size.Width-20;
		CHECK(GetTextWidth(std::to_string(Points(S,Rules))+" Points")<=Room);
		CHECK(GetTextWidth("  "+std::to_string(S.Kills)+" K/"+std::to_string(S.Suicides)+" AK")<=Room);
	}
}

//The best first: another score of one player changes only his lines
static void TestPointsOfEach(void)
{
	const struct GameRules Rules=UsualRules();
	std::vector<struct SavedScore> Scores={MakeScore("Zoé",40,0),MakeScore("Bob",30,0),MakeScore("Al",20,0),MakeScore("Cy",10,0)};
	const struct PanelSize Size=MeasurePanel(Scores,Rules);
	DrawPanel(Scores,Rules,Size,0);
	const std::vector<uint32_t> Before(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	const int Height=4*Size.LineHeight,Top=PICTURE_HEIGHT/2-2*Height;
	for(int s=0;s<MAX_PLAYERS;s++)
	{
		Scores[s].Kills++;
		Erase();
		DrawPanel(Scores,Rules,Size,0);
		Scores[s].Kills--;
		int NbMine=0,NbOthers=0;
		for(int p=0;p<PICTURE_WIDTH*PICTURE_HEIGHT;p++)
		{
			const int y=p/PICTURE_WIDTH;
			const bool IsMine=(y>=Top+s*Height)&&(y<Top+(s+1)*Height);
			(IsMine?NbMine:NbOthers)+=Before[p]!=GetPicture()[p];
		}
		CHECK((NbMine>0)&&(NbOthers==0));
	}
}

static void TestTeams(void)
{
	struct Game G={};
	struct GameRules Rules=UsualRules();
	Rules.IsTeamPlay=true;
	G.NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		G.Bombers[p].InGame=true;
		G.Bombers[p].Kills=UINT16_MAX;
		CopyText(G.Bombers[p].Name,sizeof(G.Bombers[p].Name),LONG_NAMES[0].c_str());
	}
	G.Bombers[1].Team=G.Bombers[2].Team=RED_TEAM;
	G.Bombers[3].Team=BLUE_TEAM;
	const std::vector<struct SavedScore> Scores=CurrentScores(G,TEAMS,Rules);
	CHECK(Scores.size()==3);
	const struct PanelSize Size=MeasurePanel(Scores,Rules);
	CHECK(IsTextInside(Scores,Rules,Size)&&HasAllLines(3,Size));
}

//The names of a new game are never cut
static void TestUsualNames(void)
{
	const struct GameRules Rules=UsualRules();
	for(const char* szName: {"Joueur 4 (IA)","Player 4 (AI)","Equipe Rouge","Émilie"})
	{
		CHECK(MeasurePanel({MakeScore(szName,0,0)},Rules).Width-20>=GetTextWidth(szName));
	}
	CHECK(MeasurePanel({},Rules).Width>0);
}

static void TestCells(void)
{
	static Game G={};
	G.Tiles[3][4].Type=TILE_WALL;
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	DrawBoard(G);
	const std::vector<uint32_t> Board(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	Erase();
	DrawCells(G,{2,4,3,1});
	int NbWrong=0;
	for(int p=0;p<PICTURE_WIDTH*PICTURE_HEIGHT;p++)
	{
		const int Column=p%PICTURE_WIDTH/32,Row=p/PICTURE_WIDTH/32;
		const bool IsInside=(Column>=2)&&(Column<5)&&(Row==4);
		NbWrong+=(GetPicture()[p]&0xffffff)!=(IsInside?Board[p]&0xffffff:DARK);
	}
	CHECK(NbWrong==0);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestLongNames);
	RUN(TestLongNumbers);
	RUN(TestPointsOfEach);
	RUN(TestTeams);
	RUN(TestUsualNames);
	RUN(TestCells);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
