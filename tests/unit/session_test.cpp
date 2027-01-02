//A host and its clients, each with its own match, over a network in memory or over ENet
#include <chrono>
#include <functional>
#include <thread>
#include "core/bomb.h"
#include "net/enettransport.h"
#include "smallestmessages.h"
#include "world.h"

static void Setup(void) {}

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
	W.Step(100);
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
		W.Step(150);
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
		for(int s=0;s<12;s++)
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
		const auto CountGot=[](const RawPeer& P) {return P.Got.size()-P.Count<PlacesMessage>();}; //Those come all the time
		const size_t NumOther=CountGot(Other);
		const size_t NumOwn=CountGot(R);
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
			//A client may send these two
			if(!std::holds_alternative<JoinMessage>(M)&&!std::holds_alternative<ChatMessage>(M))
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
		CHECK((CountGot(Other)==NumOther)&&(CountGot(R)==NumOwn)&&!R.IsGone);
		CHECK(A.C->IsPlaying()&&(TextOf(A.C->Match())==Before)&&(A.C->Rules().Options.NBBOMB==1));
	}
}

//They hold the places of others, but not for long
//A program that sends the places and deeds of its player as it likes, on a board without crates
struct Cheater
{
	World W{{Human("host"),Human("other")}};
	RawPeer& R=W.Connect();
	Bomber& P=W.G.Bombers[2];
	uint32_t Number=1;

	Cheater(void)
	{
		GameOptions Options=UsualOptions();
		Options.BLOC_COND=0;
		Options.SDDEATH_TOUT=0;
		W.H->SetRules(Options,"");
		W.StepNet();
		R.Send(HelloMessage{});
		R.Send(JoinMessage{JoinKind::Play,{Human("cheater")}});
		W.Step(50);
		NewRound(W.G,Options);
		W.Step(50);
	}

	uint8_t Jump(void) const //The last one that he was told
	{
		uint8_t Last=0;
		for(const Message& M: R.Got)
		{
			const auto* const pChanges=std::get_if<ChangesMessage>(&M);
			for(size_t r=0;(pChanges!=nullptr)&&(r<pChanges->Records.size());r++)
			{
				const auto* const pPlayer=std::get_if<PlayerRecord>(&pChanges->Records[r]);
				Last=(pPlayer!=nullptr)&&(pPlayer->Number==2)?pPlayer->Jump:Last;
			}
		}
		return Last;
	}

	void Sends(float X,float Y,uint8_t Jump,Deed Does=Deed::None,uint32_t Ago=10)
	{
		R.Send(MovesMessage{Number++,1,{{W.G.Now-Ago,{{{uint16_t(X),uint16_t(Y)},Jump,{LOOK_RIGHT,0,0},Does}}}}});
		W.Step(20);
	}
};

//"a>to text" of each text since the last call. Everybody has to take them, or they wait
static std::string Heard(std::vector<HeardText> All)
{
	std::string Text;
	for(const HeardText& T: All)
	{
		Text+=T.From+">"+std::to_string(int(T.To))+" "+T.Text+"\n";
	}
	return Text;
}

