//A host and its clients, each with its own match, over a network in memory or over ENet
#include <chrono>
#include <functional>
#include <memory>
#include <thread>
#include "check.h"
#include "gametext.h"
#include "memorynetwork.h"
#include "net/client.h"
#include "net/enettransport.h"
#include "net/host.h"
#include "netmatchgame.h"
#include "smallestmessages.h"

static void Setup(void) {}

static const uint16_t HOST_PORT=31998;
static const int STEP_MS=10;

static NewPlayer Human(const std::string& Name,uint8_t Team=VOID_TEAM)
{
	return {Name,Team,false};
}

static NewPlayer Bot(const std::string& Name,uint8_t Team=VOID_TEAM)
{
	return {Name,Team,true};
}

struct OwnClient
{
	std::unique_ptr<Transport> pNet;
	std::unique_ptr<Client> C;
};

//A program that sends what it likes
struct RawPeer
{
	std::unique_ptr<Transport> pNet;
	int Other=-1; //Who connected last
	std::vector<Message> Got;
	bool IsGone=false;

	void Step(void)
	{
		for(const NetEvent& E: pNet->Receive(0))
		{
			Other=E.What==NetEvent::Kind::Connected?E.Peer:Other;
			IsGone=IsGone||(E.What==NetEvent::Kind::Gone);
			const auto M=ReadMessage(E.Data);
			if(M)
			{
				Got.push_back(*M);
			}
		}
	}

	void Send(const Message& M)
	{
		pNet->Send(Other,Channel::Match,WriteMessage(M));
	}

	template<class T> int Count(void) const
	{
		int Nb=0;
		for(const Message& M: Got)
		{
			Nb+=std::holds_alternative<T>(M);
		}
		return Nb;
	}

	template<class T> T Last(void) const
	{
		T Found={};
		for(const Message& M: Got)
		{
			const T* const p=std::get_if<T>(&M);
			Found=p!=nullptr?*p:Found;
		}
		return Found;
	}
};

//A host and all others
struct World
{
	MemoryNetwork Net;
	Game G={};
	std::unique_ptr<Transport> pHostNet;
	std::unique_ptr<Host> H;
	std::vector<std::unique_ptr<OwnClient>> Clients;
	std::vector<std::unique_ptr<RawPeer>> Raws;
	int NumRounds=0;

	explicit World(const std::vector<NewPlayer>& Own,uint32_t Seed=39): Net(Seed)
	{
		G.Now=70000; //Not the clock of the computer
		G.Dice.State=Seed;
		pHostNet=Net.Open(HOST_PORT);
		H=std::make_unique<Host>(*pHostNet,G,HostSetup{"Émile's game","circus",UsualOptions(),Own});
		StartMatch(G);
		NewRound(G,H->Options());
	}

	//Over a line of its own
	OwnClient& Join(const std::vector<NewPlayer>& Players,const Line& Like={})
	{
		auto p=std::make_unique<OwnClient>();
		p->pNet=Net.Open();
		Net.LineOf(p->pNet->Port())=Like;
		p->C=std::make_unique<Client>(*p->pNet,MemoryNetwork::At(HOST_PORT),Players,Net.Now);
		Clients.push_back(std::move(p));
		return *Clients.back();
	}

	RawPeer& Connect(void)
	{
		auto p=std::make_unique<RawPeer>();
		p->pNet=Net.Open();
		p->pNet->Connect(MemoryNetwork::At(HOST_PORT));
		Raws.push_back(std::move(p));
		return *Raws.back();
	}

	void StepNet(void)
	{
		Net.Now+=STEP_MS;
		H->Step(Net.Now);
		for(const auto& p: Clients)
		{
			p->C->Step(Net.Now);
		}
		for(const auto& p: Raws)
		{
			p->Step();
		}
	}

	void Step(int Ms=STEP_MS)
	{
		for(;Ms>0;Ms-=STEP_MS)
		{
			StepNet();
			if(Play(G,H->Options(),STEP_MS))
			{
				NumRounds++;
				NewRound(G,H->Options());
			}
		}
	}

	std::string Names(const Game& Of) const
	{
		std::string All;
		for(int p=0;p<Of.NumPlayers;p++)
		{
			All+=std::string(Of.Bombers[p].Name)+" ";
		}
		return All;
	}
};

