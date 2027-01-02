//Whole matches over a network in memory, with delay and lost packets: all programs have the same one
#include "core/bomb.h"
#include "core/bonus.h"
#include "party.h"

static GameOptions ShortRounds(void)
{
	GameOptions Options=UsualOptions();
	Options.SDDEATH_TOUT=30000;
	return Options;
}

struct Quality
{
	const char* szName;
	Line Each; //Of a client. So there and back is twice that
	int NumRounds;
	uint32_t NumSeeds; //It takes long
	uint32_t MostBehindMs; //The picture, on average
};

static void TestSameForAll(void)
{
	const Quality ALL[]={
		{"good",{0,0,0},3,2,35},
		{"100 ms, 5%",{100,20,5},10,3,200},
		{"250 ms, 10%",{250,50,10},3,2,540},
	};
	for(const Quality& Q: ALL)
	{
		for(uint32_t Seed=1;Seed<=Q.NumSeeds;Seed++)
		{
			Party P({Human("host")},Seed);
			P.H->SetRules(ShortRounds(),"");
			P.Join({Human("a")},Q.Each);
			P.Join({Human("b")},Q.Each);
			P.Join({Human("c")},Q.Each);
			P.Run(3000);
			bool IsLost=false;
			bool WasSudden=false;
			for(int s=0;(s<1200)&&(P.NumRounds<Q.NumRounds+1);s++)
			{
				P.Run(1000);
				WasSudden=WasSudden||P.G.IsSudden;
				for(const auto& p: P.Clients)
				{
					IsLost=IsLost||!p->C->IsPlaying();
				}
			}
			const bool IsSame=P.AreAllSame();
			int NumKills=0;
			for(int p=0;p<P.G.NumPlayers;p++)
			{
				NumKills+=P.G.Bombers[p].Kills;
			}
			printf("%s, seed %u: %d rounds, %d kills, compared %d times, %d wrong\n",Q.szName,unsigned(Seed),P.NumRounds,NumKills,P.NumCompared,P.NumWrong);
			printf("	picture %u ms behind, stood still %u of %u ms, %u at once, put back %d times, %d deaths, %d late, %d undone\n",unsigned(P.BehindMs/P.PlayedMs),unsigned(P.WaitedMs),unsigned(P.PlayedMs),unsigned(P.MostWaitedMs),P.NumPutBack,P.NumDeaths,P.NumLateDeaths,P.NumUndone);
			CHECK(P.NumWrongStarts==0);
			CHECK(P.BehindMs/P.PlayedMs<=Q.MostBehindMs);
			if(Q.Each.DelayMs<=100) //Nobody notices the line
			{
				CHECK((P.WaitedMs==0)&&(P.NumPutBack<=2)&&(P.NumDeaths>0)&&(P.NumLateDeaths+P.NumUndone==0));
			}
			CHECK(IsSame&&!IsLost&&WasSudden);
			CHECK((P.NumRounds>Q.NumRounds)&&(NumKills>0));
			CHECK((P.NumCompared>1000)&&(P.NumWrong==0));
		}
	}
}

//Three programs on a board without crates, each line 100 ms long. Nobody plays alone
struct Scene: Party
{
	Game& Seen(int c) const {return const_cast<Game&>(Clients[c]->C->Picture());}

	explicit Scene(const Line& Each={100,0,0}): Party({Human("host")},41)
	{
		GameOptions Options=UsualOptions();
		const uint8_t STARTS[]={2,2, 10,7, 16,12, 2,12};
		std::copy(STARTS,STARTS+2*MAX_PLAYERS,Options.StartPos);
		Options.BLOC_COND=0;
		Options.SDDEATH_TOUT=0;
		H->SetRules(Options,"");
		ArePlaying=false;
		ShortestStep=LongestStep=10;
		Join({Human("a")},Each);
		Join({Human("b")},Each);
		Run(1000);
		MapPlan Plan=DefaultMap();
		for(int x=0;x<BOARD_WIDTH;x++)
		{
			for(int y=0;y<BOARD_HEIGHT;y++)
			{
				Plan.IsWall[x][y]=(x==0)||(y==0)||(x==BOARD_WIDTH-1)||(y==BOARD_HEIGHT-1);
			}
		}
		NewRound(G,H->Options(),Plan);
		Run(500);
	}