static void TestChat(void)
{
	const int ALL=NOBODY_THERE;
	World W({Human("host",RED_TEAM)});
	Client& A=*W.Join({Human("ann",RED_TEAM),Human("bob")}).C;
	W.Step(50);
	Client& B=*W.Join({Human("cid",BLUE_TEAM)}).C;
	W.Step(50);
	const auto Hear=[&](void)
	{
		W.Step(300);
		return std::vector<std::string>{Heard(W.H->TakeHeard()),Heard(A.TakeHeard()),Heard(B.TakeHeard())};
	};
	using Texts=std::vector<std::string>;
	const Texts NOTHING(3);
	const uint8_t Roster=W.H->AllSeats().Roster;
	CHECK(W.G.NumPlayers==4);

	A.Say({1,ChatTo::All,ALL,Roster,"Été 日"});
	CHECK(Hear()==Texts({"bob>0 Été 日\n","","bob>0 Été 日\n"}));
	W.H->Say({0,ChatTo::All,ALL,Roster,"hi"});
	CHECK(Hear()==Texts({"","host>0 hi\n","host>0 hi\n"}));
	A.Say({0,ChatTo::Team,ALL,Roster,"red"});
	CHECK(Hear()==Texts({"ann>1 red\n","",""}));
	W.H->Say({0,ChatTo::Team,ALL,Roster,"red"});
	CHECK(Hear()==Texts({"","host>1 red\n",""}));
	A.Say({1,ChatTo::Team,ALL,Roster,"he has no team"});
	B.Say({0,ChatTo::Team,ALL,Roster,"nobody else is blue"});
	CHECK(Hear()==NOTHING);
	B.Say({0,ChatTo::Player,0,Roster,"a"});
	B.Say({0,ChatTo::Player,2,Roster,"b"});
	CHECK(Hear()==Texts({"cid>2 a\n","cid>2 b\n",""}));
	A.Say({1,ChatTo::Player,3,Roster,"c"});
	CHECK(Hear()==Texts({"","","bob>2 c\n"}));
	B.Say({0,ChatTo::Player,0,uint8_t(Roster-1),"old number"});
	W.H->Say({0,ChatTo::Player,3,uint8_t(Roster-1),"old number"});
	W.H->Say({1,ChatTo::All,ALL,Roster,"not his own player"});
	CHECK(Hear()==NOTHING);

	A.Leave();
	W.Step(50);
	B.Say({0,ChatTo::Player,3,W.H->AllSeats().Roster,"no such player"});
	CHECK((Hear()==NOTHING)&&B.IsPlaying()&&(W.G.NumPlayers==2));
}

//What the picture shows is older than what arrives, and the numbers of the players change in between
static void TestChatAfterLeaver(void)
{
	World W({Human("host")});
	OwnClient& A=W.Join({Human("ann")});
	W.Step(50);
	OwnClient& B=W.Join({Human("bob")},{200,100,0});
	W.Step(2000);
	OwnClient& C=W.Join({Human("cid")});
	W.Step(1000);
	W.H->Say({0,ChatTo::All,NOBODY_THERE,0,"1"});
	C.C->Say({0,ChatTo::All,NOBODY_THERE,0,"2"});
	W.Step(STEP_MS);
	A.C->Leave();
	W.Step(STEP_MS);
	C.C->Say({0,ChatTo::All,NOBODY_THERE,0,"3"});
	W.Step(1000);
	CHECK(B.C->IsPlaying()&&(Heard(B.C->TakeHeard())=="host>0 1\ncid>0 2\ncid>0 3\n"));

	//He writes in the step in which he comes
	RawPeer& R=W.Connect();
	W.StepNet();
	R.Send(HelloMessage{});
	R.Send(JoinMessage{JoinKind::Play,{Human("dan")}});
	R.Send(ChatMessage{0,ChatTo::All,NOBODY_THERE,0,"4"});
	W.Step(1000);
	CHECK(C.C->IsPlaying()&&(Heard(C.C->TakeHeard())=="host>0 1\ndan>0 4\n"));
	CHECK(B.C->IsPlaying()&&(Heard(B.C->TakeHeard())=="dan>0 4\n"));
}