static void TestJoin(void)
{
	World W({Human("Zoé")});
	const OwnClient& A=W.Join({Human("Ann"),Bot("Bob")});
	W.Step(100);
	CHECK(A.C->IsPlaying()&&(W.Names(A.C->Match())=="Zoé Ann Bob "));
	const OwnClient& B=W.Join({Human("Cid",BLUE_TEAM)});
	CHECK(!B.C->IsPlaying());
	W.StepNet();
	W.StepNet();
	W.StepNet();
	for(const OwnClient* p: {&A,&B})
	{
		const Client& C=*p->C;
		CHECK(C.IsPlaying()&&(C.End()==EndReason::None));
		CHECK((W.Names(C.Match())=="Zoé Ann Bob Cid ")&&(TextOf(C.Match())==TextOf(W.G)));
		CHECK((C.GameName()=="Émile's game")&&(C.Rules().Map=="circus"));
		CHECK((C.Rules().Options.BLOC_COND==50)&&(C.Rules().Options.TEAMPLAY==1)); //Since the last one came
		CHECK((C.Players().Ids[1]==A.C->Id())&&(C.Players().Ids[2]==A.C->Id())&&(C.Players().Ids[3]==B.C->Id()));
		CHECK((C.Match().Bombers[2].Keys>=FIRST_BOT_KEYS)&&(C.Match().Bombers[1].Keys<FIRST_BOT_KEYS));
		CHECK(C.Match().Bombers[1].Look==LOOK_DEAD); //He watches until the next round
	}
	CHECK((A.C->Id()!=B.C->Id())&&(W.G.NumPlayers==4)&&W.H->Options().TEAMPLAY);
}

//A host without players of its own, and 1, 2 and 1 in three programs. All come from one address, and
//two have the same name: they share one line of the last scores, as on one computer
static void TestSameAddressAndName(void)
{
	World W({});
	W.Step(1000);
	CHECK(W.NumRounds==0); //Nobody plays
	W.Join({Human("Same")});
	W.Join({Bot("Same"),Human("Other")});
	W.Join({Human("Last")});
	W.Step(5000);
	const std::string NAMES="Same Same Other Last ";
	for(const auto& p: W.Clients)
	{
		CHECK(p->C->IsPlaying()&&(W.Names(p->C->Match())==NAMES));
	}
	CHECK(W.NumRounds>0);
	W.G.Bombers[0].Kills=7;
	W.Clients[0]->C->Leave();
	W.StepNet();
	W.StepNet();
	CHECK((W.Names(W.Clients[1]->C->Match())=="Same Other Last ")&&(W.Names(W.Clients[2]->C->Match())=="Same Other Last "));
	CHECK((W.G.Scores.size()==1)&&(W.G.Scores[0].Kills==7)&&(W.G.Bombers[0].Keys>=FIRST_BOT_KEYS));
}

static void TestFull(void)
{
	World W({Human("a"),Human("b")});
	W.Join({Human("c")});
	W.Step(100);
	const std::string Before=TextOf(W.G);
	const OwnClient& TooMany=W.Join({Human("d"),Human("e")});
	W.StepNet();
	W.StepNet();
	W.StepNet();
	CHECK((TooMany.C->End()==EndReason::Full)&&!TooMany.C->IsPlaying()&&(TextOf(W.G)==Before));
	W.Join({Human("d")});
	W.Step(100);
	CHECK(W.Clients[2]->C->IsPlaying()&&(W.G.NumPlayers==4));
	W.Join({Human("e")});
	W.Step(100);
	CHECK(W.Clients[3]->C->End()==EndReason::Full);

	W.Clients[0]->C->Leave(); //Then there is room again
	W.Step(100);
	W.Join({Human("e")});
	W.Step(100);
	CHECK(W.Clients[4]->C->IsPlaying()&&(W.Names(W.G)=="a b d e "));
}

static void TestOtherVersion(void)
{
	World W({Human("a")});
	RawPeer& Newer=W.Connect();
	W.StepNet();
	CHECK(Newer.Other>0);
	Newer.Send(HelloMessage{PROTOCOL_VERSION+1});
	Newer.pNet->Send(Newer.Other,Channel::Match,"\3a JOIN that this version can not read");
	W.Step(100);
	CHECK((Newer.Got.size()==1)&&(Newer.Count<RefusedMessage>()==1)&&Newer.IsGone);
	const RefusedMessage M=Newer.Last<RefusedMessage>();
	CHECK((M.Reason==RefuseReason::OtherVersion)&&(M.Version==PROTOCOL_VERSION)&&(W.G.NumPlayers==1));

	//The other way round, and each other reason
	const struct {RefusedMessage Answer; EndReason Expected;} ANSWERS[]={
		{{RefuseReason::OtherVersion,7},EndReason::OtherVersion},
		{{RefuseReason::Full},EndReason::Full},
		{{RefuseReason::NoSpectators},EndReason::NoSpectators},
		{{RefuseReason::TooManySpectators},EndReason::TooManySpectators},
		{{RefuseReason::NotKnown},EndReason::NotKnown},
		{{RefuseReason(99),9},EndReason::Refused},
	};
	for(const auto& A: ANSWERS)
	{
		MemoryNetwork Net(1);
		RawPeer Other;
		Other.pNet=Net.Open(HOST_PORT);
		const auto pNet=Net.Open();
		Client C(*pNet,MemoryNetwork::At(HOST_PORT),{Human("a")},Net.Now);
		for(int s=0;s<4;s++)
		{
			Net.Now+=STEP_MS;
			if(s==2)
			{
				CHECK((Other.Got.size()==2)&&(Other.Last<HelloMessage>().Version==PROTOCOL_VERSION)&&(Other.Last<JoinMessage>().Players.size()==1));
				Other.Send(A.Answer);
			}
			Other.Step();
			C.Step(Net.Now);
		}
		CHECK((C.End()==A.Expected)&&(C.HostVersion()==A.Answer.Version));
	}
}