	void PutBonus(int X,int Y,uint8_t Bonus)
	{
		G.Tiles[X][Y].Bonus=Bonus;
		Run(300);
	}

	void PutBlast(int Owner,int X,int Y)
	{
		G.Blasts[Owner][0]={uint8_t(X),uint8_t(Y),0,true,G.Now,BLAST_PICTURE_MS,TILE_FLOOR};
		CountBlasts(G);
	}

	//Presses it once, in program n
	void Press(int n,bool Actions::*Key)
	{
		Keys[n].*Key=true;
		Run(10);
		Keys[n]={};
	}

	static int CountBombs(const Game& Of,int Owner)
	{
		int Nb=0;
		for(const Bomb& B: Of.Bombs[Owner])
		{
			Nb+=B.InUse;
		}
		return Nb;
	}

	bool IsDeadFor(const Game& Of,int p) const {return Of.Bombers[p].Look==LOOK_DEAD;}

	//Runs until the event arrives in the picture of client c
	bool Hears(int c,EventType Type,uint32_t Ms=1000)
	{
		for(;Ms>0;Ms-=10)
		{
			Run(10);
			for(const Event& E: Seen(c).Events)
			{
				if(E.Type==Type)
				{
					return true;
				}
			}
		}
		return false;
	}
};

//Step by step the same as in a match on this computer alone
static void TestOwnPlayerAtOnce(void)
{
	Scene P;
	Game Local=P.Seen(0);
	const GameRules Rules=RulesOf(P.H->Options());
	const Actions KEYS[]={{false,false,false,true},{},{true,false,true,false},{false,true,false,false,true},{false,true,false,true}};
	for(int s=0;s<250;s++)
	{
		P.Keys[1]=KEYS[s/50];
		P.Run(10);
		StepInput In={};
		In.Held[1]=P.Keys[1];
		Local.Now+=10;
		Local.StepSeconds=0.01f;
		StepMatch(Local,In,Rules);
		const Bomber& A=P.Seen(0).Bombers[1];
		const Bomber& B=Local.Bombers[1];
		const bool IsSame=(A.X==B.X)&&(A.Y==B.Y)&&(A.Look==B.Look)&&(A.Sprite==B.Sprite);
		CHECK(IsSame&&(P.CountBombs(P.Seen(0),1)==P.CountBombs(Local,1)));
		if(!IsSame)
		{
			break;
		}
	}
	CHECK(P.CountBombs(P.Seen(0),1)>0);
}

//Both see it go at once, one gets it
static void TestBonusForTwo(void)
{
	Scene P;
	P.G.Bombers[1].X=10*32+16;
	P.G.Bombers[2].X=12*32+16;
	P.G.Bombers[2].Y=7*32+16;
	P.G.StartedAt=P.G.Now; //To put them there
	P.PutBonus(11,7,BONUS_MORE_BOMBS);
	P.Run(300);
	const int Before=P.G.Bombers[1].MaxBombs+P.G.Bombers[2].MaxBombs;
	P.Keys[1].Right=true;
	P.Keys[2].Left=true;
	int NumGone=0;
	for(int s=0;(s<40)&&(P.G.Tiles[11][7].Bonus!=0);s++)
	{
		P.Run(10);
		NumGone+=(P.Seen(0).Tiles[11][7].Bonus==0)&&(P.Seen(1).Tiles[11][7].Bonus==0)&&(P.G.Tiles[11][7].Bonus!=0);
	}
	CHECK(NumGone>5);
	P.Keys[1]=P.Keys[2]={};
	P.Run(500);
	CHECK(P.G.Bombers[1].MaxBombs+P.G.Bombers[2].MaxBombs==Before+1);
	CHECK(P.AreAllSame());
}

