//What one program of a match tells of it, and another one writes down
#include "net/changes.h"
#include <functional>
#include "check.h"
#include "core/scores.h"
#include "gametext.h"
#include "netmatchgame.h"

struct KnownGame
{
	Game G={};
	Seats S={};
};

static KnownGame Host;
static GameOptions Options;

//Four bots, two of them in a team
static void Setup(void)
{
	Options=UsualOptions();
	Options.TEAMPLAY=true;
	Options.SDDEATH_TOUT=15000;
	Options.NBMINE=2;
	Options.NBBOMB=3;
	Host={};
	Host.G.Now=5000;
	Host.G.Dice.State=39;
	StartMatch(Host.G);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		const std::string Name="Émile "+std::to_string(p);
		AddPlayer(Host.G,p,Name.c_str(),RulesOf(Options));
		Bomber& P=Host.G.Bombers[p];
		P.InGame=true;
		P.Keys=FIRST_BOT_KEYS+p;
		P.Team=p%2==0?RED_TEAM:VOID_TEAM;
		Host.S.Ids[p]=1+p/2;
		Host.G.NumPlayers++;
	}
	NewRound(Host.G,Options);
}

//Through bytes, as in a real match
static std::optional<ChangesMessage> Send(const ChangesMessage& M)
{
	const auto Read=ReadMessage(WriteMessage(M));
	CHECK(Read.has_value());
	return Read?std::optional<ChangesMessage>(std::get<ChangesMessage>(*Read)):std::nullopt;
}

static bool Update(KnownGame& To,bool IsWhole)
{
	const KnownGame Nothing;
	const KnownGame& Known=IsWhole?Nothing:To;
	const auto M=Send({1,Host.G.Now,IsWhole,{},CompareGames(Known.G,Known.S,Host.G,Host.S)});
	return M&&ApplyChanges(To.G,To.S,*M);
}

static bool AreSame(const KnownGame& A,const KnownGame& B)
{
	return (TextOf(A.G)==TextOf(B.G))&&(A.S.Roster==B.S.Roster)&&(memcmp(A.S.Ids,B.S.Ids,sizeof(A.S.Ids))==0)&&(memcmp(A.S.Jumps,B.S.Jumps,sizeof(A.S.Jumps))==0)
		&&CompareGames(A.G,A.S,B.G,B.S).empty();
}

static void TestWholeMatch(void)
{
	KnownGame Client;
	int NumRounds=0,NumWrong=0;
	for(int s=0;s<12000;s++)
	{
		if(Play(Host.G,Options))
		{
			NumRounds++;
			NewRound(Host.G,Options);
			for(int p=0;p<Host.G.NumPlayers;p++)
			{
				Host.S.Jumps[p]++;
			}
		}
		if(s==6000)
		{
			TakeOutPlayer(Host.G,Host.S,1);
			Host.S.Roster++;
			CHECK(ApplyChanges(Client.G,Client.S,{1,Host.G.Now,false,{},{PlayerLeftRecord{1}}}));
		}
		NumWrong+=!Update(Client,false)||((s%10==0)&&!AreSame(Client,Host));
		if(s%50==0) //Somebody who knew nothing, or another match
		{
			KnownGame New;
			New.G.Scores.resize(MAX_SCORES);
			New.G.NumPlayers=MAX_PLAYERS;
			New.G.Bombs[3][95].InUse=true;
			NumWrong+=!Update(New,true)||!AreSame(New,Host)||(New.G.Now!=Host.G.Now);
		}
	}
	CHECK((NumWrong==0)&&(NumRounds>=3));
}