//Nobody there, or somebody who does not answer, or not to the end
static void TestNoAnswer(void)
{
	for(int NumAnswers=-1;NumAnswers<=2;NumAnswers++)
	{
		MemoryNetwork Net(1);
		RawPeer Other;
		if(NumAnswers>=0)
		{
			Other.pNet=Net.Open(HOST_PORT);
		}
		const auto pNet=Net.Open();
		const uint32_t Start=Net.Now;
		Client C(*pNet,MemoryNetwork::At(HOST_PORT),{Human("a")},Start);
		bool HasAnswered=false;
		while((C.End()==EndReason::None)&&(Net.Now-Start<20000))
		{
			Net.Now+=STEP_MS;
			C.Step(Net.Now);
			if(NumAnswers<0)
			{
				continue;
			}
			Other.Step();
			if(!HasAnswered&&(Other.Count<JoinMessage>()==1))
			{
				HasAnswered=true;
				if(NumAnswers>=1)
				{
					Other.Send(WelcomeMessage{2,1,false,""});
				}
				if(NumAnswers>=2)
				{
					Other.Send(RulesMessage{UsualOptions(),""});
				}
			}
		}
		CHECK((C.End()==EndReason::NoAnswer)&&(Net.Now-Start==ANSWER_MS));
	}
}

//Somebody goes while his bombs burn. The others play on, with the same match
static void CheckLeaver(bool IsCut)
{
	World W({Bot("host")});
	for(const char* szName: {"a","b","c"})
	{
		W.Join({Bot(szName)},{20,10,0});
	}
	W.Step(200);
	CHECK(W.G.NumPlayers==4);
	while(!W.G.Bombs[2][0].InUse)
	{
		W.Step();
	}
	const Bomb Left=W.G.Bombs[2][0];
	OwnClient& B=*W.Clients[1];
	if(IsCut)
	{
		W.Net.LineOf(B.pNet->Port()).IsCut=true;
		W.Step(LOST_MS-1000);
		CHECK((W.G.NumPlayers==4)&&B.C->IsPlaying());
		W.Step(1500);
		CHECK(B.C->End()==EndReason::LineLost);
	}
	else
	{
		B.C->Leave();
		W.Step(50);
		CHECK((B.C->End()==EndReason::None)&&!B.C->IsPlaying());
		CHECK((FindBomb(W.G,0,Left.X,Left.Y)>=0)||(FindBomb(W.G,1,Left.X,Left.Y)>=0)||(FindBomb(W.G,2,Left.X,Left.Y)>=0)||((W.G.Tiles[Left.X][Left.Y].Blocked&BLOCKED_BY_BOMB)==0));
	}
	for(const size_t c: {0,2})
	{
		const Client& C=*W.Clients[c]->C;
		CHECK(C.IsPlaying()&&(W.Names(C.Match())=="host a c "));
		CHECK((C.Match().Scores.size()==1)&&(strcmp(C.Match().Scores[0].Name,"b")==0));
		CHECK((C.Players().Ids[1]==W.Clients[0]->C->Id())&&(C.Players().Ids[2]==W.Clients[2]->C->Id()));
	}
	const int Before=W.NumRounds;
	W.Step(120000);
	CHECK((W.NumRounds>Before)&&W.Clients[0]->C->IsPlaying()&&W.Clients[2]->C->IsPlaying()&&(W.G.NumPlayers==3));
}

static void TestLeave(void)
{
	CheckLeaver(false);
	CheckLeaver(true);
}

//Both count for their team, and each has a line
static void TestTeamLeaves(void)
{
	World W({Human("host",RED_TEAM)});
	W.Join({Human("a",RED_TEAM),Human("b",RED_TEAM)});
	W.Step(100);
	for(int p=0;p<3;p++)
	{
		W.G.Bombers[p].Kills=p+1;
	}
	W.Clients[0]->C->Leave();
	W.Step(50);
	CHECK(W.G.Scores.size()==3);
	for(const SavedScore& S: W.G.Scores)
	{
		CHECK(S.Kills==(strcmp(S.Name,TEAM_MARKS[RED_TEAM])==0?6u:S.Name[0]=='a'?2u:3u));
	}
	CHECK(W.H->Options().TEAMPLAY&&(W.G.NumPlayers==1));
}