static void TestBurnBeforeBomb(void)
{
	Scene P;
	P.PutBlast(0,10,7);
	while(!P.IsDeadFor(P.Seen(0),1)&&(P.Seen(0).Blasts[0][0].LitAt!=P.G.Blasts[0][0].LitAt))
	{
		P.Run(10);
	}
	P.Keys[1].Bomb=true;
	P.Run(10);
	CHECK(P.IsDeadFor(P.Seen(0),1)&&!P.IsDeadFor(P.Clients[0]->C->Match(),1)); //At once
	P.Run(1000);
	CHECK(P.IsDeadFor(P.G,1)&&(P.CountBombs(P.G,1)==0)&&(P.G.Bombers[0].Kills==1));
}

//The fire is over before the host hears of it. He burns in it all the same
static void TestFireOfThePast(void)
{
	Scene P({200,0,0});
	P.PutBlast(0,10,7);
	P.Run(190);
	CHECK(!P.G.Blasts[0][0].InUse&&!P.IsDeadFor(P.G,1)&&!P.IsDeadFor(P.Seen(0),1));
	P.Run(60);
	CHECK(P.IsDeadFor(P.Seen(0),1)&&!P.IsDeadFor(P.G,1));
	P.Run(250);
	CHECK(P.IsDeadFor(P.G,1)&&(P.G.Bombers[0].Kills==1));

	//Who left the cell before he saw it stays alive, although he was there when it began
	Scene Q({200,0,0});
	Q.Keys[1].Right=true;
	Q.Run(100);
	Q.PutBlast(0,10,7);
	Q.Run(1000);
	CHECK(!Q.IsDeadFor(Q.G,1)&&(TileOf(Q.G.Bombers[1].X)>11));
}

static void TestRefusedBomb(void)
{
	Scene P;
	P.G.Bombers[1].BombsLeft=0; //Just now
	P.Press(1,&Actions::Bomb);
	CHECK(P.CountBombs(P.Seen(0),1)==1);
	P.Run(150);
	CHECK(P.CountBombs(P.Seen(0),1)==0); //The news is there
	P.Run(500);
	CHECK((P.CountBombs(P.Seen(0),1)==0)&&(P.CountBombs(P.G,1)==0));
}

//#69: the bomb of another computer must also go
static void TestDetonator(void)
{
	Scene P;
	P.G.Bombers[1].HasRemote=true;
	P.G.Bombers[1].MinesLeft=2;
	P.Run(300);
	P.Press(1,&Actions::Bomb);
	P.Keys[1].Right=true;
	P.Run(600);
	P.Keys[1]={};
	CHECK((P.CountBombs(P.G,1)==1)&&(P.CountBombs(P.Seen(1),1)==1));
	P.Press(1,&Actions::Detonator);
	P.Run(70);
	P.Press(1,&Actions::Detonator); //He can not see yet that it is gone
	CHECK(P.CountBombs(P.Seen(0),1)==1);
	CHECK(P.Hears(1,EventType::BombExploded)&&(P.CountBombs(P.Seen(1),1)==0)&&(P.Seen(1).NumBlasts[1]>0));
	P.Run(500);
	CHECK((P.CountBombs(P.Seen(0),1)==0)&&(P.CountBombs(P.G,1)==0)&&(P.G.Bombers[1].MinesLeft==2));
}

static void TestMine(void)
{
	Scene P;
	P.G.Bombers[2].MinesLeft=1;
	P.Run(300);
	P.Press(2,&Actions::Detonator);
	CHECK(P.CountBombs(P.Seen(1),2)==1);
	P.Keys[2].Right=true;
	P.Run(300);
	P.Keys[2]={};
	P.Keys[2].Up=true;
	P.Run(1000);
	P.Keys[2]={};
	P.Run(4000);
	CHECK((P.CountBombs(P.Seen(0),2)==1)&&(P.Seen(0).Bombs[2][0].Picture==PICTURE_MINE+1));
	P.Keys[2].Down=true;
	CHECK(P.Hears(0,EventType::BombExploded,2000)&&(P.CountBombs(P.Seen(0),2)==0));
	P.Run(500);
	CHECK(P.CountBombs(P.G,2)==0);
	CHECK(P.AreAllSame());
}