//One that stays wrong would send its record again and again, one that is missed never goes out
static void TestEachField(void)
{
	while(Host.G.NumBlasts[0]==0||!Host.G.Blasts[0][0].InUse||!Host.G.Bombs[1][0].InUse) //All kinds of things are there
	{
		if(Play(Host.G,Options))
		{
			NewRound(Host.G,Options);
		}
	}
	KnownGame Before;
	CHECK(Update(Before,true)&&AreSame(Before,Host));

	using Change=std::function<void(Game&,Seats&)>;
	const Change CHANGES[]={
		[](Game& G,Seats&) {G.Tiles[19][14].Type=TILE_WALL;},
		[](Game& G,Seats&) {G.Tiles[3][4].Bonus=(G.Tiles[3][4].Bonus+1)%NUM_BONUS;},
		[](Game& G,Seats&) {G.Tiles[3][4].FloorPicture^=1;},
		[](Game& G,Seats&) {G.Tiles[3][4].Blocked^=BLOCKED_BY_BLAST;},
		[](Game& G,Seats&) {G.Bombs[1][0].X^=1;},
		[](Game& G,Seats&) {G.Bombs[1][0].Y^=1;},
		[](Game& G,Seats&) {G.Bombs[1][0].FirstPicture=PICTURE_REMOTE;},
		[](Game& G,Seats&) {G.Bombs[1][0].LitAt++;},
		[](Game& G,Seats&) {G.Bombs[1][0].Reach++;},
		[](Game& G,Seats&) {G.Bombs[1][0].TriggerReach++;},
		[](Game& G,Seats&) {G.Bombs[1][0].MustExplode^=1;},
		[](Game& G,Seats&) {G.Bombs[1][0].InUse=false;},
		[](Game& G,Seats&) {G.Bombs[3][95]={3,4,0,0,77,FUSE_PICTURE_MS,0,true,1,0,0};},
		[](Game& G,Seats&) {G.Blasts[0][0].X^=1;},
		[](Game& G,Seats&) {G.Blasts[0][0].Y^=1;},
		[](Game& G,Seats&) {G.Blasts[0][0].Type^=1;},
		[](Game& G,Seats&) {G.Blasts[0][0].LitAt++;},
		[](Game& G,Seats&) {G.Blasts[0][0].InUse=false;},
		[](Game& G,Seats&) {G.Blasts[2][255]={3,4,0,true,77,BLAST_PICTURE_MS,TILE_FLOOR};},
		[](Game& G,Seats&) {G.Bombers[1].InGame=false;},
		[](Game& G,Seats&) {G.Bombers[1].Look=G.Bombers[1].Look==LOOK_DEAD?LOOK_RIGHT:LOOK_DEAD;},
		[](Game& G,Seats&) {G.Bombers[1].Keys=1;},
		[](Game& G,Seats&) {G.Bombers[1].HasRemote^=1;},
		[](Game& G,Seats&) {G.Bombers[1].HasFakes^=1;},
		[](Game& G,Seats&) {G.Bombers[1].Steering*=-1;},
		[](Game& G,Seats&) {G.Bombers[1].Name[3]='X';},
		[](Game& G,Seats&) {G.Bombers[1].Team=BLUE_TEAM;},
		[](Game& G,Seats&) {G.Bombers[1].MaxBombs++;},
		[](Game& G,Seats&) {G.Bombers[1].BombsLeft++;},
		[](Game& G,Seats&) {G.Bombers[1].Reach++;},
		[](Game& G,Seats&) {G.Bombers[1].MinesLeft++;},
		[](Game& G,Seats&) {G.Bombers[1].FuseType=G.Bombers[1].FuseType==BOMB_LONG?BOMB_SHORT:BOMB_LONG;},
		[](Game& G,Seats&) {G.Bombers[1].FuseAt++;},
		[](Game& G,Seats&) {G.Bombers[1].ReversedAt++;},
		[](Game& G,Seats&) {G.Bombers[1].Kills++;},
		[](Game& G,Seats&) {G.Bombers[1].Suicides++;},
		[](Game& G,Seats&) {G.Bombers[1].Rounds++;},
		[](Game& G,Seats&) {G.Round++;},
		[](Game& G,Seats&) {G.StartedAt++;},
		[](Game& G,Seats&) {G.WonAt++;},
		[](Game& G,Seats&) {G.IsSudden=!G.IsSudden;},
		[](Game& G,Seats&) {G.WallsAt++;},
		[](Game& G,Seats&) {G.WallColumn^=1;},
		[](Game& G,Seats&) {G.SecondsLeft^=1;},
		[](Game& G,Seats&) {G.Scores.push_back({"left",1,2,3});},
		[](Game&,Seats& S) {S.Ids[1]++;},
		[](Game&,Seats& S) {S.Jumps[1]++;},
		[](Game&,Seats& S) {S.Roster++;},
	};
	for(size_t c=0;c<std::size(CHANGES);c++)
	{
		KnownGame Client=Before;
		CHANGES[c](Host.G,Host.S);
		const bool IsSeen=CompareGames(Client.G,Client.S,Host.G,Host.S).size()==1;
		if(!IsSeen||!Update(Client,false)||!AreSame(Client,Host))
		{
			printf("change %d\n",int(c));
			CHECK(!"change");
		}
		Before=Client;
	}
}