//The last team leaves: then it is no team match any more, and all know it
static void TestNoTeamLeft(void)
{
	World W({Human("host")});
	W.Join({Human("a",RED_TEAM)});
	W.Join({Human("b")});
	W.Step(100);
	CHECK(W.Clients[1]->C->Rules().Options.TEAMPLAY);
	W.Clients[0]->C->Leave();
	W.Step(100);
	CHECK(!W.H->Options().TEAMPLAY&&!W.Clients[1]->C->Rules().Options.TEAMPLAY);
}

//At each moment of joining. Nobody waits in vain, and nobody comes in any more
static void TestHostCloses(void)
{
	const int DELAY_MS=40;
	for(int At=0;At<=300;At+=STEP_MS)
	{
		World W({Human("host")});
		const OwnClient& Before=W.Join({Human("before")},{DELAY_MS,0,0});
		W.Step(1000);
		const OwnClient& Late=W.Join({Human("late")},{DELAY_MS,0,0});
		for(int Ms=0;Ms<At;Ms+=STEP_MS)
		{
			W.StepNet();
		}
		W.H->Close();
		CHECK(!W.H->IsClosed());
		const std::string Last=TextOf(W.G);
		const int NumPlayers=W.G.NumPlayers;
		int ClosedMs=0;
		for(;!W.H->IsClosed()&&(ClosedMs<5000);ClosedMs+=STEP_MS)
		{
			W.StepNet();
		}
		CHECK(ClosedMs<=3*DELAY_MS);
		W.H.reset(); //As the program does then
		W.pHostNet.reset();
		for(int Ms=0;Ms<ANSWER_MS;Ms+=STEP_MS)
		{
			W.Net.Now+=STEP_MS;
			Before.C->Step(W.Net.Now);
			Late.C->Step(W.Net.Now);
		}
		CHECK(Before.C->End()==EndReason::HostLeft);
		CHECK((Late.C->End()==EndReason::HostLeft)||(Late.C->End()==EndReason::NoAnswer));
		CHECK((TextOf(W.G)==Last)&&(NumPlayers<=3)); //The last scores have them all
	}
}

//One does not confirm that he knows it
static void TestHostClosesAnyway(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")});
	W.Step(100);
	W.Net.LineOf(A.pNet->Port()).IsCut=true;
	W.H->Close();
	W.Step(900);
	CHECK(!W.H->IsClosed());
	W.Step(200);
	CHECK(W.H->IsClosed());
}

//In each step around the end of a round: he plays in the next one, whichever that is
static void TestJoinAtRoundEnd(void)
{
	int NumWaiting=0,NumPlaying=0;
	for(int Shift=-20;Shift<=20;Shift++)
	{
		World W({Human("host")});
		const OwnClient& A=W.Join({Human("a")});
		while(W.NumRounds==0) //The first one was without him
		{
			W.Step();
		}
		W.G.Bombers[1].Look=LOOK_DEAD;
		W.Step(3000+Shift*STEP_MS);
		const OwnClient& B=W.Join({Human("b")});
		W.Step(50);
		const Bomber& P=W.G.Bombers[2];
		CHECK(A.C->IsPlaying()&&B.C->IsPlaying()&&(W.G.NumPlayers==3));
		if(P.Look==LOOK_DEAD)
		{
			NumWaiting++;
			CHECK(P.Rounds==0);
			W.G.Bombers[1].Look=LOOK_DEAD;
			W.Step(3100);
		}
		else
		{
			NumPlaying++;
			CHECK(W.NumRounds==2);
		}
		CHECK((P.Look!=LOOK_DEAD)&&(P.Rounds==1)&&(P.Kills==0)&&(P.Suicides==0)&&(CountSides(W.G,Among::Living)==3));
	}
	CHECK((NumWaiting>10)&&(NumPlaying>3));
}

static std::string Changed(std::string Data,size_t At,char New)
{
	Data[At]=New;
	return Data;
}