static void TestTeleport(void)
{
	Scene P;
	P.PutBonus(11,7,BONUS_TELEPORT);
	P.Keys[1].Right=true;
	CHECK(P.Hears(0,EventType::TeleportHeard)||P.Hears(1,EventType::TeleportHeard,10));
	P.Keys[1]={};
	P.Run(1000);
	CHECK((P.NumPutBack==0)&&P.AreAllSame());
	for(int p=0;p<3;p++)
	{
		for(int c=0;c<2;c++)
		{
			const Bomber& A=P.Seen(c).Bombers[p];
			const Bomber& B=P.G.Bombers[p];
			CHECK((fabsf(A.X-B.X)<1)&&(fabsf(A.Y-B.Y)<1));
		}
	}
}

//A walks, and nothing of his arrives for two seconds
static void TestDeadLine(void)
{
	Scene P;
	const auto AWalks=[&](const Game& Of,uint32_t Ms)
	{
		const float X=Of.Bombers[1].X;
		P.Run(Ms);
		return fabsf(Of.Bombers[1].X-X);
	};
	P.Keys[1].Left=true;
	P.Run(500);
	P.Net.LineOf(P.Clients[0]->pNet->Port()).IsCut=true;
	CHECK(AWalks(P.Seen(1),300)>32); //Some samples were on the way
	P.Run(150);
	CHECK(AWalks(P.Seen(1),100)==0);
	P.Keys[1]={};
	P.Keys[1].Right=true;
	CHECK((AWalks(P.Seen(0),300)>32)&&!P.Clients[0]->C->IsWaiting());
	P.Run(300);
	CHECK((AWalks(P.Seen(0),200)==0)&&P.Clients[0]->C->IsWaiting());
	P.Press(1,&Actions::Bomb); //Not now
	P.Run(600);
	P.Net.LineOf(P.Clients[0]->pNet->Port()).IsCut=false;
	P.Run(1500);
	CHECK(P.Clients[0]->C->IsPlaying()&&!P.Clients[0]->C->IsWaiting());
	CHECK((P.CountBombs(P.G,1)==0)&&!P.IsDeadFor(P.G,1));
	CHECK(fabsf(P.G.Bombers[1].X-P.Seen(0).Bombers[1].X)<1);
	P.Keys[1].Right=true;
	CHECK(AWalks(P.Seen(0),300)>32);
	P.Keys[1]={};
	CHECK(P.AreAllSame());

	//After one second the host lets him burn where it knows him
	P.Net.LineOf(P.Clients[0]->pNet->Port()).IsCut=true;
	P.Run(400);
	P.PutBlast(0,TileOf(P.G.Bombers[1].X),TileOf(P.G.Bombers[1].Y));
	P.Run(900);
	CHECK(!P.IsDeadFor(P.G,1));
	P.Run(300);
	CHECK(P.IsDeadFor(P.G,1));

	//He does not let the others walk on for long either
	Scene Q;
	Q.Keys[2].Left=true;
	Q.Run(500);
	Q.Net.LineOf(Q.Clients[0]->pNet->Port()).IsCut=true;
	const float& X=Q.Seen(0).Bombers[2].X;
	const float Before=X;
	Q.Run(300);
	CHECK(Before-X>32);
	Q.Run(150);
	const float Stopped=X;
	Q.Run(100);
	CHECK(X==Stopped);
}

//He sees the board and all scores at once, and plays in the next round
static void TestJoinDuringMatch(void)
{
	Party P({Human("host"),Bot("bot")},7);
	P.H->SetRules(ShortRounds(),"");
	P.Join({Human("a")},{100,20,5});
	P.Run(20000);
	while(P.NumRounds<2)
	{
		P.Run(1000);
	}
	P.Run(3000);
	const Client& C=*P.Join({Human("late")},{100,20,5}).C;
	P.Run(10);
	while(!C.IsPlaying())
	{
		P.Run(1);
	}
	const int Before=P.NumCompared;
	P.NumWrong=0;
	P.Run(3000);
	CHECK((P.NumCompared>Before)&&(P.NumWrong==0));
	CHECK((C.Match().NumPlayers==4)&&(C.Match().Bombers[3].Look==LOOK_DEAD)&&(C.Match().Bombers[0].Rounds==P.G.Bombers[0].Rounds));
	const int Rounds=P.NumRounds;
	while(P.NumRounds==Rounds)
	{
		P.Run(100);
	}
	P.Run(700);
	CHECK((C.Match().Round==P.G.Round)&&(C.Picture().Bombers[3].Look!=LOOK_DEAD)&&(C.Match().Bombers[3].Rounds==1));
	CHECK(P.AreAllSame());
}