//A program with one player speaks and walks for two, for none, or for one who is not his own
static void TestForAnother(void)
{
	Cheater C;
	C.R.Got.clear();
	const auto Ack=[&](void) {C.W.Step(50);return C.R.Last<PlacesMessage>().Ack;};
	const OwnPlace Here={{uint16_t(C.P.X),uint16_t(C.P.Y)},C.Jump(),{LOOK_RIGHT,0,0},Deed::Bomb};
	const auto Moves=[&](uint8_t Count) {return MovesMessage{1,Count,{{C.W.G.Now-10,std::vector<OwnPlace>(Count,Here)}}};};
	C.R.Send(Moves(0));
	C.R.Send(Moves(2));
	C.R.Send(Moves(3));
	CHECK((Ack()==0)&&(FindBomb(C.W.G,2,C.P.X,C.P.Y)<0));
	for(const uint8_t From: {1,2,3})
	{
		C.R.Send(ChatMessage{From,ChatTo::All,NOBODY_THERE,C.W.H->AllSeats().Roster,"I am another one"});
	}
	C.W.Step(50);
	CHECK(C.W.H->TakeHeard().empty());

	C.R.Send(Moves(1));
	C.R.Send(ChatMessage{0,ChatTo::All,NOBODY_THERE,0,"It is me"});
	CHECK((Ack()==1)&&(Heard(C.W.H->TakeHeard())=="cheater>0 It is me\n")&&!C.R.IsGone);
}

static void TestTooMuchChat(void)
{
	World W({Human("host")});
	Client& A=*W.Join({Human("ann")}).C;
	W.Step(50);
	RawPeer& R=W.Connect();
	W.StepNet();
	R.Send(HelloMessage{});
	R.Send(JoinMessage{JoinKind::Play,{Human("bob")}});
	W.Step(20000); //Silence saves up nothing
	const ChatMessage Good={0,ChatTo::All,NOBODY_THERE,0,std::string(127,'x')};
	for(const std::string& Bad: {std::string(128,'x'),std::string(),std::string("a\nb"),std::string("\xff"),std::string("\xc2\x9b")})
	{
		R.Send(ChatMessage{0,ChatTo::All,NOBODY_THERE,0,Bad});
	}
	W.Step(50);
	CHECK(W.H->TakeHeard().empty()&&A.TakeHeard().empty());
	for(int m=0;m<100;m++)
	{
		R.Send(Good);
	}
	W.Step(50);
	CHECK((W.H->TakeHeard().size()==HOST_CHAT_BURST)&&(A.TakeHeard().size()==HOST_CHAT_BURST)&&!R.IsGone);
	int NumHeard=0;
	for(int s=0;s<10;s++)
	{
		R.Send(Good);
		R.Send(Good);
		W.Step(1000);
		NumHeard+=A.TakeHeard().size();
	}
	CHECK((NumHeard>=9)&&(NumHeard<=10));
}

static void TestWrongPlaces(void)
{
	Cheater C;
	const float X=C.P.X,Y=C.P.Y;
	const uint8_t First=C.Jump();
	C.Sends(X,Y+10,First);
	CHECK((C.P.Y==Y+10)&&(C.Jump()==First));
	C.W.Step(1200);

	//Over a wall at once, with a place behind it that is free
	C.Sends(X-64,Y+10,First);
	CHECK((C.P.X==X)&&(C.P.Y==Y+10)&&(C.Jump()==uint8_t(First+1)));
	C.Sends(X,Y+12,First); //He should know better
	CHECK(C.P.Y==Y+10);
	C.Sends(X,Y+12,First+1);
	CHECK((C.P.Y==Y+12)&&(C.Jump()==uint8_t(First+1)));

	//Into a wall, a crate
	C.W.G.Tiles[TileOf(X)][TileOf(Y)+1].Type=TILE_CRATE;
	C.Sends(X,Y+22,First+1);
	CHECK((C.P.Y==Y+12)&&(C.Jump()==uint8_t(First+2)));
	C.W.G.Tiles[TileOf(X)][TileOf(Y)+1].Type=TILE_FLOOR;

	//Small steps, but too many: 450 pixels saved at most, and 20 ms for each
	int Pixels=0;
	C.W.Step(3000);
	float At=C.P.Y;
	for(int s=0;(s<100)&&(C.Jump()==uint8_t(First+2));s++)
	{
		At+=s%2==0?30:-30;
		C.Sends(X,At,First+2);
		Pixels+=30;
	}
	CHECK((C.Jump()==uint8_t(First+3))&&(Pixels>300)&&(Pixels<800));

	//A legal speed for long
	C.W.Step(2000);
	const uint8_t Last=C.Jump();
	At=C.P.Y;
	for(int s=0;s<300;s++)
	{
		At+=s%20<10?5:-5;
		C.Sends(X,At,Last);
	}
	CHECK(C.Jump()==Last);
}

