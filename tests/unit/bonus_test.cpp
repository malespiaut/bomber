#include "core/bonus.h"
#include "core/rules.h"
#include "testgame.h"

static const uint32_t NOW=50000;

static struct GameRules GetRules(void)
{
	struct GameRules Rules={};
	Rules.MostBombs=5;
	Rules.ReversedMs=10000;
	Rules.FuseMs=15000;
	return Rules;
}

//Player 1 finds it in the middle
static void Take(uint8_t Bonus,const struct GameRules& Rules)
{
	MoveTo(0,10,7);
	G.Tiles[10][7].Bonus=Bonus;
	G.Events.clear();
	G.Now=NOW;
	TakeBonus(G,0,Rules);
	CHECK(G.Tiles[10][7].Bonus==0);
	CHECK(CountEvents(EventType::BonusGone)==1);
}

static bool HasEvent(EventType Type,int Player,int Other)
{
	for(const struct Event& E: G.Events)
		if((E.Type==Type)&&(E.Player==Player)&&(E.Other==Other))
			return true;
	return false;
}

static void TestNothingToTake(void)
{
	TakeBonus(G,0,GetRules());
	G.Tiles[0][0]={TILE_CRATE,BONUS_LONGER_BLAST,0,0};
	TakeBonus(G,0,GetRules());
	CHECK(G.Events.empty()&&(G.Bombers[0].Reach==2)&&(G.Tiles[0][0].Bonus==BONUS_LONGER_BLAST));

	//A number without bonus goes away without a sound
	Take(13,GetRules());
	CHECK(G.Events.size()==1);
}

static void TestReach(void)
{
	Take(BONUS_LONGER_BLAST,GetRules());
	CHECK((G.Bombers[0].Reach==3)&&(G.Bombers[1].Reach==2)&&(CountEvents(EventType::BonusHeard)==1));
	Take(BONUS_LONGEST_BLAST,GetRules());
	CHECK(G.Bombers[0].Reach==20);
	Take(BONUS_LONGER_BLAST,GetRules());
	CHECK(G.Bombers[0].Reach==20);
}

static void TestMoreBombs(void)
{
	G.Bombers[0].BombsLeft=0; //One is on the board
	for(int n=2;n<=5;n++)
	{
		Take(BONUS_MORE_BOMBS,GetRules());
		CHECK((G.Bombers[0].MaxBombs==n)&&(G.Bombers[0].BombsLeft==n-1));
	}
	Take(BONUS_MORE_BOMBS,GetRules());
	CHECK((G.Bombers[0].MaxBombs==5)&&(G.Bombers[0].BombsLeft==4));
}

static void TestKit(void)
{
	Take(BONUS_FAKE_BOMBS,GetRules());
	CHECK(G.Bombers[0].HasFakes&&!G.Bombers[0].HasRemote);
	Take(BONUS_REMOTE_BOMBS,GetRules());
	CHECK(G.Bombers[0].HasRemote);

	for(int n=1;n<=6;n++)
	{
		Take(BONUS_MORE_MINES,GetRules());
		CHECK(G.Bombers[0].MinesLeft==(n<5?n:5));
	}
}

static void TestNormalFuse(void)
{
	struct GameRules Rules=GetRules();
	G.Bombers[0].FuseType=BOMB_LONG;
	G.Bombers[0].Steering=-1;
	Take(BONUS_NORMAL_FUSE,Rules);
	CHECK((G.Bombers[0].FuseType==BOMB_NORMAL)&&(G.Bombers[0].Steering==-1));
	Rules.NormalFuseEndsReversed=true;
	Take(BONUS_NORMAL_FUSE,Rules);
	CHECK(G.Bombers[0].Steering==1);
}

static bool IsHit(int p,uint8_t Bonus)
{
	const struct Bomber& P=G.Bombers[p];
	switch(Bonus)
	{
	case BONUS_LONG_FUSE:
		return (P.FuseType==BOMB_LONG)&&(P.FuseAt==NOW);
	case BONUS_SHORT_FUSE:
		return (P.FuseType==BOMB_SHORT)&&(P.FuseAt==NOW);
	}
	return (P.Steering==-1)&&(P.ReversedAt==NOW);
}

static const uint8_t FOR_ENEMIES[]={BONUS_LONG_FUSE,BONUS_SHORT_FUSE,BONUS_REVERSED_KEYS};
static const EventType ENEMY_EVENTS[]={EventType::LongFuseGiven,EventType::ShortFuseGiven,EventType::KeysReversed};