//What does not fit changes nothing, and nobody hears of it
static void TestWrongJoins(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")});
	W.Step(100);
	const std::string Before=TextOf(W.G);
	const JoinMessage Good={JoinKind::Play,{Human("x")}};
	JoinMessage Five=Good;
	Five.Players.resize(5,Human("x"));

	RawPeer& R=W.Connect();
	W.StepNet();
	R.Send(Good); //Before HELLO
	R.Send(HelloMessage{});
	R.Send(HelloMessage{}); //Twice
	R.Send(Five);
	R.Send(JoinMessage{JoinKind::Play,{}});
	R.Send(JoinMessage{JoinKind::Play,{Human("")}});
	R.Send(JoinMessage{JoinKind::Play,{Human("\1")}}); //It would be a team
	R.pNet->Send(R.Other,Channel::Match,Changed(WriteMessage(Good),1,3)); //An unknown kind
	R.pNet->Send(R.Other,Channel::Match,WriteMessage(Good)+"x");
	for(int s=0;s<5;s++)
	{
		W.StepNet();
	}
	CHECK(R.Got.empty()&&!R.IsGone&&(TextOf(W.G)==Before)&&(W.Names(A.C->Match())=="host a "));

	R.Send(Good);
	R.Send(Good);
	R.Send(HelloMessage{PROTOCOL_VERSION+1});
	for(int s=0;s<5;s++)
	{
		W.StepNet();
	}
	CHECK((R.Count<WelcomeMessage>()==1)&&(R.Count<RefusedMessage>()==0)&&(W.Names(W.G)=="host a x ")&&!R.IsGone);

	//Not in this version
	const struct {JoinKind Kind; RefuseReason Expected;} OTHERS[]={{JoinKind::Watch,RefuseReason::NoSpectators},{JoinKind::ComeBack,RefuseReason::NotKnown}};
	for(const auto& O: OTHERS)
	{
		RawPeer& P=W.Connect();
		W.StepNet();
		P.Send(HelloMessage{});
		P.Send(JoinMessage{O.Kind,{}});
		W.Step(50);
		CHECK((P.Last<RefusedMessage>().Reason==O.Expected)&&P.IsGone&&(W.G.NumPlayers==3));
	}
}

//Each client has what the host chose: rules, map, and the same board from the start of a round on
static void TestRulesMapAndRound(void)
{
	World W({Human("host")});
	for(const char* szName: {"a","b","c"})
	{
		W.Join({Human(szName)},{30,0,0});
	}
	const auto HaveAll=[&](const std::string& Map,int StartBombs)
	{
		for(int s=0;s<5;s++)
		{
			W.StepNet();
		}
		int Nb=0;
		for(const auto& p: W.Clients)
		{
			const Client& C=*p->C;
			Nb+=C.IsPlaying()&&(C.Rules().Map==Map)&&(C.Rules().Options.NBBOMB==StartBombs)&&(TextOf(C.Match())==TextOf(W.G));
		}
		return Nb==3;
	};
	for(int s=0;s<15;s++)
	{
		W.StepNet();
	}
	CHECK(HaveAll("circus",1));

	//Other rules, and nothing else
	GameOptions New=UsualOptions();
	New.NBBOMB=4;
	New.TEAMPLAY=true; //Nobody has a team
	W.H->SetRules(New,"circus");
	CHECK(HaveAll("circus",4)&&!W.Clients[0]->C->Rules().Options.TEAMPLAY);

	//Another map, which comes with the next round. Its starts are rules
	MapPlan Plan=DefaultMap();
	Plan.IsWall[5][5]=!Plan.IsWall[5][5];
	Plan.Starts[0]=10;
	New.StartPos[0]=10;
	W.H->SetRules(New,"oldmap");
	const uint8_t Jump=W.Clients[0]->C->Players().Jumps[1];
	NewRound(W.G,W.H->Options(),Plan);
	CHECK(HaveAll("oldmap",4));
	const Client& C=*W.Clients[2]->C;
	CHECK((C.Rules().Options.StartPos[0]==10)&&(C.Match().Bombers[0].X==10*32+16)&&(C.Match().Bombers[3].BombsLeft==4));
	CHECK((C.Match().Round==2)&&(CountSides(C.Match(),Among::Living)==4)&&(C.Players().Jumps[1]==uint8_t(Jump+1)));

	//The whole match again, with the same number of the round
	W.G.Now+=20;
	W.G.Bombers[1].Kills=5;
	StartMatch(W.G);
	StartRound(W.G,RulesOf(W.H->Options()));
	StartRound(W.G,RulesOf(W.H->Options()));
	CHECK((W.G.Round==2)&&HaveAll("oldmap",4));

	//A new round by itself, after the end of this one
	const int Before=W.NumRounds;
	for(int p=1;p<4;p++)
	{
		W.G.Bombers[p].Look=LOOK_DEAD;
	}
	while(W.NumRounds==Before)
	{
		W.Step();
	}
	CHECK(HaveAll("oldmap",4)&&(CountSides(W.G,Among::Living)==4));

	W.H->SetRules(New,"../up"); //No other computer may take this name
	CHECK(HaveAll("",4));
	W.H->SetRules(New,std::string(200,'x'));
	CHECK(HaveAll("",4));
	New.SIMULBOMB=255;
	New.NBBOMB=60;
	W.H->SetRules(New,"c");
	CHECK(HaveAll("c",50));
}

