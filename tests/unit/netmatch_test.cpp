//A player types an address in the menu and gets into the game of a host, or reads why not. With ENet
#include "netmatch.h"
#include <chrono>
#include <functional>
#include <thread>
#include "core/keyboard.h"
#include "core/match.h"
#include "drawntext.h"
#include "lstrings.h"
#include "net/enettransport.h"
#include "net/host.h"
#include "netmatchgame.h"
#include "ui/joinscreen.h"

static const uint32_t LOCAL=0x7f000001;
static uint32_t Now;

static void Setup(void)
{
	SetLanguage(Language::English);
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	Now=1000;
}

struct OpenGame
{
	Game G={};
	std::unique_ptr<Transport> pNet;
	std::unique_ptr<Host> H;

	explicit OpenGame(const std::vector<NewPlayer>& Players)
	{
		OpenError Error;
		pNet=OpenEnet({LOCAL,0},Error);
		H=std::make_unique<Host>(*pNet,G,HostSetup{"game","",UsualOptions(),Players});
		StartMatch(G);
		NewRound(G,H->Options());
	}

	std::string Address(void) const
	{
		return "127.0.0.1:"+std::to_string(pNet->Port());
	}
};

//The join screen of a player, with the keyboard
struct Joiner
{
	Menu M;
	char szAddress[BMAX_PATH]="";
	Joining J;
	int NumLooks=0;

	explicit Joiner(const std::string& Name)
	{
		const auto Join=[this,Name](void) {J.Start(szAddress,{{Name,VOID_TEAM,false}});};
		M.Open(MakeJoinScreen(M,szAddress,Join,[this](void) {NumLooks++;return J.Text();}));
	}

	void Type(const std::string& Address)
	{
		M.Step({{WindowEventType::Letters,Address},{WindowEventType::EnterKey,""}});
	}

	void Step(void)
	{
		CHECK(M.Step({}));
		J.Step(Now);
	}
};

static bool Wait(const std::vector<Joiner*>& All,OpenGame* pGame,const std::function<bool(void)>& IsDone,int StepMs=1)
{
	for(int s=0;(s<6000)&&!IsDone();s++)
	{
		Now+=StepMs;
		for(Joiner* const p: All)
		{
			p->Step();
		}
		if(pGame!=NULL)
		{
			pGame->H->Step(Now);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	return IsDone();
}

static void TestJoin(void)
{
	OpenGame Host({{"Zoé",VOID_TEAM,false}});
	Joiner A("Ann"),B("Bob");
	CHECK(A.J.Text().empty());
	A.Type(Host.Address());
	B.Type("localhost:"+std::to_string(Host.pNet->Port()));
	CHECK((A.J.Text()==LSZ_LOOKSFOR)&&(A.J.Result()==NULL));
	A.NumLooks=0;
	A.Step();
	CHECK((A.NumLooks>0)&&(A.J.Result()==NULL)); //It is on the screen before the look for the name
	CHECK(Wait({&A,&B},&Host,[&](void) {return A.J.IsPlaying()&&B.J.IsPlaying();}));
	CHECK(Host.G.NumPlayers==3);
	for(const Joiner* p: {&A,&B})
	{
		const Game& G=p->J.Result()->Match();
		CHECK((strcmp(G.Bombers[0].Name,"Zoé")==0)&&(G.NumPlayers>=2));
	}
}

//The host has all its time to answer, also after a name server that did not
static void TestSlowName(void)
{
	OpenGame Host({});
	Joiner A("Ann");
	A.Type("localhost:"+std::to_string(Host.pNet->Port()));
	A.Step();
	A.Step(); //Looks for the name
	Now+=ANSWER_MS+2000;
	CHECK(Wait({&A},&Host,[&](void) {return A.J.IsPlaying();}));
}

static std::string TextAfter(const std::string& Address,OpenGame* pGame,int StepMs=1)
{
	Joiner A("Ann");
	A.Type(Address);
	CHECK(Wait({&A},pGame,[&](void) {return A.J.Text()!=LSZ_LOOKSFOR;},StepMs));
	return A.J.Text();
}

static void TestReasons(void)
{
	OpenGame Full({4,{"x",VOID_TEAM,false}});
	for(const Language L: {Language::French,Language::English})
	{
		SetLanguage(L);
		CHECK(TextAfter("",NULL)==LSZ_BADADDRESS);
		CHECK(TextAfter("1.2.3.4.5",NULL)==LSZ_BADADDRESS);
		CHECK(TextAfter("nobody.invalid",NULL)==LSZ_NOCOMPUTER);
		CHECK(TextAfter(Full.Address(),&Full)==LSZ_DP_FULL);
	}

	//Nobody is there any more
	OpenGame Closed({});
	Closed.H->Close();
	CHECK(TextAfter(Closed.Address(),&Closed)==LSZ_NOANSWER);
	const std::string Address=Closed.Address();
	Closed.H.reset();
	Closed.pNet.reset();
	CHECK(TextAfter(Address,NULL,10)==LSZ_NOANSWER);
}

//With both numbers
static void TestOtherVersion(void)
{
	OpenError Error;
	const auto pNet=OpenEnet({LOCAL,0},Error);
	Joiner A("Ann");
	A.Type("127.0.0.1:"+std::to_string(pNet->Port()));
	CHECK(Wait({&A},NULL,[&](void)
	{
		for(const NetEvent& E: pNet->Receive(0))
		{
			if(E.What==NetEvent::Kind::Connected)
			{
				pNet->Send(E.Peer,Channel::Match,WriteMessage(RefusedMessage{RefuseReason::OtherVersion,7}));
				pNet->Leave(E.Peer);
			}
		}
		return A.J.Text()!=LSZ_LOOKSFOR;
	}));
	CHECK(A.J.Text()=="The game has network version 7, and yours version 1");
}

//The second try counts, and the first connection is over
static void TestAgain(void)
{
	OpenGame Host({});
	Joiner A("Ann");
	A.Type(Host.Address());
	CHECK(Wait({&A},&Host,[&](void) {return A.J.IsPlaying();}));
	A.J.Start(Host.Address(),{{"Again",VOID_TEAM,false}});
	CHECK(Wait({&A},&Host,[&](void) {return A.J.IsPlaying()&&(Host.G.NumPlayers==1);}));
	CHECK(strcmp(Host.G.Bombers[0].Name,"Again")==0);
	A.J.Start("no address",{});
	CHECK((A.J.Result()==NULL)&&(A.J.Text()==LSZ_BADADDRESS));
}

static void TestPortText(void)
{
	CHECK(PortText(GAME_PORT).empty());
	CHECK(PortText(31999)=="The others must add :31999 to your address");
}

static void TestGameName(void)
{
	Menu M;
	char szName[BMAX_NAME]="old";
	bool IsReady=false;
	M.Open(MakeGameNameScreen(M,szName,IsReady));
	CHECK(!M.Step({{WindowEventType::KeyPressed,"",PLACE_ESCAPE}})&&!IsReady);
	M.Open(MakeGameNameScreen(M,szName,IsReady));
	CHECK(!M.Step({{WindowEventType::Letters,"Émile"},{WindowEventType::EnterKey,""}})&&IsReady&&(strcmp(szName,"Émile")==0));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestJoin);
	RUN(TestSlowName);
	RUN(TestReasons);
	RUN(TestOtherVersion);
	RUN(TestAgain);
	RUN(TestPortText);
	RUN(TestGameName);
	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