static void TestWrongSamples(void)
{
	Cheater C;
	const float X=C.P.X,Y=C.P.Y;
	const uint8_t Jump=C.Jump();
	C.Sends(X,Y,Jump);
	C.W.G.Bombers[2].MinesLeft=0;
	const auto IsIgnored=[&](const MovesMessage& M)
	{
		const std::string Before=TextOf(C.W.G);
		const float Was=C.P.Y;
		C.R.Send(M);
		C.W.StepNet();
		C.W.StepNet();
		return (TextOf(C.W.G)==Before)&&(C.P.Y==Was)&&!C.R.IsGone;
	};
	const auto One=[&](uint32_t SeenAt,Deed Does) {return Sample{SeenAt,{{{uint16_t(X),uint16_t(Y+5)},Jump,{LOOK_UP,0,0},Does}}};};
	const uint32_t Now=C.W.G.Now;
	CHECK(IsIgnored({C.Number+1,1,{One(Now,Deed::Bomb)}})); //One is missing
	CHECK(IsIgnored({C.Number,1,{One(Now+1000,Deed::Bomb)}})); //Of the future
	CHECK(IsIgnored({C.Number,1,{One(Now-500,Deed::Bomb)}})); //Before the last one
	CHECK(IsIgnored({C.Number,1,{One(Now,Deed::Bomb),One(Now-5,Deed::None)}})); //Nothing of it is used
	CHECK(IsIgnored({C.Number,0,{{Now,{}}}})); //Without the player
	CHECK(IsIgnored({1,1,{One(Now-10,Deed::Bomb)}})); //The first one again
	CHECK(IsIgnored({0xffffffff,1,{One(Now,Deed::Bomb)}}));
	C.Sends(X,Y,Jump,Deed::Mine); //He has none
	C.Sends(X,Y,Jump,Deed::FakeBomb);
	CHECK(C.W.G.NumBombs[2]==0);
	C.Sends(X,Y,Jump,Deed::Bomb);
	CHECK(C.W.G.NumBombs[2]==1);
}

//The last news of the host arrive before its farewell. What the others do after it does not count
static void TestLastNews(void)
{
	World W({Human("host")});
	const OwnClient& A=W.Join({Human("a")},{20,0,0});
	W.Step(1000);
	NewRound(W.G,W.H->Options());
	W.G.Bombers[1].Kills=7; //The program did this after the last step
	W.H->Close();
	const std::string Last=TextOf(W.G);
	W.Step(200);
	CHECK((A.C->End()==EndReason::HostLeft)&&(TextOf(A.C->Match())==Last));
	CHECK((TextOf(W.G)==Last)&&(A.C->Match().Bombers[1].Kills==7));

	Cheater C;
	const float Y=C.P.Y;
	C.W.H->Close();
	C.Sends(C.P.X,Y+10,C.Jump(),Deed::Bomb);
	CHECK((C.R.Count<LeavingMessage>()==1)&&(C.P.Y==Y)&&(C.W.G.NumBombs[2]==0));
}

