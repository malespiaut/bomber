//What the two drivers share: it looks at the rules only
#include "driverparts.h"
#include "core/bonus.h"
#include "core/scores.h"
#include <charconv>
#include <cstring>
#include <stdexcept>

static const int COLUMNS=20;
static const int ROWS=15;
static const int CELL_SIZE=32;

//In the order of BONUSES
static const int BONUS_TYPES[]={BONUS_LONGER_BLAST,BONUS_MORE_BOMBS,BONUS_LONGEST_BLAST,BONUS_SHORT_FUSE,
	BONUS_NORMAL_FUSE,BONUS_LONG_FUSE,BONUS_FAKE_BOMBS,BONUS_REMOTE_BOMBS,BONUS_NUCLEAR,
	BONUS_BLOW_UP_ALL,BONUS_TELEPORT,BONUS_MORE_MINES,BONUS_REVERSED_KEYS};
static const int NB_BONUSES=sizeof(BONUS_TYPES)/sizeof(BONUS_TYPES[0]);
static_assert(NB_BONUSES==sizeof(BONUSES)/sizeof(BONUSES[0]),"one type for each bonus");

static struct Tile& GetBloc(Cell C)
{
	if((C.first<1)||(C.first>COLUMNS)||(C.second<1)||(C.second>ROWS))
		throw std::runtime_error("the board has 20 columns and 15 rows");
	return TheGame.Tiles[C.first-1][C.second-1];
}

struct Bomber& GetBomber(int NumPlayer)
{
	if((NumPlayer<1)||(NumPlayer>TheGame.NumPlayers))
		throw std::runtime_error("this match has "+std::to_string(TheGame.NumPlayers)+" players");
	return TheGame.Bombers[NumPlayer-1];
}

static uint8_t TeamNumber(Team T)
{
	return T==Team::Red?RED_TEAM:T==Team::Blue?BLUE_TEAM:VOID_TEAM;
}

static uint8_t BonusType(const std::string& Bonus)
{
	for(int b=0;b<NB_BONUSES;b++)
		if(Bonus==BONUSES[b])
			return BONUS_TYPES[b];
	return 0;
}

void SetOptions(const struct Match& M,struct GameOptions& GO)
{
	if(!M.HasCrates)
		GO.BLOC_COND=0;
	GO.NBBOMB=M.NbBombs.value_or(GO.NBBOMB);
	GO.NBBLAST=M.Reach.value_or(GO.NBBLAST);
	GO.NBMINE=M.NbMines;
	GO.SDDEATH_TOUT=M.SuddenDeathMs;
	GO.CANREV=M.NormalFuseEndsReversed;
	GO.BOTLEVEL=M.BotLevel.value_or(GO.BOTLEVEL);
	GO.TEAMPLAY=!M.Teams.empty();
	const struct GameOptions Asked=GO;
	LimitGameOptions(&GO);
	if(memcmp(&Asked,&GO,sizeof(GO))!=0)
		throw std::runtime_error("the rules do not allow these numbers");
}

void SetPlayers(const struct Match& M)
{
	TheGame.NumPlayers=M.NbPlayers;
	for(int p=0;p<M.NbPlayers;p++)
	{
		TheGame.Bombers[p].InGame=true;
		if(M.BotLevel)
			TheGame.Bombers[p].Keys=FIRST_BOT_KEYS+p;
	}
	for(const auto& [Num,T]: M.Teams)
		GetBomber(Num).Team=TeamNumber(T);
}

void PlaceAll(const struct Match& M)
{
	for(const auto& [Where,What]: M.Board)
	{
		struct Tile& B=GetBloc(Where);
		B.Type=What.Thing==WALL?TILE_WALL:What.Thing==CRATE?TILE_CRATE:TILE_FLOOR;
		B.Bonus=BonusType(What.Bonus);
	}

	for(const auto& [Num,Where]: M.Starts)
	{
		if(GetBloc(Where).Type!=TILE_FLOOR)
			throw std::runtime_error("player "+std::to_string(Num)+" cannot start in a wall or crate");
		GetBomber(Num).X=float((Where.first-1)*CELL_SIZE+CELL_SIZE/2);
		GetBomber(Num).Y=float((Where.second-1)*CELL_SIZE+CELL_SIZE/2);
	}
}

struct Player GetPlayer(int NumPlayer)
{
	const struct Bomber& B=GetBomber(NumPlayer);
	struct Player P;
	P.Column=(B.X+CELL_SIZE/2)/CELL_SIZE;
	P.Row=(B.Y+CELL_SIZE/2)/CELL_SIZE;
	P.IsAlive=B.Look!=LOOK_DEAD;
	P.Kills=B.Kills;
	P.Suicides=B.Suicides;
	P.Points=Points(PlayerScore(B),GetRules());
	return P;
}

int GetTeamPoints(Team T)
{
	return Points(TeamScore(TheGame,TeamNumber(T),""),GetRules());
}

int GetRound(void)
{
	return TheGame.Round;
}