//A client that plays or not yet, and sends all that only the host may send. It claims to be others too
static void TestOnlyHost(void)
{
	for(const bool IsIn: {false,true})
	{
		World W({Human("host")});
		const OwnClient& A=W.Join({Human("a",RED_TEAM)});
		RawPeer& Other=W.Connect();
		RawPeer& R=W.Connect();
		W.StepNet();
		for(RawPeer* const p: {&Other,&R})
		{
			p->Send(HelloMessage{});
			if(IsIn||(p==&Other))
			{
				p->Send(JoinMessage{JoinKind::Play,{Human("x")}});
			}
		}
		for(int s=0;s<5;s++)
		{
			W.StepNet();
		}
		const std::string Before=TextOf(W.G);
		const size_t NumOther=Other.Got.size();
		const size_t NumOwn=R.Got.size();
		CHECK((W.G.NumPlayers==(IsIn?4:3))&&(NumOther>=3));

		const auto SendAll=[&](const Message& M)
		{
			for(const Channel C: {Channel::Match,Channel::Places,Channel::Skins})
			{
				R.pNet->Send(R.Other,C,WriteMessage(M));
			}
		};
		for(const Message& M: SmallestMessages())
		{
			if(!std::holds_alternative<JoinMessage>(M))
			{
				SendAll(M);
			}
		}
		GameOptions Easy=UsualOptions();
		Easy.NBBOMB=Easy.SIMULBOMB=50;
		SendAll(RulesMessage{Easy,"circus"});
		PlayerRecord Dead={};
		Dead.Id=1;
		Dead.IsDead=true;
		Dead.Name="dead";
		Dead.At={16,16};
		Dead.FuseType=BOMB_NORMAL;
		SendAll(ChangesMessage{2,W.G.Now,true,{},{Dead}});
		SendAll(ChangesMessage{2,W.G.Now,false,{},{PlayerLeftRecord{0}}});
		SendAll(SaidMessage{0,ChatTo::All,"I am the host"});
		SendAll(ChatMessage{1,ChatTo::All,NOBODY_THERE,0,"I am another one"}); //He has one player only
		SendAll(MovesMessage{1,2,{{W.G.Now,{{{48,48},0,{LOOK_LEFT,0,0},Deed::Bomb},{{48,48},0,{LOOK_LEFT,0,0},Deed::Bomb}}}}});
		for(int s=0;s<10;s++)
		{
			W.StepNet();
		}
		CHECK((TextOf(W.G)==Before)&&(W.H->Options().NBBOMB==1)&&(W.H->Options().TEAMPLAY==1));
		CHECK((Other.Got.size()==NumOther)&&(R.Got.size()==NumOwn)&&!R.IsGone);
		CHECK(A.C->IsPlaying()&&(TextOf(A.C->Match())==Before)&&(A.C->Rules().Options.NBBOMB==1));
	}
}

//They hold the places of others, but not for long
static void TestStrangers(void)
{
	World W({Human("host")});
	for(int s=0;s<MAX_PEERS;s++)
	{
		W.Connect();
	}
	W.Step(20);
	W.Raws[0]->Send(HelloMessage{}); //That alone is not enough
	W.Step(JOIN_MS-100);
	CHECK(!W.Raws[0]->IsGone&&!W.Raws[MAX_PEERS-1]->IsGone);
	W.Step(200);
	for(const auto& p: W.Raws)
	{
		CHECK(p->IsGone);
	}
	W.Join({Human("a")});
	W.Step(100);
	CHECK(W.Clients[0]->C->IsPlaying());
}

static void TestFloods(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")});
	W.Step(1100);

	//More than the host handles in one second: a good message after them does nothing, a later one does
	RawPeer& R=W.Connect();
	W.StepNet();
	for(int m=0;m<HANDLED_MESSAGES;m++)
	{
		R.Send(LeavingMessage{LeaveReason::HostLeaves});
	}
	R.Send(HelloMessage{});
	R.Send(JoinMessage{JoinKind::Play,{Human("flood")}});
	W.Step(500);
	CHECK(R.Got.empty()&&!R.IsGone);
	W.Step(600);
	R.Send(HelloMessage{});
	R.Send(JoinMessage{JoinKind::Play,{Human("flood")}});
	W.Step(50);
	CHECK((R.Count<WelcomeMessage>()==1)&&(W.Names(A.C->Match())=="host a flood "));

	//One less than the limit in each second, for long: he stays
	for(int s=0;s<3;s++)
	{
		W.Step(1000);
		for(int m=0;m<MAX_MESSAGE_RATE-1;m++)
		{
			R.pNet->Send(R.Other,Channel::Match,"x");
		}
	}
	W.Step(1100);
	CHECK(!R.IsGone&&(W.G.NumPlayers==3));
	for(int m=0;m<MAX_MESSAGE_RATE;m++)
	{
		R.pNet->Send(R.Other,Channel::Match,"x");
	}
	W.Step(50);
	CHECK(R.IsGone&&(R.Count<LeavingMessage>()==1)&&(R.Last<LeavingMessage>().Reason==LeaveReason::TooManyMessages));
	CHECK(A.C->IsPlaying()&&(W.Names(A.C->Match())=="host a "));

	//The same before he is in
	RawPeer& S=W.Connect();
	W.StepNet();
	for(int m=0;m<MAX_MESSAGE_RATE;m++)
	{
		S.pNet->Send(S.Other,Channel::Places,"x");
	}
	W.Step(50);
	CHECK(S.IsGone&&S.Got.empty());
}