static void TestVictims(void)
{
	for(int b=0;b<3;b++)
	{
		int Hits[MAX_PLAYERS]={};
		for(int t=0;t<300;t++)
		{
			const struct Random Dice=G.Dice;
			Setup();
			G.Dice=Dice;
			G.Bombers[2].Look=LOOK_DEAD;
			Take(FOR_ENEMIES[b],GetRules());
			CHECK(CountEvents(EventType::CowHeard)==1);
			for(int p=0;p<MAX_PLAYERS;p++)
				if(IsHit(p,FOR_ENEMIES[b]))
				{
					Hits[p]++;
					CHECK(HasEvent(ENEMY_EVENTS[b],0,p));
				}
		}
		CHECK((Hits[0]==0)&&(Hits[2]==0)&&(Hits[1]>100)&&(Hits[3]>100)&&(Hits[1]+Hits[3]==300));
	}
}

static void TestSparesTeam(void)
{
	struct GameRules Rules=GetRules();
	Rules.IsTeamPlay=true;
	G.Bombers[0].Team=G.Bombers[1].Team=G.Bombers[2].Team=RED_TEAM;
	G.Bombers[3].Team=BLUE_TEAM;
	for(int t=0;t<20;t++)
	{
		Take(BONUS_REVERSED_KEYS,Rules);
		CHECK((G.Bombers[1].Steering==1)&&(G.Bombers[2].Steering==1)&&(G.Bombers[3].Steering==-1));
	}

	//Players without a team are enemies
	G.Bombers[0].Team=G.Bombers[3].Team=VOID_TEAM;
	G.Bombers[1].Look=G.Bombers[2].Look=LOOK_DEAD;
	Take(BONUS_LONG_FUSE,Rules);
	CHECK(G.Bombers[3].FuseType==BOMB_LONG);

	//Teams do not count in a match without teams
	Setup();
	G.NumPlayers=2;
	G.Bombers[0].Team=G.Bombers[1].Team=RED_TEAM;
	Take(BONUS_LONG_FUSE,GetRules());
	CHECK(G.Bombers[1].FuseType==BOMB_LONG);
}

//Draws nothing, or the rest of the match would change
static void TestNoVictim(void)
{
	for(int p=1;p<MAX_PLAYERS;p++)
		G.Bombers[p].Look=LOOK_DEAD;
	const uint32_t Before=G.Dice.State;
	for(uint8_t Bonus: FOR_ENEMIES)
	{
		Take(Bonus,GetRules());
		CHECK(G.Events.size()==1);
	}
	CHECK((G.Dice.State==Before)&&(G.Bombers[0].FuseType==BOMB_NORMAL)&&(G.Bombers[0].Steering==1));
}

static void TestEndOfBonuses(void)
{
	struct Bomber& P=G.Bombers[1];
	SetFuse(P,BOMB_SHORT,NOW);
	ReverseKeys(P,NOW,NOW,GetRules());
	EndBonuses(P,NOW+9999,GetRules());
	CHECK((P.FuseType==BOMB_SHORT)&&(P.Steering==-1));
	EndBonuses(P,NOW+10000,GetRules());
	CHECK((P.FuseType==BOMB_SHORT)&&(P.Steering==1));
	EndBonuses(P,NOW+14999,GetRules());
	CHECK(P.FuseType==BOMB_SHORT);
	EndBonuses(P,NOW+15000,GetRules());
	CHECK(P.FuseType==BOMB_NORMAL);

	//Two seconds for a bot
	P.Keys=FIRST_BOT_KEYS;
	ReverseKeys(P,NOW,NOW,GetRules());
	EndBonuses(P,NOW+1999,GetRules());
	CHECK(P.Steering==-1);
	EndBonuses(P,NOW+2000,GetRules());
	CHECK(P.Steering==1);
}

static void TestBlowUpAll(void)
{
	MoveTo(1,5,5);
	G.Now=NOW;
	PlaceBomb(G,1,BOMB_NORMAL);
	MoveTo(2,15,10);
	PlaceBomb(G,2,BOMB_REMOTE);
	Take(BONUS_BLOW_UP_ALL,GetRules());
	CHECK(!G.Bombs[1][0].InUse&&!G.Bombs[2][0].InUse);
	CHECK((G.NumBlasts[1]==9)&&(G.NumBlasts[2]==9));
	CHECK((CountEvents(EventType::BombExploded)==2)&&HasEvent(EventType::AllBlownUp,0,-1));
}

static void SetNuclearBoard(void)
{
	G.Tiles[5][5]={TILE_CRATE,BONUS_LONGER_BLAST,0,0};
	G.Tiles[6][5]={TILE_FLOOR,BONUS_REMOTE_BOMBS,0,0};
	G.Tiles[7][5]={TILE_FLOOR,BONUS_LONGER_BLAST,0,0};
	G.Tiles[8][5]={TILE_WALL,0,0,0};
	G.Bombers[1].MaxBombs=3;
	G.Bombers[1].BombsLeft=1; //Two are on the board
	G.Bombers[1].HasRemote=1;
}