//A changed program never says that it burns, or looks at an old time for ever. He burns all the same
static void TestFireForCheaters(void)
{
	const auto Burn=[](Cheater& C)
	{
		C.W.G.Blasts[0][0]={uint8_t(TileOf(C.P.X)),uint8_t(TileOf(C.P.Y)),0,true,C.W.G.Now,BLAST_PICTURE_MS,TILE_FLOOR};
		CountBlasts(C.W.G);
	};
	Cheater Silent;
	Burn(Silent);
	Silent.W.Step(900);
	CHECK(Silent.P.Look!=LOOK_DEAD);
	Silent.W.Step(300);
	CHECK((Silent.P.Look==LOOK_DEAD)&&(Silent.W.G.Bombers[0].Kills==1));

	Cheater Old;
	Old.Sends(Old.P.X,Old.P.Y,Old.Jump());
	const uint32_t Seen=Old.W.G.Now-10;
	Burn(Old);
	for(int s=0;s<60;s++)
	{
		Old.Sends(Old.P.X,Old.P.Y,Old.Jump(),Deed::None,Old.W.G.Now-Seen);
	}
	CHECK(Old.P.Look==LOOK_DEAD);

	//He skips the time of the fire
	Cheater Skips;
	Skips.Sends(Skips.P.X,Skips.P.Y,Skips.Jump());
	Burn(Skips);
	Skips.W.Step(500);
	CHECK(Skips.P.Look!=LOOK_DEAD);
	Skips.Sends(Skips.P.X,Skips.P.Y,Skips.Jump());
	CHECK(Skips.P.Look==LOOK_DEAD);
}

//The host thought him beside it. Else he could stay in the wall, and the round would never end
static void TestWallOnRemotePlayer(void)
{
	Cheater C;
	C.W.G.IsSudden=true;
	C.W.G.Tiles[TileOf(C.P.X)][TileOf(C.P.Y)].Type=TILE_WALL;
	C.W.StepNet();
	CHECK((C.P.Look==LOOK_DEAD)&&(C.P.Suicides==1)&&(C.W.G.Bombers[0].Look!=LOOK_DEAD));
}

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

static SkinData SomeSkin(const std::vector<size_t>& Sizes)
{
	SkinData Skin={{"skin",{}},{}};
	for(size_t f=0;f<Sizes.size();f++)
	{
		std::string Data;
		for(size_t b=0;b<Sizes[f];b++)
		{
			Data+=char(b*7+b/256+f);
		}
		Skin.Offer.Files.push_back({std::to_string(f)+".wav",uint32_t(Sizes[f])});
		Skin.Files.push_back(Data);
	}
	return Skin;
}

//Two clients at once, over a bad line. The one that does not ask gets the name only
static void TestSkin(void)
{
	World W({Human("host")});
	const size_t GET=BLOCKS_OF_GET*SKIN_BLOCK;
	const SkinData Sent=SomeSkin({1,SKIN_BLOCK,SKIN_BLOCK+1,GET,GET+1,200000});
	HostSetup Setup={"","",UsualOptions(),{Human("host")}};
	Setup.Skin=Sent;
	W.H=std::make_unique<Host>(*W.pHostNet,W.G,Setup);
	for(const char* szName: {"a","b","c"})
	{
		W.Join({Human(szName)},{50,20,5});
	}
	W.Step(1000);
	for(const size_t c: {0,1})
	{
		CHECK(W.Clients[c]->C->Skin().has_value());
		W.Clients[c]->C->GetSkin();
	}
	int Ms=0;
	std::optional<SkinData> A,B;
	for(;(!A||!B)&&(Ms<60000);Ms+=STEP_MS)
	{
		W.Step();
		A=A?A:W.Clients[0]->C->TakeSkin();
		B=B?B:W.Clients[1]->C->TakeSkin();
	}
	CHECK(A&&B&&(A->Files==Sent.Files)&&(B->Files==Sent.Files)&&(A->Offer.Files[5].Name=="5.wav"));
	CHECK(!W.Clients[0]->C->TakeSkin()&&(W.Clients[2]->C->Skin()->Files.size()==6)&&!W.Clients[2]->C->TakeSkin());

	//It can not have them twice
	W.Clients[0]->C->GetSkin();
	W.Step(SKIN_LOST_MS+1000);
	CHECK(W.Clients[0]->C->IsPlaying()&&!W.Clients[0]->C->TakeSkin());

	//Nobody can use this name everywhere
	Setup.Skin.Offer.Skin="~x";
	W.H=std::make_unique<Host>(*W.pHostNet,W.G,Setup);
	const Client& D=*W.Join({Human("d")}).C;
	W.Step(1000);
	CHECK(D.IsPlaying()&&!D.Skin());
}