//With 1 Mbit/s and 30 ms each way, he plays as before while 1.3 MB come
static void TestSkinOnSlowLine(void)
{
	const uint32_t SIZES[]={786486,300000,250000};
	uint32_t BehindMs[2];
	for(const bool HasSkin: {false,true})
	{
		Party P({Human("host")},5);
		HostSetup Setup={"","",ShortRounds(),{Human("host")}};
		for(const uint32_t Size: SIZES)
		{
			Setup.Skin.Files.push_back(std::string(Size,'x'));
			Setup.Skin.Offer.Files.push_back({std::to_string(Size)+".wav",Size});
		}
		Setup.Skin.Offer.Skin="skin";
		P.H=std::make_unique<Host>(*P.pHostNet,P.G,Setup);
		StartMatch(P.G);
		NewRound(P.G,P.H->Options());
		Line Slow={30,5,1};
		Slow.BytesPerMs=125;
		Client& C=*P.Join({Human("a")},Slow).C;
		P.Run(1000);
		if(HasSkin)
		{
			C.GetSkin();
		}
		uint32_t Ms=0;
		bool IsThere=false;
		for(;(Ms<20000)||(HasSkin&&!IsThere&&(Ms<60000));Ms+=10)
		{
			P.Run(10);
			const bool IsNew=C.TakeSkin().has_value();
			IsThere=IsThere||IsNew;
			if(IsNew)
			{
				printf("	the skin took %u ms\n",unsigned(Ms));
				break;
			}
		}
		BehindMs[HasSkin]=P.BehindMs/P.PlayedMs;
		printf("	picture %u ms behind, stood still %u ms, put back %d times, %d deaths, %d late, %d undone\n",unsigned(BehindMs[HasSkin]),unsigned(P.WaitedMs),P.NumPutBack,P.NumDeaths,P.NumLateDeaths,P.NumUndone);
		CHECK((IsThere==HasSkin)&&C.IsPlaying()&&(P.WaitedMs==0)&&(P.NumLateDeaths+P.NumUndone==0)&&(P.NumWrong==0));
		CHECK(P.AreAllSame());
	}
	CHECK(BehindMs[1]<=BehindMs[0]+80);
}

//The bomb key stays down all the time. Nobody has to stand still for it
static void TestHeldBombKey(void)
{
	const struct
	{
		int NumPlayers; //Of the client
		Line Each;
		bool IsWalking; //With many bombs. Else he stands on the first one
		bool HasFakes; //As many as he likes
	}
	ALL[]={
		{1,{100,20,5},false,false},
		{2,{100,20,5},false,false},
		{2,{100,20,5},true,false},
		{2,{100,20,5},true,true},
		{2,{250,50,10},false,false},
		{2,{250,50,10},true,false},
		{2,{250,50,10},true,true},
	};
	for(const auto& A: ALL)
	{
		for(uint32_t Seed=1;Seed<=5;Seed++)
		{
			Party P({Human("host")},Seed);
			GameOptions Options=UsualOptions();
			Options.BLOC_COND=0;
			Options.SDDEATH_TOUT=0;
			P.H->SetRules(Options,"");
			P.ArePlaying=false;
			P.ShortestStep=P.LongestStep=5; //As fast as the game
			P.Join(std::vector<NewPlayer>(A.NumPlayers,Human("a")),A.Each);
			P.Run(3000);
			NewRound(P.G,P.H->Options());
			for(int p=1;A.IsWalking&&(p<P.G.NumPlayers);p++)
			{
				P.G.Bombers[p].BombsLeft=P.G.Bombers[p].MaxBombs=10;
				P.G.Bombers[p].HasFakes=A.HasFakes;
			}
			P.Run(1500);
			const uint32_t Before=P.WaitedMs;
			for(int k=1;k<=A.NumPlayers;k++)
			{
				P.Keys[k].Bomb=!A.HasFakes;
				P.Keys[k].Fake=A.HasFakes;
				P.Run(5); //The next one does it in other steps
			}
			for(int s=0;s<5;s++)
			{
				P.Keys[1].Left=P.Keys[2].Left=A.IsWalking&&(s%2==0);
				P.Keys[1].Right=P.Keys[2].Right=A.IsWalking&&(s%2==1);
				P.Run(400);
			}
			const uint32_t WaitedMs=P.WaitedMs-Before;
			printf("%d players, %d ms, %s: stood still %u ms\n",A.NumPlayers,A.Each.DelayMs,A.HasFakes?"fake bombs":A.IsWalking?"walking":"standing",unsigned(WaitedMs));
			CHECK(WaitedMs==0);
			CHECK(Scene::CountBombs(P.G,1)>=(A.IsWalking?2:1));
		}
	}
}