int CountCrates(void)
{
	int Nb=0;
	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			Nb+=TheGame.Tiles[x][y].Type==TILE_CRATE;
	return Nb;
}

//A player does not see the bonus under a crate
std::vector<std::string> LookAt(Cell C)
{
	const struct Tile& B=GetBloc(C);
	std::vector<std::string> Things;
	if(B.Type==TILE_WALL)
		Things.push_back(WALL);
	if(B.Type==TILE_CRATE)
		Things.push_back(CRATE);
	for(int b=0;b<NB_BONUSES;b++)
		if((B.Type==TILE_FLOOR)&&(B.Bonus==BONUS_TYPES[b]))
			Things.push_back(std::string("the bonus ")+BONUSES[b]);

	for(int p=0;p<TheGame.NumPlayers;p++)
	{
		for(int b=0;b<MAX_BOMBS;b++)
			if(TheGame.Bombs[p][b].InUse&&(TheGame.Bombs[p][b].X==C.first-1)&&(TheGame.Bombs[p][b].Y==C.second-1))
				Things.push_back(TheGame.Bombs[p][b].FirstPicture==PICTURE_MINE?MINE:BOMB);
		for(int s=0;s<MAX_BLASTS;s++)
			if(TheGame.Blasts[p][s].InUse&&(TheGame.Blasts[p][s].X==C.first-1)&&(TheGame.Blasts[p][s].Y==C.second-1))
				Things.push_back(BLAST);
	}
	return Things;
}

//The shortest text that gives the same float again
static std::string ExactText(float Value)
{
	char Text[32];
	return std::string(Text,std::to_chars(Text,Text+sizeof(Text),Value).ptr);
}

static std::string DescribeLook(const struct Bomber& B)
{
	const char* const DIRECTIONS[]={"?","left","right","up","down"};
	if(B.Look==LOOK_DEAD)
		return "dead";
	return DIRECTIONS[B.Look]+std::string(" ")+std::to_string(B.Sprite);
}

static std::string DescribeKit(const struct Bomber& B)
{
	std::string Kit="bombs "+std::to_string(B.BombsLeft)+"/"+std::to_string(B.MaxBombs);
	Kit+=" reach "+std::to_string(B.Reach)+" mines "+std::to_string(B.MinesLeft);
	Kit+=B.FuseType==BOMB_LONG?" long":B.FuseType==BOMB_SHORT?" short":"";
	Kit+=B.HasRemote?" remote":"";
	Kit+=B.HasFakes?" fake":"";
	Kit+=B.Steering==-1?" reversed":"";
	return Kit;
}

static void AddThing(std::string* pText,const std::string& Thing)
{
	*pText+=(pText->empty()?"":", ")+Thing;
}

//The bonus under a crate is told too
static std::string DescribeBloc(const struct Tile& B)
{
	std::string Text=B.Type==TILE_WALL?"wall":B.Type==TILE_CRATE?"crate":"";
	for(int b=0;b<NB_BONUSES;b++)
		if(B.Bonus==BONUS_TYPES[b])
			AddThing(&Text,BONUSES[b]);
	return Text;
}

static std::string CellName(int X,int Y)
{
	return "cell "+std::to_string(X+1)+","+std::to_string(Y+1);
}

std::map<std::string,std::string> DescribeAll(void)
{
	std::map<std::string,std::string> All;
	All["round"]=std::to_string(GetRound());
	All["red points"]=std::to_string(GetTeamPoints(Team::Red));
	All["blue points"]=std::to_string(GetTeamPoints(Team::Blue));

	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			All[CellName(x,y)]=DescribeBloc(TheGame.Tiles[x][y]);

	for(int p=0;p<TheGame.NumPlayers;p++)
	{
		const std::string Num=std::to_string(p+1);
		const struct Player P=GetPlayer(p+1);
		All["p"+Num+" x"]=ExactText(TheGame.Bombers[p].X);
		All["p"+Num+" y"]=ExactText(TheGame.Bombers[p].Y);
		All["p"+Num+" look"]=DescribeLook(TheGame.Bombers[p]);
		All["p"+Num+" kit"]=DescribeKit(TheGame.Bombers[p]);
		All["p"+Num+" score"]=std::to_string(P.Points)+" points, "+std::to_string(P.Kills)+" kills, "+std::to_string(P.Suicides)+" suicides";

		for(const struct Bomb& B: TheGame.Bombs[p])
			if(B.InUse)
				AddThing(&All[CellName(B.X,B.Y)],"bomb p"+Num+" "+std::to_string(B.Picture)+" reach "+std::to_string(B.Reach));
		for(const struct Blast& B: TheGame.Blasts[p])
			if(B.InUse)
				AddThing(&All[CellName(B.X,B.Y)],(B.Type==TILE_CRATE?"burning p":"blast p")+Num);
	}

	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			if(All[CellName(x,y)].empty())
				All[CellName(x,y)]="floor";
	return All;
}
