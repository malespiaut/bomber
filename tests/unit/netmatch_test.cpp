//A player types an address in the menu and gets into the game of a host, or reads why not. With ENet
#include "netmatch.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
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

//One computer creates the game and the other one joins it, as bomber.cpp does
static void TestNetMatch(void)
{
	const char* const FRENCH[]={"","Rouge","Bleue"};
	const char* const ENGLISH[]={"","Red","Blue"};
	Game G={},Other={};
	NetMatch A,B;
	CHECK(!A.IsOn()&&(A.Port()==0)&&A.EndText().empty());
	CHECK(A.Open().empty()&&(A.Port()>=GAME_PORT)&&(A.Port()<GAME_PORT+NUM_GAME_PORTS)&&!A.IsOn());
	G.Now=5000;
	A.Begin(G,{"game","map",UsualOptions(),{{"Ann",RED_TEAM,false}}});
	StartMatch(G);
	NewRound(G,A.Rules().Options);
	CHECK(A.IsOn()&&!A.IsClient()&&!A.HasOthers());

	Joining J;
	J.Start("127.0.0.1:"+std::to_string(A.Port()),{{"Bob",RED_TEAM,false},{"Cid",BLUE_TEAM,false}});
	const auto Step=[&](const std::function<bool(void)>& IsDone)
	{
		for(int s=0;(s<3000)&&!IsDone();s++)
		{
			Now+=10;
			G.Now+=10;
			G.StepSeconds=Other.StepSeconds=0.01f;
			A.Step(Now,G,{});
			B.IsOn()?B.Step(Now,Other,{}):J.Step(Now);
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return IsDone();
	};
	CHECK(Step([&](void) {return J.IsPlaying();}));
	B.Follow(std::move(J));
	Other.Dice.State=77;
	CHECK(Step([&](void) {return Other.NumPlayers==3;}));
	CHECK(B.IsClient()&&B.HasOthers()&&A.HasOthers()&&(Other.Dice.State==77)&&(B.Rules().Map=="map"));
	CHECK((A.TakeNews()==std::vector<std::string>{"Bob entered the game","Cid entered the game"})&&A.TakeNews().empty());
	CHECK(B.TakeNews().empty()); //Those were there before
	G.Bombers[0].Kills=2;
	G.Bombers[1].Kills=3;
	CHECK(Step([&](void) {return Other.Bombers[1].Kills==3;}));
	A.SetRules(UsualOptions(),"other");
	CHECK(Step([&](void) {return B.Rules().Map=="other";})&&(B.Rules().Options.TEAMPLAY!=0));

	//The match goes on without them. Their team has one score, whatever the language
	B.Stop(Now);
	CHECK(!B.IsOn()&&Step([&](void) {return G.NumPlayers==1;})&&!A.HasOthers());
	CHECK(A.TakeNews()==std::vector<std::string>({"Bob exited with 3 Victims and 0 Autokills","Cid exited with 0 Victims and 0 Autokills"}));
	std::vector<SavedScore> French=G.Scores,English=G.Scores;
	NameTeams(French,FRENCH);
	NameTeams(English,ENGLISH);
	const auto Has=[](const std::vector<SavedScore>& All,const char* szName)
	{
		return std::count_if(All.begin(),All.end(),[&](const SavedScore& S) {return strcmp(S.Name,szName)==0;})==1;
	};
	CHECK(Has(French,"Rouge")&&Has(French,"Bleue")&&!Has(French,"Red")&&Has(English,"Red")&&Has(English,"Blue"));

	//The host leaves: the other one reads why it is over, and has the last scores
	Joining Again;
	Again.Start("127.0.0.1:"+std::to_string(A.Port()),{{"Dan",VOID_TEAM,false}});
	J=std::move(Again);
	CHECK(Step([&](void) {return J.IsPlaying();}));
	B.Follow(std::move(J));
	CHECK(Step([&](void) {return Other.NumPlayers==2;}));
	G.Bombers[0].Kills=9;
	std::thread Closing([&](void) {A.Stop(Now);});
	for(int s=0;(s<3000)&&B.EndText().empty();s++)
	{
		B.Step(Now+s,Other,{});
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	Closing.join();
	CHECK((B.EndText()==LSZ_HOSTLEFT)&&(Other.NumPlayers==2)&&(Other.Bombers[0].Kills==9)&&!A.IsOn());
	B.Stop(Now);
}

//Ann and a bot on one computer, Bob and Cid on another. Tab chooses the next one who reads it
static void TestChat(void)
{
	SetLanguage(Language::English);
	Game G={},Other={};
	NetMatch A,B;
	CHECK(!A.HasOwn(0)&&A.TakeChat().empty());
	CHECK(A.Open().empty());
	A.Begin(G,{"game","",UsualOptions(),{{"Ann",RED_TEAM,false},{"Bot",RED_TEAM,true}}});
	StartMatch(G);
	NewRound(G,A.Rules().Options);
	CHECK(A.HasOwn(0)&&!A.HasOwn(2)&&(A.NextWay({}).To==ChatTo::All)); //Nobody else is there

	Joining J;
	J.Start("127.0.0.1:"+std::to_string(A.Port()),{{"Bob",RED_TEAM,false},{"Cid",BLUE_TEAM,false}});
	const auto Step=[&](int NumSteps)
	{
		for(int s=0;s<NumSteps;s++)
		{
			Now+=10;
			G.Now+=10;
			A.Step(Now,G,{});
			J.IsPlaying()?B.Follow(std::move(J)):B.IsOn()?B.Step(Now,Other,{}):J.Step(Now);
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	};
	const auto Lines=[](NetMatch& N)
	{
		std::string All;
		for(const ChatLine& L: N.TakeChat())
		{
			All+=std::to_string(L.Color)+" "+L.Text+"\n";
		}
		return All;
	};
	for(int s=0;(s<3000)&&(Other.NumPlayers<4);s++)
	{
		Step(1);
	}
	CHECK(B.HasOwn(0)&&B.HasOwn(1)&&!B.HasOwn(2));

	ChatWay Way;
	CHECK(A.StartOf(Way).Text=="Ann (to all): ");
	CHECK(A.Say(Now,Way,"hi\n")=="");
	CHECK(A.StartOf(Way=A.NextWay(Way)).Text=="Ann (to the team): ");
	CHECK(A.Say(Now,Way,"red")=="");
	CHECK(A.StartOf(Way=A.NextWay(Way)).Text=="Ann (to Bob): ");
	CHECK(A.StartOf(Way=A.NextWay(Way)).Text=="Ann (to Cid): ");
	CHECK((A.Say(Now,Way,"psst")=="")&&(A.Say(Now,Way,"")=="")&&(A.Say(Now,Way,"\x1b")==""));
	CHECK(A.NextWay(Way).To==ChatTo::All);
	CHECK(Lines(A)=="0 Ann: hi\n0 Ann (to the team): red\n0 Ann (to Cid): psst\n");
	Step(50);
	CHECK(Lines(B)=="0 Ann: hi\n0 Ann (to the team): red\n0 Ann (to you): psst\n");

	//The other way round: a bot reads nothing, and each name is the one of this computer
	Way={1};
	CHECK(B.StartOf(Way=B.NextWay(Way)).Text=="Cid (to Ann): "); //No other one is blue
	CHECK(B.StartOf(Way).Color==3);
	CHECK(B.Say(Now,Way,"what?")=="");
	CHECK(B.NextWay(Way).To==ChatTo::All);
	Step(50);
	CHECK((Lines(A)=="3 Cid (to you): what?\n")&&(Lines(B)=="3 Cid (to Ann): what?\n"));

	//Too many
	for(int m=0;m<CHAT_BURST;m++)
	{
		CHECK(B.Say(Now+10000,{},std::string(200,'x'))=="");
	}
	CHECK(B.Say(Now+10000,{},"x")==LSZ_TOOMUCHCHAT);
	CHECK(Lines(B).size()==CHAT_BURST*(std::string("2 Bob: \n").size()+127));
	CHECK(B.Say(Now+11000,{},"x")=="");

	//The one he writes to leaves. Nobody else gets the text
	Way=A.NextWay(A.NextWay({}));
	CHECK(Way.Name=="Bob");
	B.Stop(Now);
	Step(100);
	Lines(A);
	CHECK((A.StartOf(Way).Text=="Ann (to Bob): ")&&(A.Say(Now,Way,"secret")=="Bob is not here any more")&&Lines(A).empty());
	CHECK(A.NextWay(Way).To==ChatTo::All);
	A.Stop(Now);
}

static const std::string FOLDER="netmatch_test.tmp/";
static const std::string OLD="old pictures";

static std::string ReadBack(const std::string& Path)
{
	std::string Data;
	CHECK(LoadFileData(Path,Data));
	return Data;
}

static std::vector<std::string> ListAll(const std::string& Folder)
{
	std::vector<std::string> Names;
	for(const auto& Entry: std::filesystem::directory_iterator(Folder))
	{
		Names.push_back(Entry.path().filename().u8string());
	}
	std::sort(Names.begin(),Names.end());
	return Names;
}

static GameFolders NewPlayerFolders(void)
{
	std::filesystem::remove_all(FOLDER);
	std::filesystem::create_directories(FOLDER+"skins/mine");
	CHECK(SaveFileData(FOLDER+"skins/mine/sprites.bmp",OLD));
	return {FOLDER,FOLDER,""};
}

static const GameFolders HOST_FOLDERS={DATA_FOLDER,"",""};

static void TestReadSkin(void)
{
	const SkinData Skin=ReadSkin(HOST_FOLDERS,"sdkskin",Sending::Files);
	CHECK((Skin.Offer.Skin=="sdkskin")&&(Skin.Offer.Files.size()==8)&&(Skin.Files.size()==8));
	for(size_t f=0;f<Skin.Files.size();f++)
	{
		CHECK((Skin.Offer.Files[f].Size==Skin.Files[f].size())&&(Skin.Files[f]==ReadBack(DATA_FOLDER "skins/sdkskin/"+Skin.Offer.Files[f].Name)));
	}
	CHECK(ReadSkin(HOST_FOLDERS,"sdkskin",Sending::Name).Offer.Files.empty()&&ReadSkin(HOST_FOLDERS,"",Sending::Files).Offer.Files.empty());

	//Only what the others take
	const GameFolders Own=NewPlayerFolders();
	for(const char* szOther: {"a.exe","b.wav.tmp","empty.wav"})
	{
		CHECK(SaveFileData(FOLDER+"skins/mine/"+szOther,szOther[0]=='e'?"":"x"));
	}
	CHECK(SaveFileData(FOLDER+"skins/mine/long.wav",std::string(MAX_SKIN_FILE+1,'x')));
	CHECK(SaveFileData(FOLDER+"skins/mine/READ.TXT","x"));
	CHECK(ReadSkin(Own,"mine",Sending::Files).Offer.Files.size()==2);
	for(int f=0;f<15;f++)
	{
		CHECK(SaveFileData(FOLDER+"skins/mine/"+std::to_string(f)+".wav","x"));
	}
	const SkinData TooMany=ReadSkin(Own,"mine",Sending::Files);
	CHECK((TooMany.Offer.Skin=="mine")&&TooMany.Offer.Files.empty()&&TooMany.Files.empty());
	std::filesystem::remove_all(FOLDER);
}

static void TestSaveSkin(void)
{
	using Names=std::vector<std::string>;
	const GameFolders Folders=NewPlayerFolders();
	const SkinData Good={{"new",{{"sprites.bmp",3},{"read me.txt",4}}},{"bmp","text"}};
	const auto Named=[&](const char* szName) {SkinData S=Good;S.Offer.Skin=szName;return S;};
	CHECK(SaveFileData(FOLDER+"skins/file","a file")&&MakeFolder(FOLDER+"skins/~recv")&&SaveFileData(FOLDER+"skins/~recv/old.exe","old"));
	CHECK(SaveSkin(Folders,Good));
	CHECK((ListAll(FOLDER+"skins")==Names{"file","mine","new"})&&(ListAll(FOLDER+"skins/new")==Names{"read me.txt","sprites.bmp"}));
	CHECK((ReadBack(FOLDER+"skins/new/sprites.bmp")=="bmp")&&(ReadBack(FOLDER+"skins/new/read me.txt")=="text"));

	//Nothing that is there changes, and nothing else stays
	for(const char* szThere: {"mine","MINE","new","file"})
	{
		CHECK(!SaveSkin(Folders,Named(szThere)));
	}
	SkinData Bad=Named("bad");
	Bad.Offer.Files[1].Name="no folder/a.txt"; //The second file fails
	CHECK(!SaveSkin(Folders,Bad));
	CHECK((ListAll(FOLDER+"skins")==Names{"file","mine","new"})&&(ReadBack(FOLDER+"skins/mine/sprites.bmp")==OLD)&&(ReadBack(FOLDER+"skins/file")=="a file"));

	//Never through a link. Windows may not allow to make one, and old Wine only says that it did
	std::error_code Error;
	std::filesystem::create_directory(FOLDER+"elsewhere");
	CHECK(SaveFileData(FOLDER+"elsewhere/keep","keep"));
	std::filesystem::create_directory_symlink(std::filesystem::absolute(FOLDER+"elsewhere"),FOLDER+"skins/~recv",Error);
	std::filesystem::create_directory_symlink(std::filesystem::absolute(FOLDER+"nowhere"),FOLDER+"skins/lost",Error);
	const bool HasLink=std::filesystem::is_symlink(std::filesystem::symlink_status(FOLDER+"skins/lost",Error));
#ifndef _WIN32
	CHECK(HasLink);
#endif
	CHECK(SaveSkin(Folders,Named("other")));
	CHECK(!HasLink||!SaveSkin(Folders,Named("lost")));
	CHECK((ListAll(FOLDER+"elsewhere")==Names{"keep"})&&!std::filesystem::exists(FOLDER+"nowhere")&&!std::filesystem::is_symlink(FOLDER+"skins/other"));
	std::filesystem::remove_all(FOLDER);
}

enum class Ends
{
	Never,
	Host, //Once the transfer is half done
	Round //Another one starts long after the transfer, and she plays already
};

//What a client uses in the end. It plays on all the time
static std::optional<std::string> SkinAfter(const GameFolders& Folders,const std::string& HostSkin,bool MayReceive,Ends End=Ends::Never)
{
	OpenGame Host({{"host",VOID_TEAM,false}});
	HostSetup Setup={"game","",UsualOptions(),{{"host",VOID_TEAM,false}}};
	Setup.Skin=ReadSkin(HOST_FOLDERS,HostSkin,Sending::Files);
	Host.H=std::make_unique<::Host>(*Host.pNet,Host.G,Setup);
	Joiner A("Ann");
	A.Type(Host.Address());
	CHECK(Wait({&A},&Host,[&](void) {return A.J.IsPlaying();}));
	NetMatch Net;
	Net.Follow(std::move(A.J));
	Game G={};
	std::optional<std::string> Skin;
	const int ROUND_ENDS=2000;
	for(int s=0;(s<8000)&&!Skin&&Net.EndText().empty();s++)
	{
		Now+=5;
		if((End==Ends::Round)&&((s==0)||(s==ROUND_ENDS)))
		{
			NewRound(Host.G,Host.H->Options());
		}
		Host.G.Now+=5;
		if((End!=Ends::Host)||(s<300))
		{
			Host.H->Step(Now);
		}
		Net.Step(Now,G,{});
		Skin=Net.NewSkin(Folders,MayReceive);
		CHECK(!Skin||(End!=Ends::Round)||((s>=ROUND_ENDS)&&(s<ROUND_ENDS+100)));
		std::this_thread::sleep_for(std::chrono::microseconds(200));
		if(!MayReceive&&(s>1000))
		{
			break;
		}
	}
	CHECK((End==Ends::Host)||(Net.EndText().empty()&&!Net.NewSkin(Folders,MayReceive)));
	Net.Stop(Now);
	return Skin;
}

static void TestSkinOfHost(void)
{
	using Names=std::vector<std::string>;
	const GameFolders Folders=NewPlayerFolders();
	const std::string SKINS=FOLDER+"skins";
	CHECK(!SkinAfter(Folders,"sdkskin",false)&&(ListAll(SKINS)==Names{"mine"}));
	CHECK(!SkinAfter(Folders,"sdkskin",true,Ends::Host)&&(ListAll(SKINS)==Names{"mine"}));
	CHECK(SkinAfter(Folders,"",false)=="");

	CHECK((SkinAfter(Folders,"beach",true,Ends::Round)=="beach")&&(ListAll(SKINS)==Names{"beach","mine"}));
	std::filesystem::remove_all(SKINS+"/beach");
	CHECK((SkinAfter(Folders,"sdkskin",true)=="sdkskin")&&(ListAll(SKINS)==Names{"mine","sdkskin"}));
	CHECK(ListAll(SKINS+"/sdkskin").size()==8);
	for(const std::string& File: ListAll(SKINS+"/sdkskin"))
	{
		CHECK(ReadBack(SKINS+"/sdkskin/"+File)==ReadBack(DATA_FOLDER "skins/sdkskin/"+File));
	}

	//It is there now, and stays as it is
	CHECK(SaveFileData(SKINS+"/sdkskin/sprites.bmp",OLD));
	CHECK((SkinAfter(Folders,"sdkskin",true)=="sdkskin")&&(ReadBack(SKINS+"/sdkskin/sprites.bmp")==OLD));
	std::filesystem::remove_all(FOLDER);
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
	RUN(TestNetMatch);
	RUN(TestChat);
	RUN(TestReadSkin);
	RUN(TestSaveSkin);
	RUN(TestSkinOfHost);
	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