//A client asks for what does not come next: nothing comes. It gets each block once
static void TestWrongGets(void)
{
	World W({Human("host")});
	HostSetup Setup={"","",UsualOptions(),{Human("host")}};
	Setup.Skin=SomeSkin({10*SKIN_BLOCK,5});
	W.H=std::make_unique<Host>(*W.pHostNet,W.G,Setup);
	RawPeer& R=W.Connect();
	W.StepNet();
	R.Send(HelloMessage{});
	R.Send(GetBlockMessage{0,0}); //It is not in yet
	W.Step(50);
	R.Send(JoinMessage{JoinKind::Play,{Human("a")}});
	W.Step(50);
	for(const GetBlockMessage M: {GetBlockMessage{0,1},GetBlockMessage{1,0},GetBlockMessage{15,13981}})
	{
		R.Send(M);
	}
	W.Step(100);
	CHECK((R.Count<SkinMessage>()==1)&&(R.Count<BlockMessage>()==0));
	const auto Ask=[&](uint8_t File,uint32_t From)
	{
		for(int m=0;m<50;m++)
		{
			R.Send(GetBlockMessage{File,From});
		}
		W.Step(1000);
		return R.Count<BlockMessage>();
	};
	CHECK((Ask(0,0)==8)&&(Ask(0,0)==8)&&(Ask(0,8)==10)&&(Ask(0,10)==10)&&(Ask(1,0)==11)&&(Ask(1,0)==11)&&(Ask(2,0)==11));
	CHECK(!R.IsGone&&(R.Last<BlockMessage>().Data==Setup.Skin.Files[1]));
}

//What a host can do wrong with a skin. The client plays on, and has nothing of it
static void TestHostileSkin(void)
{
	const std::string Offer=WriteMessage(SkinMessage{"skin",{{"a.bmp",SKIN_BLOCK+2}}});
	const auto Block=[](uint8_t File,uint32_t Number,size_t Size) {return WriteMessage(BlockMessage{File,Number,std::string(Size,'x')});};
	const auto Named=[](const char* szSkin,const char* szFile,uint32_t Size=5) {return WriteMessage(SkinMessage{szSkin,{{szFile,Size}}});};
	const std::string First=Block(0,0,SKIN_BLOCK),Second=Block(0,1,2);
	const struct {std::vector<std::string> Sent; bool IsGood;} CASES[]={
		{{Offer,First,Second},true},
		{{Offer,Offer,First,Second},false}, //Only once
		{{First,Offer,Second},false},
		{{Offer,Second,First},false},
		{{Offer,First,First},false},
		{{Offer,First,Block(0,1,3)},false}, //More than it said
		{{Offer,First,Block(0,1,1)},false},
		{{Offer,Block(0,0,SKIN_BLOCK-1),Second},false},
		{{Offer,First,Block(1,1,2)},false},
		{{Offer,First,Block(0,2,2)},false},
		{{Offer,First,Second.substr(0,Second.size()-1)},false},
		{{Offer,First,Block(0,1,SKIN_BLOCK+1)},false},
		{{Offer,First},false}, //It stops
		{{Named("../skin","a.bmp"),Block(0,0,5)},false},
		{{Named("~recv","a.bmp"),Block(0,0,5)},false},
		{{Named("skin","..\\a.bmp"),Block(0,0,5)},false},
		{{Named("skin","/a.bmp"),Block(0,0,5)},false},
		{{Named("skin","a.exe"),Block(0,0,5)},false},
		{{Named("skin","a.bmp:b.bmp"),Block(0,0,5)},false},
		{{Named("skin","con.bmp"),Block(0,0,5)},false},
		{{Named("skin","a.bmp",MAX_SKIN_FILE+1),Block(0,0,SKIN_BLOCK)},false},
		{{Named("skin","a.bmp"),Block(0,0,5)},true},
	};
	for(const auto& Case: CASES)
	{
		MemoryNetwork Net(1);
		RawPeer Other;
		Other.pNet=Net.Open(HOST_PORT);
		const auto pNet=Net.Open();
		Client C(*pNet,MemoryNetwork::At(HOST_PORT),{Human("a")},Net.Now);
		bool HasAsked=false;
		int NumTaken=0;
		const auto Step=[&](void)
		{
			Net.Now+=STEP_MS;
			Other.Step();
			C.Step(Net.Now);
			NumTaken+=C.TakeSkin().has_value();
			if(C.Skin()&&!HasAsked)
			{
				HasAsked=true;
				C.GetSkin();
			}
		};
		Step();
		Step();
		for(const Message& M: std::vector<Message>{WelcomeMessage{2,1,false,""},RulesMessage{UsualOptions(),""},ChangesMessage{1,1,true,{},{}}})
		{
			Other.Send(M);
		}
		for(const std::string& M: Case.Sent)
		{
			Other.pNet->Send(Other.Other,Channel::Match,M);
			Step();
			Step();
			Step();
		}
		for(uint32_t Ms=0;Ms<SKIN_LOST_MS;Ms+=STEP_MS)
		{
			if(Ms%500==0)
			{
				Other.Send(PlacesMessage{1,1,0,0,{}});
			}
			Step();
		}
		CHECK(C.IsPlaying()&&((NumTaken==1)==Case.IsGood)&&(NumTaken<=1));
		Other.Send(BlockMessage{0,1,"xx"}); //Too late
		Step();
		Step();
		CHECK(C.IsPlaying()&&!C.TakeSkin());
	}
}