//Each one comes and goes 300 times: 255 numbers are enough, and none is in use twice
static void TestManyVisitors(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")});
	W.Step(100);
	for(int v=0;v<300;v++)
	{
		const OwnClient& B=W.Join({Human("b")});
		for(int s=0;s<3;s++)
		{
			W.StepNet();
		}
		CHECK(B.C->IsPlaying()&&(B.C->Id()!=A.C->Id())&&(B.C->Id()>1));
		W.Clients.back()->C->Leave();
		W.StepNet();
		W.Clients.pop_back();
	}
	W.StepNet();
	CHECK(A.C->IsPlaying()&&(W.Names(A.C->Match())=="host a ")&&(W.G.Scores.size()==1)&&(A.C->Match().Scores.size()==1));
}

//A host that sends what it should not. Before: what it sent in the right way
static void CheckHostileHost(const std::vector<Message>& Before,const std::string& Wrong,bool IsRight=false)
{
	MemoryNetwork Net(1);
	RawPeer Other;
	Other.pNet=Net.Open(HOST_PORT);
	const auto pNet=Net.Open();
	Client C(*pNet,MemoryNetwork::At(HOST_PORT),{Human("a")},Net.Now);
	const auto Step=[&](void)
	{
		Net.Now+=STEP_MS;
		Other.Step();
		C.Step(Net.Now);
	};
	Step();
	Step();
	for(const Message& M: Before)
	{
		Other.Send(M);
	}
	Step();
	CHECK(C.End()==EndReason::None);
	const std::string Match=TextOf(C.Match());
	Other.pNet->Send(Other.Other,Channel::Match,Wrong);
	Step();
	Step();
	CHECK(C.End()==(IsRight?EndReason::None:EndReason::WrongMessage));
	CHECK(IsRight||((TextOf(C.Match())==Match)&&Other.IsGone&&!C.IsPlaying()));
}

static void TestHostileHost(void)
{
	const Message Welcome=WelcomeMessage{2,1,false,""};
	const Message Rules=RulesMessage{UsualOptions(),""};
	const auto Changes=[](uint32_t Number,bool IsWhole,const std::vector<Record>& Records={}) -> Message {return ChangesMessage{Number,1,IsWhole,{},Records};};
	const auto Check=[](const std::vector<Message>& Before,const Message& Wrong,bool IsRight=false) {CheckHostileHost(Before,WriteMessage(Wrong),IsRight);};
	const Record Tile=TileRecord{{1,1},{TILE_WALL,0,0,0}};

	CheckHostileHost({},"x");
	CheckHostileHost({Welcome,Rules,Changes(1,true)},"no message");
	Check({},Rules);
	Check({},Changes(1,true));
	Check({},LeavingMessage{LeaveReason::HostLeaves});
	Check({Welcome},Welcome);
	Check({Welcome},RefusedMessage{RefuseReason::Full});
	Check({Welcome},Changes(1,true));
	Check({Welcome,Rules},Changes(1,false,{Tile})); //The first one is whole
	const std::vector<Message> ALL={Welcome,Rules,Changes(1,true,{Tile})};
	Check(ALL,Changes(2,false,{Tile}),true);
	Check(ALL,Changes(9,true,{Tile}),true);
	Check(ALL,Rules,true);
	Check(ALL,Changes(1,false));
	for(const Message& M: SmallestMessages())
	{
		if(MayCome(M,Side::Client,Stage::Connected)||MayCome(M,Side::Client,Stage::Greeted)||MayCome(M,Side::Client,Stage::Playing))
		{
			Check(ALL,M); //Only a client sends this
		}
	}
	//A PLACES can overtake the others
	const Message Places=PlacesMessage{1,1,0,0,{}};
	Check({},Places,true);
	Check({Welcome},Places,true);
	Check(ALL,Places,true);

	//Numbers out of their ranges: it keeps the rules that it has
	std::string Wild=WriteMessage(Rules);
	const int FIRST_START=1+NUM_BONUS+1,START_BOMBS=FIRST_START+2*MAX_PLAYERS;
	CheckHostileHost(ALL,Changed(Wild,FIRST_START,char(BOARD_WIDTH)));
	CheckHostileHost(ALL,Changed(Wild,FIRST_START+1,char(BOARD_HEIGHT)));
	CheckHostileHost(ALL,Changed(Wild,START_BOMBS,char(51)));
	CheckHostileHost(ALL,Wild.substr(0,Wild.size()-1));
	const std::string OneTile=WriteMessage(Changes(2,false,{Tile}));
	const size_t BONUS=OneTile.size()-3;
	CheckHostileHost(ALL,Changed(OneTile,BONUS,NUM_BONUS),true);
	CheckHostileHost(ALL,Changed(OneTile,BONUS,NUM_BONUS+1));
	Check(ALL,Changes(3,false));
	Check(ALL,Changes(2,false,{Tile,PlayerLeftRecord{0}})); //Nobody plays
}

