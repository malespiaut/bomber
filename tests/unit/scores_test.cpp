#include "core/scores.h"
#include "core/rules.h"
#include "testgame.h"

static const char* const TEAMS[]={"none","red","blue"};

static struct GameRules GetRules(void)
{
	struct GameRules Rules={};
	Rules.KillPoints=3;
	Rules.SuicidePoints=2;
	return Rules;
}

static void SetPlayer(int Num,const char* Name,int Kills,int Suicides,int Rounds,uint8_t Team=VOID_TEAM)
{
	struct Bomber& P=G.Bombers[Num];
	strcpy(P.Name,Name);
	P.Kills=Kills;
	P.Suicides=Suicides;
	P.Rounds=Rounds;
	P.Team=Team;
}

static void SetPlayers(void)
{
	SetPlayer(0,"Ann",5,1,4,RED_TEAM);
	SetPlayer(1,"Bob",2,3,9,BLUE_TEAM);
	SetPlayer(2,"Cid",1,0,6,RED_TEAM);
	SetPlayer(3,"Dan",0,0,1);
}

static bool Is(const SavedScore& S,const char* Name,uint32_t Kills,uint32_t Suicides,uint32_t Rounds)
{
	return (strcmp(S.Name,Name)==0)&&(S.Kills==Kills)&&(S.Suicides==Suicides)&&(S.Rounds==Rounds);
}

static void TestPoints(void)
{
	CHECK(Points({"",5,1,0},GetRules())==13);
	CHECK(Points({"",0,2,0},GetRules())==-4);
	Points({"",0xffffffff,0xffffffff,0},GetRules()); //From a file: no undefined behaviour
}

static void TestOrder(void)
{
	std::vector<SavedScore> Scores={{"low",1,3,1},{"first",2,3,1},{"more kills",4,6,1},{"second",2,3,9},{"best",3,0,1}};
	SortScores(Scores,GetRules());
	const char* const NAMES[]={"best","more kills","first","second","low"};
	for(int s=0;s<5;s++)
		CHECK(strcmp(Scores[s].Name,NAMES[s])==0);
}

static void TestYield(void)
{
	std::vector<SavedScore> Scores={{"many rounds",10,0,10},{"no round",0,0,0},{"worst",0,5,1},{"6, 2 kills",2,0,1},
		{"6, 2 rounds",4,0,2},{"best",3,0,1},{"6, 1 round",4,3,1},{"long ago",0x10000000,0,0xffffffff}};
	SortScores(Scores,GetRules(),ScoreOrder::ByYield);
	const char* const NAMES[]={"best","6, 1 round","6, 2 rounds","6, 2 kills","many rounds","long ago","no round","worst"};
	for(int s=0;s<8;s++)
	{
		CHECK(strcmp(Scores[s].Name,NAMES[s])==0);
	}
}

static void TestPlayersAlone(void)
{
	SetPlayers();
	const std::vector<SavedScore> Scores=CurrentScores(G,TEAMS,GetRules());
	CHECK((Scores.size()==4)&&Is(Scores[0],"Ann",5,1,4)&&Is(Scores[3],"Dan",0,0,1));
}

static void TestTeams(void)
{
	struct GameRules Rules=GetRules();
	Rules.IsTeamPlay=true;
	SetPlayers();
	std::vector<SavedScore> Scores=CurrentScores(G,TEAMS,Rules);
	CHECK(Scores.size()==3);
	CHECK(Is(Scores[0],"Dan",0,0,1)&&Is(Scores[1],"red",6,1,6)&&Is(Scores[2],"blue",2,3,9));

	G.Bombers[1].InGame=false;
	Scores=CurrentScores(G,TEAMS,Rules);
	CHECK((Scores.size()==2)&&Is(Scores[1],"red",6,1,6));
}

//What was in the memory before does not go into the file
static void TestShorterName(void)
{
	SetPlayer(0,"a long name",0,0,1);
	SetPlayer(0,"Ann",0,0,1);
	const SavedScore Score=PlayerScore(G.Bombers[0]);
	for(size_t c=3;c<sizeof(Score.Name);c++)
		CHECK(Score.Name[c]==0);
}

//They share one line, as in the game of 2000
static void TestSameName(void)
{
	SetPlayer(0,"Ann",5,1,4);
	SetPlayer(1,"Ann",2,3,4);
	KeepScore(G,PlayerScore(G.Bombers[0]),GetRules());
	KeepScore(G,PlayerScore(G.Bombers[1]),GetRules());
	CHECK((G.Scores.size()==1)&&Is(G.Scores[0],"Ann",2,3,4));
}

static void FillScores(void)
{
	for(int s=0;s<MAX_SCORES;s++)
	{
		SavedScore Score={"",s==2?1u:5u+s,0,0};
		sprintf(Score.Name,"left%d",s);
		KeepScore(G,Score,GetRules());
	}
}

static void TestFull(void)
{
	FillScores();
	CHECK(G.Scores.size()==MAX_SCORES);
	KeepScore(G,{"same",1,0,1},GetRules());
	CHECK(strcmp(G.Scores[2].Name,"left2")==0); //Not better than the lowest
	KeepScore(G,{"better",2,0,1},GetRules());
	CHECK((G.Scores.size()==MAX_SCORES)&&Is(G.Scores[2],"better",2,0,1));
	KeepScore(G,{"left7",0,0,1},GetRules());
	CHECK(Is(G.Scores[7],"left7",0,0,1));
}

static void TestPlayerLeaves(void)
{
	struct GameRules Rules=GetRules();
	SetPlayers();
	KeepLeaver(G,0,TEAMS,Rules);
	CHECK((G.Scores.size()==1)&&Is(G.Scores[0],"Ann",5,1,4));

	Rules.IsTeamPlay=true;
	KeepLeaver(G,0,TEAMS,Rules);
	CHECK((G.Scores.size()==2)&&Is(G.Scores[1],"red",6,1,6));
	KeepLeaver(G,3,TEAMS,Rules);
	CHECK((G.Scores.size()==3)&&Is(G.Scores[2],"Dan",0,0,1));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestPoints);
	RUN(TestOrder);
	RUN(TestYield);
	RUN(TestPlayersAlone);
	RUN(TestTeams);
	RUN(TestShorterName);
	RUN(TestSameName);
	RUN(TestFull);
	RUN(TestPlayerLeaves);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