//One that connects to a client finds no host
//Changes for a time that the client has not reached fill its memory
static void TestTooManyChanges(void)
{
	for(const int NumMessages: {50,100})
	{
		World W({Human("host")});
		RawPeer R;
		R.pNet=W.Net.Open(4000);
		auto pNet=W.Net.Open();
		Client C(*pNet,MemoryNetwork::At(4000),{Human("a")},W.Net.Now);
		const auto Step=[&](void)
		{
			W.Net.Now+=10;
			R.Step();
			C.Step(W.Net.Now);
		};
		for(int s=0;s<10;s++)
		{
			Step();
		}
		R.Send(WelcomeMessage{2,1,false,""});
		R.Send(RulesMessage{UsualOptions(),""});
		R.Send(ChangesMessage{1,1,true,{},{}});
		Step();
		Step();
		const std::vector<Record> Many(2000,TileRecord{{1,1},{TILE_WALL,0,0,0}}); //14 kB
		for(int m=0;m<NumMessages;m++)
		{
			if(m==50)
			{
				Step(); //Not too many on the way
			}
			R.Send(ChangesMessage{uint32_t(m+2),300,false,{},Many});
		}
		Step();
		Step();
		CHECK(C.End()==(NumMessages==50?EndReason::None:EndReason::WrongMessage));
	}
}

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
	RUN(TestChat);
	RUN(TestChatAfterLeaver);
	RUN(TestForAnother);
	RUN(TestTooMuchChat);
	RUN(TestWrongPlaces);
	RUN(TestWrongSamples);
	RUN(TestLastNews);
	RUN(TestFireForCheaters);
	RUN(TestWallOnRemotePlayer);
	RUN(TestStrangers);
	RUN(TestFloods);
	RUN(TestManyVisitors);
	RUN(TestHostileHost);
	RUN(TestSkin);
	RUN(TestWrongGets);
	RUN(TestHostileSkin);
	RUN(TestTooManyChanges);
	RUN(TestClientIsNoHost);
	RUN(TestBadLine);
	RUN(TestCleanNames);
	RUN(TestOverEnet);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