//A walk goes with PLACES. Only a jump counts here
static void TestPlaces(void)
{
	KnownGame Client;
	CHECK(Update(Client,true));
	const float X=Client.G.Bombers[1].X;
	CHECK(X==Host.G.Bombers[1].X);
	Host.G.Bombers[1].X=200;
	CHECK(CompareGames(Client.G,Client.S,Host.G,Host.S).empty());
	Host.G.Bombers[1].Kills++;
	CHECK(Update(Client,false)&&(Client.G.Bombers[1].X==X));
	Host.S.Jumps[1]++;
	CHECK(Update(Client,false)&&(Client.G.Bombers[1].X==200));
}

//What the records leave out. Without the time of a picture, a bomb would divide by 0
static void TestRest(void)
{
	while(!Play(Host.G,Options)) {}
	KnownGame Client;
	CHECK(Update(Client,true));
	CHECK((Client.G.Bombers[2].Color==2)&&(Client.G.Bombers[2].Keys==FIRST_BOT_KEYS+2));
	NewRound(Host.G,Options);
	CHECK(Update(Client,false)&&(CountSides(Client.G,Among::Living)==3));
	for(int s=0;s<400;s++)
	{
		Play(Host.G,Options);
		CHECK(Update(Client,false));
		Play(Client.G,Options); //It could go on as the host: no crash
		CHECK(Update(Client,true));
	}
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		CHECK((Client.G.NumBombs[p]<=Host.G.NumBombs[p])&&(Client.G.NumBlasts[p]<=Host.G.NumBlasts[p]));
	}
}

//Each language has its own word for a team
static void TestTeamScores(void)
{
	Host.G.Bombers[0].Kills=3;
	Host.G.Bombers[2].Kills=4;
	KeepLeaver(Host.G,0,TEAM_MARKS,RulesOf(Options));
	KnownGame Client;
	CHECK(Update(Client,true)&&AreSame(Client,Host));
	CHECK(Client.G.Scores.size()==2);
	CHECK((strcmp(Client.G.Scores[0].Name,"Émile 0")==0)&&(Client.G.Scores[0].Kills==3));
	CHECK((strcmp(Client.G.Scores[1].Name,TEAM_MARKS[RED_TEAM])==0)&&(Client.G.Scores[1].Kills==7));
}

//Right as a message, but not for this match
static void TestImpossible(void)
{
	TakeOutPlayer(Host.G,Host.S,3);
	KnownGame Client;
	CHECK(Update(Client,true));
	const KnownGame Before=Client;
	PlayerRecord Player={};
	Player.Id=1;
	Player.Name="x";
	Player.FuseType=BOMB_NORMAL;
	Player.At={16,16};
	const auto With=[&](int Number) {Player.Number=Number;return Player;};
	const TileRecord Tile={{0,0},{TILE_WALL,0,0,0}};
	const std::vector<Record> WRONG[]={
		{Tile,PlayerLeftRecord{3}},
		{Tile,BombRecord{3,0,{0,0},PICTURE_NORMAL,0,1,0,0}},
		{Tile,BlastRecord{3,0,{0,0},TILE_FLOOR,0}},
		{Tile,LeftScoreRecord{1,VOID_TEAM,"x",0,0,0}},
		{PlayerLeftRecord{0},Tile,With(3)},
	};
	for(const auto& Records: WRONG)
	{
		const auto M=Send({1,1,false,{},Records});
		CHECK(M&&!ApplyChanges(Client.G,Client.S,*M)&&AreSame(Client,Before)&&(Client.G.Now==Before.G.Now));
	}
	CHECK(!ApplyChanges(Client.G,Client.S,{1,1,true,{},{With(1)}}));
	CHECK(AreSame(Client,Before));
	CHECK(ApplyChanges(Client.G,Client.S,{1,1,false,{},{With(3)}})&&(Client.G.NumPlayers==MAX_PLAYERS));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestWholeMatch);
	RUN(TestEachField);
	RUN(TestPlaces);
	RUN(TestRest);
	RUN(TestTeamScores);
	RUN(TestImpossible);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