//One that connects to a client finds no host
static void TestClientIsNoHost(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")});
	RawPeer R;
	R.pNet=W.Net.Open();
	R.pNet->Connect(MemoryNetwork::At(A.pNet->Port()));
	for(int s=0;s<10;s++)
	{
		W.StepNet();
		R.Step();
		R.Send(HelloMessage{});
	}
	CHECK(R.IsGone&&R.Got.empty()&&A.C->IsPlaying());
}

static void TestBadLine(void)
{
	for(uint32_t Seed=1;Seed<=20;Seed++)
	{
		World W({Bot("host")},Seed);
		for(const char* szName: {"a","b","c"})
		{
			W.Join({Bot(szName)},{100,30,5});
			W.Step(Seed*50);
		}
		W.Step(3000);
		W.Clients[0]->C->Leave();
		W.Step(3000);
		for(const size_t c: {1,2})
		{
			const std::string Names=W.Names(W.Clients[c]->C->Match());
			CHECK(W.Clients[c]->C->IsPlaying()&&((Names=="host b c ")||(Names=="host c b "))); //One can overtake the other
		}
	}
}

//A settings file could hold anything
static void TestCleanNames(void)
{
	CHECK(CleanText("a\tb\x7f\xc2\x80 é")=="ab é");
	CHECK(CleanText(std::string(30,'x')+"é")==std::string(30,'x'));
	World W({Human(""),Human("\1")});
	const OwnClient& A=W.Join({Human("\n"),{"long "+std::string(40,'y'),9,false}});
	W.Step(100);
	CHECK(A.C->IsPlaying()&&(W.Names(A.C->Match())=="? ? ? long "+std::string(26,'y')+" ")&&(W.G.Bombers[3].Team==VOID_TEAM));

	Game G={};
	const auto pNet=W.Net.Open(1);
	GameOptions Wild=UsualOptions();
	Wild.NBBLAST=200;
	const Host H(*pNet,G,HostSetup{"","../up",Wild,{}});
	CHECK(H.Options().NBBLAST==MAX_REACH);
}

static void TestOverEnet(void)
{
	OpenError Error;
	const auto pHostNet=OpenEnet({0x7f000001,0},Error);
	Game G={};
	Host H(*pHostNet,G,HostSetup{"game","",UsualOptions(),{Human("host")}});
	StartMatch(G);
	NewRound(G,H.Options());
	const auto pNetA=OpenEnet({0x7f000001,0},Error),pNetB=OpenEnet({0x7f000001,0},Error);
	const Address AT={0x7f000001,pHostNet->Port()};
	uint32_t Now=1000;
	Client A(*pNetA,AT,{Human("a")},Now),B(*pNetB,AT,{Human("b")},Now);
	const auto Wait=[&](const std::function<bool(void)>& IsDone)
	{
		for(int s=0;(s<3000)&&!IsDone();s++)
		{
			Now++; //Slower than the real one: the limits are tested above
			H.Step(Now);
			A.Step(Now);
			B.Step(Now);
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return IsDone();
	};
	CHECK(Wait([&](void) {return A.IsPlaying()&&B.IsPlaying()&&(A.Match().NumPlayers==3)&&(B.Match().NumPlayers==3);}));
	CHECK((TextOf(A.Match())==TextOf(G))&&(TextOf(B.Match())==TextOf(G)));
	A.Leave();
	CHECK(Wait([&](void) {return B.Match().NumPlayers==2;}));
	H.Close();
	CHECK(Wait([&](void) {return B.End()==EndReason::HostLeft;})&&Wait([&](void) {return H.IsClosed();}));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestJoin);
	RUN(TestSameAddressAndName);
	RUN(TestFull);
	RUN(TestOtherVersion);
	RUN(TestNoAnswer);
	RUN(TestLeave);
	RUN(TestTeamLeaves);
	RUN(TestNoTeamLeft);
	RUN(TestHostCloses);
	RUN(TestHostClosesAnyway);
	RUN(TestJoinAtRoundEnd);
	RUN(TestWrongJoins);
	RUN(TestRulesMapAndRound);
	RUN(TestOnlyHost);
	RUN(TestStrangers);
	RUN(TestFloods);
	RUN(TestManyVisitors);
	RUN(TestHostileHost);
	RUN(TestClientIsNoHost);
	RUN(TestBadLine);
	RUN(TestCleanNames);
	RUN(TestOverEnet);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