//What he had just before is all there, and the last scores are the same
static void TestHostLeaves(void)
{
	enum class Moment {Death,NewRound,Any};
	for(const Line& Each: {Line{1,0,0},Line{100,20,5}})
	{
		for(const Moment When: {Moment::Death,Moment::NewRound,Moment::Any})
		{
			for(uint32_t Seed=1;Seed<=5;Seed++)
			{
				Party P({Human("host")},Seed);
				P.H->SetRules(ShortRounds(),"");
				P.Join({Human("a")},Each);
				P.Join({Human("b")},Each);
				P.Run(3000);
				const auto CountDead=[&](void)
				{
					return std::count_if(P.G.Bombers,P.G.Bombers+P.G.NumPlayers,[](const Bomber& B) {return B.Look==LOOK_DEAD;});
				};
				P.Run(When==Moment::Any?15000+Seed*777:0);
				const int NumRounds=P.NumRounds;
				auto NumDead=CountDead();
				for(bool IsNow=When==Moment::Any;!IsNow;)
				{
					P.Run(1);
					IsNow=When==Moment::Death?CountDead()>NumDead:P.NumRounds>NumRounds;
					NumDead=CountDead();
				}
				const std::string Last=TextOf(P.G);
				P.H->Close();
				while(!P.H->IsClosed())
				{
					P.Run(1);
				}
				CHECK(TextOf(P.G)==Last);
				for(const auto& p: P.Clients)
				{
					CHECK(p->C->End()==EndReason::HostLeft);
					CHECK(TextOf(p->C->Match())==Last);
					for(int b=0;b<P.G.NumPlayers;b++) //The program takes its last scores from the picture
					{
						const Bomber& Seen=p->C->Picture().Bombers[b];
						const Bomber& True=P.G.Bombers[b];
						CHECK((Seen.Kills==True.Kills)&&(Seen.Suicides==True.Suicides)&&(Seen.Rounds==True.Rounds));
					}
				}
			}
		}
	}
}

static void TestDelayOfEach(void)
{
	Scene P;
	P.Net.LineOf(P.Clients[1]->pNet->Port())={30,0,0};
	P.Run(10000);
	for(int c=0;c<2;c++)
	{
		const Client& C=*P.Clients[c]->C;
		CHECK((C.DelayOf(0)==0)&&(abs(C.DelayOf(1)-200)<40)&&(abs(C.DelayOf(2)-60)<40));
		CHECK((P.H->DelayOf(c+1)>0)&&(abs(P.H->DelayOf(c+1)-C.DelayOf(c+1))<10));
	}
}

static void Setup(void)
{
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestSameForAll);
	RUN(TestOwnPlayerAtOnce);
	RUN(TestBonusForTwo);
	RUN(TestBurnBeforeBomb);
	RUN(TestFireOfThePast);
	RUN(TestRefusedBomb);
	RUN(TestDetonator);
	RUN(TestMine);
	RUN(TestTeleport);
	RUN(TestDeadLine);
	RUN(TestJoinDuringMatch);
	RUN(TestSkinOnSlowLine);
	RUN(TestHeldBombKey);
	RUN(TestHostLeaves);
	RUN(TestDelayOfEach);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