static void TestNuclear(void)
{
	SetNuclearBoard();
	Take(BONUS_NUCLEAR,GetRules());
	CHECK((G.Tiles[5][5].Type==TILE_FLOOR)&&(G.Tiles[5][5].Bonus==0));
	CHECK((G.Tiles[6][5].Bonus==BONUS_REMOTE_BOMBS)&&(G.Tiles[7][5].Bonus==BONUS_LONGER_BLAST));
	CHECK(G.Tiles[8][5].Type==TILE_WALL);
	for(int p=0;p<MAX_PLAYERS;p++)
		CHECK((G.Bombers[p].MaxBombs==5)&&(G.Bombers[p].Reach==20));
	CHECK((G.Bombers[0].BombsLeft==5)&&(G.Bombers[1].BombsLeft==3)&&G.Bombers[1].HasRemote);
	CHECK(CountEvents(EventType::NuclearTaken)==1);

	struct GameRules Rules=GetRules();
	Rules.NuclearTakesRemote=Rules.NuclearRemovesRemote=true;
	SetNuclearBoard();
	Take(BONUS_NUCLEAR,Rules);
	CHECK((G.Tiles[6][5].Bonus==0)&&(G.Tiles[7][5].Bonus==BONUS_LONGER_BLAST)&&!G.Bombers[1].HasRemote);
}

static bool IsAt(int Num,int X,int Y)
{
	return (G.Bombers[Num].X==X*32+16)&&(G.Bombers[Num].Y==Y*32+16);
}

//Only one cell is free
static void TestTeleport(void)
{
	for(auto& Column: G.Tiles)
		for(struct Tile& T: Column)
			T.Type=TILE_WALL;
	G.Tiles[10][7].Type=TILE_FLOOR;
	G.Tiles[10][7].Blocked=BLOCKED_BY_BOMB;
	G.Tiles[3][4].Type=TILE_FLOOR;
	G.Bombers[2].Look=LOOK_DEAD;

	int Moves[MAX_PLAYERS]={};
	for(int t=0;t<300;t++)
	{
		for(int p=0;p<MAX_PLAYERS;p++)
			MoveTo(p,p,0);
		Take(BONUS_TELEPORT,GetRules());
		CHECK((CountEvents(EventType::Teleported)==1)&&(CountEvents(EventType::TeleportHeard)==1));
		for(int p=0;p<MAX_PLAYERS;p++)
			if(IsAt(p,3,4))
			{
				Moves[p]++;
				CHECK(HasEvent(EventType::Teleported,0,p));
			}
	}
	CHECK((Moves[0]>60)&&(Moves[1]>60)&&(Moves[2]==0)&&(Moves[3]>60)&&(Moves[0]+Moves[1]+Moves[3]==300));
}

static void TestTeleportOther(void)
{
	struct GameRules Rules=GetRules();
	G.NumPlayers=2;
	G.Bombers[0].Look=LOOK_DEAD; //So the other one is chosen
	Rules.IsRemote[1]=true;
	MoveTo(1,1,1);
	Take(BONUS_TELEPORT,Rules);
	CHECK(IsAt(1,1,1)&&HasEvent(EventType::Teleported,0,1));
}

static void TestTeleportOnFullBoard(void)
{
	for(auto& Column: G.Tiles)
	{
		for(struct Tile& T: Column)
		{
			T.Blocked=BLOCKED_BY_BOMB;
		}
	}
	const float X=G.Bombers[1].X;
	Take(BONUS_TELEPORT,GetRules());
	CHECK((G.Dice.State==1)&&(G.Bombers[0].X==10*32+16)&&(G.Bombers[1].X==X)&&(CountEvents(EventType::Teleported)==0));
	G.Tiles[3][4].Blocked=0;
	Take(BONUS_TELEPORT,GetRules());
	CHECK(CountEvents(EventType::Teleported)==1);
}

//The host of a network match moves all
static void TestTeleportForAll(void)
{
	struct GameRules Rules=GetRules();
	Rules.IsRemote[0]=Rules.IsRemote[1]=Rules.IsRemote[2]=Rules.IsRemote[3]=true;
	for(const bool IsForAll: {false,true})
	{
		Rules.DecidesForAll=IsForAll;
		for(int n=0;n<10;n++)
		{
			Take(BONUS_TELEPORT,Rules);
			for(const struct Event& E: G.Events)
			{
				if(E.Type==EventType::Teleported)
				{
					const struct Bomber& P=G.Bombers[E.Other];
					CHECK(((TileOf(P.X)==E.X)&&(TileOf(P.Y)==E.Y))==IsForAll);
				}
			}
		}
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestNothingToTake);
	RUN(TestReach);
	RUN(TestMoreBombs);
	RUN(TestKit);
	RUN(TestNormalFuse);
	RUN(TestVictims);
	RUN(TestSparesTeam);
	RUN(TestNoVictim);
	RUN(TestEndOfBonuses);
	RUN(TestBlowUpAll);
	RUN(TestNuclear);
	RUN(TestTeleport);
	RUN(TestTeleportOther);
	RUN(TestTeleportOnFullBoard);
	RUN(TestTeleportForAll);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
