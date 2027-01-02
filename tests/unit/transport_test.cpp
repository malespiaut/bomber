//The same tests for both networks, then those that only make sense for real packets
#include <enet/enet.h>
#include <functional>
#include <set>
#include <utility>
#include "badline.h"
#include "check.h"
#include "memorynetwork.h"
#include "net/enettransport.h"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

static void Setup(void) {}

static const Address LOCAL={0x7f000001,0};
static const uint32_t TOO_LONG_MS=30000; //Of the time of the network. Only a broken test waits so long

//A program and all that it was told
struct Program
{
	std::unique_ptr<Transport> Net;
	std::vector<NetEvent> Events;

	int Count(NetEvent::Kind What) const
	{
		int Nb=0;
		for(const NetEvent& E: Events)
		{
			Nb+=E.What==What;
		}
		return Nb;
	}

	std::vector<std::string> Received(Channel Which) const
	{
		std::vector<std::string> All;
		for(const NetEvent& E: Events)
		{
			if((E.What==NetEvent::Kind::Received)&&(E.Which==Which))
			{
				All.push_back(E.Data);
			}
		}
		return All;
	}

	//Of the last one who came
	int Peer(void) const
	{
		int Last=-1;
		for(const NetEvent& E: Events)
		{
			Last=E.What==NetEvent::Kind::Connected?E.Peer:Last;
		}
		return Last;
	}
};

static bool IsGone(const Program& P)
{
	return P.Count(NetEvent::Kind::Gone)>0;
}

//One of both networks
class TestNet
{
public:
	virtual ~TestNet(void)=default;
	virtual Program Open(void)=0;
	virtual int Connect(Program& From,const Program& To,const Line& Like)=0; //Over a line of its own
	virtual Line& LineOf(const Program& From)=0;
	virtual uint32_t Now(void)=0;
	virtual void Pass(void)=0; //A short moment

	//Until it is true. False if that takes too long
	bool Wait(const std::vector<Program*>& All,const std::function<bool(void)>& IsDone)
	{
		const uint32_t Start=Now();
		while(Now()-Start<TOO_LONG_MS)
		{
			Pass();
			for(Program* pProgram: All)
			{
				for(NetEvent& E: pProgram->Net->Receive(0))
				{
					pProgram->Events.push_back(std::move(E));
				}
			}
			if(IsDone())
			{
				return true;
			}
		}
		return false;
	}
};

class InMemory: public TestNet
{
public:
	explicit InMemory(int LostMs): Net(38,LostMs) {}

	Program Open(void) override
	{
		return {Net.Open(),{}};
	}

	int Connect(Program& From,const Program& To,const Line& Like) override
	{
		LineOf(From)=Like;
		return From.Net->Connect(MemoryNetwork::At(To.Net->Port()));
	}

	Line& LineOf(const Program& From) override
	{
		return Net.LineOf(From.Net->Port());
	}

	uint32_t Now(void) override
	{
		return Net.Now;
	}

	void Pass(void) override
	{
		Net.Now+=5;
	}

private:
	MemoryNetwork Net;
};

class WithEnet: public TestNet
{
public:
	explicit WithEnet(int LostMs): LostMs(LostMs)
	{
		enet_initialize();
		pNobody=enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
		ENetAddress Own={};
		enet_address_set_host_ip(&Own,"127.0.0.1");
		enet_socket_bind(pNobody,&Own);
	}

	~WithEnet(void) override
	{
		enet_socket_destroy(pNobody);
		enet_deinitialize();
	}

	Program Open(void) override
	{
		OpenError Error;
		Program P={OpenEnet(LOCAL,Error,LostMs),{}};
		CHECK((P.Net!=nullptr)&&(Error==OpenError::None));
		return P;
	}

	int Connect(Program& From,const Program& To,const Line& Like) override
	{
		auto& pLine=Lines[From.Net->Port()];
		pLine=std::make_unique<BadLine>(Address{LOCAL.Ip,To.Net->Port()},Like,38);
		return From.Net->Connect(pLine->At());
	}

	Line& LineOf(const Program& From) override
	{
		return Lines[From.Net->Port()]->Now;
	}

	uint32_t Now(void) override
	{
		return enet_time_get();
	}

	void Pass(void) override
	{
		enet_uint32 Condition=ENET_SOCKET_WAIT_RECEIVE;
		enet_socket_wait(pNobody,&Condition,1); //Nobody sends to it: this only saves the processor
		for(const auto& L: Lines)
		{
			L.second->Step();
		}
	}

private:
	const int LostMs;
	ENetSocket pNobody;
	std::map<uint16_t,std::unique_ptr<BadLine>> Lines;
};

//Two that are connected
struct Pair
{
	Program Host,Client;

	Pair(TestNet& Net,const Line& Like): Host(Net.Open()),Client(Net.Open())
	{
		CHECK(Net.Connect(Client,Host,Like)==1);
		CHECK(Net.Wait(Both(),[&](void) {return (Host.Peer()>0)&&(Client.Peer()>0);}));
		CHECK(Client.Peer()==1);
	}

	std::vector<Program*> Both(void)
	{
		return {&Host,&Client};
	}
};

static std::string Numbered(int Number)
{
	//Some are so long that they go in several parts
	return std::to_string(Number)+":"+std::string(Number%100==0?5000:Number%40,char('a'+Number%26));
}

static void CheckAllInOrder(const std::vector<std::string>& Received,int Count)
{
	CHECK(int(Received.size())==Count);
	for(size_t m=0;m<Received.size();m++)
	{
		if(Received[m]!=Numbered(m))
		{
			printf("number %d is wrong\n",int(m));
			CHECK(!"order");
			return;
		}
	}
}

static void CheckGuaranteed(TestNet& Net)
{
	const int COUNT=2000;
	Pair P(Net,{20,15,20});
	for(int m=0;m<COUNT;m++)
	{
		P.Client.Net->Send(P.Client.Peer(),Channel::Match,Numbered(m));
		P.Client.Net->Send(P.Client.Peer(),Channel::Skins,Numbered(m));
		P.Host.Net->Send(P.Host.Peer(),Channel::Match,Numbered(m));
	}
	const size_t Num=COUNT;
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		return (P.Host.Received(Channel::Match).size()>=Num)&&(P.Host.Received(Channel::Skins).size()>=Num)&&(P.Client.Received(Channel::Match).size()>=Num);
	}));
	CheckAllInOrder(P.Host.Received(Channel::Match),COUNT);
	CheckAllInOrder(P.Host.Received(Channel::Skins),COUNT);
	CheckAllInOrder(P.Client.Received(Channel::Match),COUNT);
	CHECK(!IsGone(P.Host)&&!IsGone(P.Client));
}

//One message of each kind at a time, so that each one has its own packet
static void CheckUnguaranteed(TestNet& Net)
{
	const int COUNT=400;
	const uint32_t PACE_MS=5; //Faster, and most of them would be overtaken
	Pair P(Net,{5,20,20});
	int Sent=0;
	uint32_t SentAt=Net.Now();
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		if((Sent<COUNT)&&(Net.Now()-SentAt>=PACE_MS))
		{
			SentAt=Net.Now();
			P.Client.Net->Send(P.Client.Peer(),Sent%2==0?Channel::Match:Channel::Skins,std::to_string(Sent));
			P.Client.Net->Send(P.Client.Peer(),Channel::Places,std::to_string(Sent));
			Sent++;
		}
		return P.Host.Received(Channel::Match).size()+P.Host.Received(Channel::Skins).size()==size_t(COUNT);
	}));

	int Last=-1;
	const std::vector<std::string> Places=P.Host.Received(Channel::Places);
	for(const std::string& Text: Places)
	{
		CHECK(atoi(Text.c_str())>Last);
		Last=atoi(Text.c_str());
	}
	CHECK((Places.size()>COUNT/4)&&(Places.size()<COUNT));

	//A lost message holds up only its own channel
	int NumOvertakes=0;
	Last=-1;
	for(const NetEvent& E: P.Host.Events)
	{
		if((E.What==NetEvent::Kind::Received)&&(E.Which!=Channel::Places))
		{
			NumOvertakes+=atoi(E.Data.c_str())<Last;
			Last=std::max(Last,atoi(E.Data.c_str()));
		}
	}
	CHECK(NumOvertakes>0);
}

static const int SHORT_LOST_MS=1000;

static void CheckLost(TestNet& Net)
{
	Pair P(Net,{5,0,0});
	Net.LineOf(P.Client).IsCut=true;
	const uint32_t Start=Net.Now();
	uint32_t HostTold=0,ClientTold=0;
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		P.Host.Net->Send(P.Host.Peer(),Channel::Match,"x");
		HostTold=(HostTold==0)&&IsGone(P.Host)?Net.Now()-Start:HostTold;
		ClientTold=(ClientTold==0)&&IsGone(P.Client)?Net.Now()-Start:ClientTold;
		return (HostTold!=0)&&(ClientTold!=0);
	}));
	for(const uint32_t ToldMs: {HostTold,ClientTold})
	{
		//The silence can have begun before the cut. Later than the limit: for a slow computer
		if((ToldMs<SHORT_LOST_MS*3/5)||(ToldMs>SHORT_LOST_MS*2))
		{
			printf("told after %u ms\n",(unsigned)ToldMs);
			CHECK(!"time limit");
		}
	}
	CHECK((P.Host.Count(NetEvent::Kind::Gone)==1)&&(P.Client.Count(NetEvent::Kind::Gone)==1));
	CHECK(P.Client.Events.back().Peer==P.Client.Peer());
}

static void CheckShortCut(TestNet& Net)
{
	Pair P(Net,{5,0,0});
	Net.LineOf(P.Client).IsCut=true;
	P.Client.Net->Send(1,Channel::Match,"during");
	P.Client.Net->Send(1,Channel::Places,"lost");
	const uint32_t Start=Net.Now();
	CHECK(Net.Wait(P.Both(),[&](void) {return Net.Now()-Start>100;}));
	CHECK(P.Host.Received(Channel::Match).empty());
	Net.LineOf(P.Client).IsCut=false;
	P.Client.Net->Send(1,Channel::Match,"after");
	CHECK(Net.Wait(P.Both(),[&](void) {return P.Host.Received(Channel::Match).size()==2;}));
	CHECK(P.Host.Received(Channel::Match)==std::vector<std::string>({"during","after"}));
	CHECK(P.Host.Received(Channel::Places).empty()&&!IsGone(P.Host)&&!IsGone(P.Client));
}

//ENet waits two times longer after each try: 100, 200, 400, 800, 1600 ms. A match would stand still
static void CheckSoonAgain(TestNet& Net,uint32_t CutMs)
{
	Pair P(Net,{50,0,0});
	const uint32_t Start=Net.Now();
	CHECK(Net.Wait(P.Both(),[&](void) //Until the delay is known well
	{
		P.Client.Net->Send(1,Channel::Skins,"x");
		return Net.Now()-Start>1500;
	}));

	Net.LineOf(P.Client).IsCut=true;
	P.Client.Net->Send(1,Channel::Match,"during");
	const uint32_t CutAt=Net.Now();
	CHECK(Net.Wait(P.Both(),[&](void) {return Net.Now()-CutAt>CutMs;}));
	Net.LineOf(P.Client).IsCut=false;
	const uint32_t BackAt=Net.Now();
	CHECK(Net.Wait(P.Both(),[&](void) {return !P.Host.Received(Channel::Match).empty()||IsGone(P.Host);}));
	const uint32_t TookMs=Net.Now()-BackAt;
	if(IsGone(P.Host)||(TookMs>750)) //A tenth of LOST_MS, the way, and a slow computer
	{
		printf("took %u ms\n",(unsigned)TookMs);
		CHECK(!"soon again");
	}
}

//One length alone could end just before a try
static void CheckSoonAgain(TestNet& Net)
{
	for(const uint32_t CutMs: {1700,2600})
	{
		CheckSoonAgain(Net,CutMs);
	}
}

static void CheckNobody(TestNet& Net)
{
	Program Client=Net.Open();
	uint16_t Port;
	{
		const Program Closed=Net.Open();
		Port=Closed.Net->Port();
	}
	const uint32_t Start=Net.Now();
	CHECK(Client.Net->Connect({LOCAL.Ip,Port})==1);
	CHECK(Net.Wait({&Client},[&](void) {return IsGone(Client);}));
	CHECK((Client.Events.size()==1)&&(Client.Events[0].Peer==1)&&(Net.Now()-Start<=SHORT_LOST_MS*2));
}

static void CheckLeave(TestNet& Net)
{
	const int COUNT=300;
	Pair P(Net,{5,5,20});
	P.Host.Net->Send(P.Host.Peer(),Channel::Match,"too late");
	for(int m=0;m<COUNT;m++)
	{
		P.Client.Net->Send(1,Channel::Match,Numbered(m));
	}
	P.Client.Net->Leave(1);
	P.Client.Net->Send(1,Channel::Match,"after");
	CHECK(Net.Wait(P.Both(),[&](void) {return IsGone(P.Host);}));
	CheckAllInOrder(P.Host.Received(Channel::Match),COUNT);
	CHECK(P.Host.Events.back().What==NetEvent::Kind::Gone);
	CHECK(P.Client.Events.size()==1); //Only that it was connected

	//He comes back: another number
	const int Old=P.Host.Peer();
	CHECK(Net.Connect(P.Client,P.Host,{})==2);
	CHECK(Net.Wait(P.Both(),[&](void) {return (P.Host.Peer()!=Old)&&(P.Client.Peer()==2);}));
	P.Host.Net->Send(Old,Channel::Match,"for the old one");
	P.Host.Net->Leave(Old);
	P.Host.Net->Send(P.Host.Peer(),Channel::Match,"for the new one");
	CHECK(Net.Wait(P.Both(),[&](void) {return !P.Client.Received(Channel::Match).empty();}));
	CHECK(P.Client.Received(Channel::Match)[0]=="for the new one");
}

static void CheckEndOfProgram(TestNet& Net)
{
	Pair P(Net,{});
	P.Host.Net.reset();
	const uint32_t Start=Net.Now();
	CHECK(Net.Wait({&P.Client},[&](void) {return IsGone(P.Client);}));
	CHECK(Net.Now()-Start<SHORT_LOST_MS); //Told, and not only silent
}

static void CheckLargest(TestNet& Net)
{
	Pair P(Net,{});
	std::string Large(MAX_MESSAGE,'\0');
	for(size_t b=0;b<Large.size();b++)
	{
		Large[b]=char(b*7/3);
	}
	P.Client.Net->Send(1,Channel::Skins,Large);
	CHECK(Net.Wait(P.Both(),[&](void) {return !P.Host.Received(Channel::Skins).empty();}));
	CHECK(P.Host.Received(Channel::Skins)==std::vector<std::string>({Large}));

	P.Client.Net->Send(1,Channel::Skins,Large+"x");
	CHECK(Net.Wait(P.Both(),[&](void) {return IsGone(P.Host)&&IsGone(P.Client);}));
	CHECK(P.Host.Received(Channel::Skins).size()==1);
}

//He confirms nothing: what waits for him must not fill the memory
static void CheckUnsent(TestNet& Net)
{
	Pair P(Net,{});
	Net.LineOf(P.Client).IsCut=true;
	const std::string Large(MAX_MESSAGE,'x');
	const int MOST=MAX_WAITING/MAX_MESSAGE;
	for(int m=0;m<MOST;m++)
	{
		P.Host.Net->Send(P.Host.Peer(),Channel::Skins,Large);
	}
	CHECK(Net.Wait({&P.Host},[](void) {return true;})&&!IsGone(P.Host));
	P.Host.Net->Send(P.Host.Peer(),Channel::Skins,Large);
	CHECK(Net.Wait({&P.Host},[](void) {return true;})&&IsGone(P.Host));
}

//What has arrived makes room again
static void CheckMuchInAll(TestNet& Net)
{
	Pair P(Net,{});
	const std::string Large(MAX_MESSAGE,'x');
	const size_t COUNT=3*MAX_WAITING/MAX_MESSAGE;
	size_t Sent=0;
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		const size_t Arrived=P.Host.Received(Channel::Skins).size();
		for(;(Sent<COUNT)&&(Sent<Arrived+10);Sent++)
		{
			P.Client.Net->Send(1,Channel::Skins,Large);
		}
		return Arrived==COUNT;
	}));
	CHECK(!IsGone(P.Host)&&!IsGone(P.Client));
}

//More than MAX_MESSAGES, but not at once
static void CheckManyInAll(TestNet& Net)
{
	Pair P(Net,{});
	size_t Sent=0;
	for(const size_t Count: {4000,600})
	{
		for(size_t m=0;m<Count;m++,Sent++)
		{
			P.Client.Net->Send(1,Channel::Match,"x");
		}
		const uint32_t Start=Net.Now();
		CHECK(Net.Wait(P.Both(),[&](void)
		{
			return IsGone(P.Host)||((P.Host.Received(Channel::Match).size()==Sent)&&(Net.Now()-Start>700));
		}));
	}
	CHECK(!IsGone(P.Host)&&!IsGone(P.Client));
}

static void CheckFull(TestNet& Net)
{
	Program Host=Net.Open();
	std::vector<Program> Clients;
	std::vector<Program*> All={&Host};
	for(int c=0;c<=MAX_PEERS;c++)
	{
		Clients.push_back(Net.Open());
	}
	for(Program& C: Clients)
	{
		All.push_back(&C);
	}
	for(int c=0;c<MAX_PEERS;c++)
	{
		Net.Connect(Clients[c],Host,{});
		CHECK(Net.Wait(All,[&](void) {return (Host.Count(NetEvent::Kind::Connected)==c+1)&&(Clients[c].Peer()==1);}));
	}
	std::set<int> Peers;
	for(const NetEvent& E: Host.Events)
	{
		Peers.insert(E.Peer);
	}
	CHECK(Peers.size()==size_t(MAX_PEERS));

	Program& Late=Clients.back();
	Net.Connect(Late,Host,{});
	CHECK(Net.Wait(All,[&](void) {return IsGone(Late);}));
	CHECK((Late.Peer()==-1)&&(Host.Count(NetEvent::Kind::Connected)==MAX_PEERS)&&!IsGone(Host));
	CHECK(Host.Net->Connect({LOCAL.Ip,Late.Net->Port()})==-1);

	Clients[0].Net->Leave(1);
	CHECK(Net.Wait(All,[&](void) {return IsGone(Host);}));
	Net.Connect(Late,Host,{});
	CHECK(Net.Wait(All,[&](void) {return Late.Peer()==2;}));

	//Each one gets only his own
	for(const int Peer: Peers)
	{
		Host.Net->Send(Peer,Channel::Match,std::to_string(Peer));
	}
	CHECK(Net.Wait(All,[&](void)
	{
		for(int c=1;c<MAX_PEERS;c++)
		{
			if(Clients[c].Received(Channel::Match).empty())
			{
				return false;
			}
		}
		return true;
	}));
	std::set<std::string> Texts;
	for(int c=1;c<MAX_PEERS;c++)
	{
		CHECK(Clients[c].Received(Channel::Match).size()==1);
		Texts.insert(Clients[c].Received(Channel::Match)[0]);
	}
	CHECK(Texts.size()==size_t(MAX_PEERS-1));
}

static void CheckDelay(TestNet& Net)
{
	Pair P(Net,{50,0,0});
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		P.Client.Net->Send(1,Channel::Match,"x");
		const int DelayMs=P.Host.Net->DelayOf(P.Host.Peer());
		return (DelayMs>=90)&&(DelayMs<200)&&(P.Host.Received(Channel::Match).size()>50);
	}));
	CHECK(P.Client.Net->AddressOf(1).Ip==LOCAL.Ip);
	CHECK((P.Client.Net->AddressOf(7).Port==0)&&(P.Client.Net->DelayOf(7)==0));
}

template<class Net> static void RunOn(const char* szName)
{
	const struct
	{
		const char* szTest;
		void (*Check)(TestNet&);
		int LostMs;
	} ALL[]={
		{"guaranteed",CheckGuaranteed,LOST_MS},
		{"unguaranteed",CheckUnguaranteed,LOST_MS},
		{"lost",CheckLost,SHORT_LOST_MS},
		{"short cut",CheckShortCut,LOST_MS},
		{"soon again",CheckSoonAgain,LOST_MS},
		{"nobody",CheckNobody,SHORT_LOST_MS},
		{"leave",CheckLeave,LOST_MS},
		{"end of program",CheckEndOfProgram,LOST_MS},
		{"largest",CheckLargest,LOST_MS},
		{"unsent",CheckUnsent,LOST_MS},
		{"much in all",CheckMuchInAll,LOST_MS},
		{"many in all",CheckManyInAll,LOST_MS},
		{"full",CheckFull,SHORT_LOST_MS},
		{"delay",CheckDelay,LOST_MS},
	};
	for(const auto& T: ALL)
	{
		printf("%s: %s\n",szName,T.szTest);
		Net N(T.LostMs);
		T.Check(N);
	}
}

static void TestInMemory(void)
{
	RunOn<InMemory>("memory");
}

static void TestWithEnet(void)
{
	RunOn<WithEnet>("ENet");
}

static void TestSameInMemory(void)
{
	std::string Runs[2];
	for(std::string& Run: Runs)
	{
		InMemory Net(LOST_MS);
		Pair P(Net,{20,30,30});
		for(int m=0;m<200;m++)
		{
			P.Client.Net->Send(1,Channel(m%NUM_CHANNELS),std::to_string(m));
		}
		const uint32_t Start=Net.Now();
		Net.Wait(P.Both(),[&](void) {return Net.Now()-Start>10000;});
		for(const NetEvent& E: P.Host.Events)
		{
			Run+=E.Data+" ";
		}
	}
	CHECK((Runs[0]==Runs[1])&&(Runs[0].size()>300));
}

static void TestPortInUse(void)
{
	OpenError Error;
	const auto First=OpenEnet(LOCAL,Error); //Also keeps the sockets of Windows started
	CHECK(First&&(Error==OpenError::None)&&(First->Port()!=0));
	CHECK((OpenEnet({LOCAL.Ip,First->Port()},Error)==nullptr)&&(Error==OpenError::PortInUse));

	//Not an address of this computer. Some versions of Wine allow it
	ENetAddress Foreign={};
	enet_address_set_host_ip(&Foreign,"1.2.3.4");
	const ENetSocket Socket=enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
	const bool IsAllowed=enet_socket_bind(Socket,&Foreign)==0;
	enet_socket_destroy(Socket);
	if(IsAllowed)
	{
		printf("not checked: this system has every address\n");
		return;
	}
	CHECK((OpenEnet({0x01020304,0},Error)==nullptr)&&(Error==OpenError::NoNetwork));
}

static void TestFreePort(void)
{
	OpenError Error;
	const auto First=OpenEnet(LOCAL,Error);
	const Address Used={LOCAL.Ip,First->Port()};
	CHECK((OpenFreePort(Used,1,Error)==nullptr)&&(Error==OpenError::PortInUse));
	const auto Next=OpenFreePort(Used,NUM_GAME_PORTS,Error);
	CHECK(Next&&(Error==OpenError::None)&&(Next->Port()>Used.Port)&&(Next->Port()<Used.Port+NUM_GAME_PORTS));
}

static void TestFindComputer(void)
{
	uint32_t Ip=0;
	CHECK(FindComputer("localhost",Ip)&&(Ip>>24==127));
	CHECK(!FindComputer("nobody.invalid",Ip));
}

//A program that uses ENet in another way
struct Stranger
{
	ENetHost* pHost;
	ENetPeer* pPeer;

	Stranger(uint16_t Port,int NumChannels)
	{
		ENetAddress Own={},To={};
		enet_initialize();
		enet_address_set_host_ip(&Own,"127.0.0.1");
		To.host=Own.host;
		To.port=Port;
		pHost=enet_host_create(&Own,1,0,0,0);
		pPeer=enet_host_connect(pHost,&To,NumChannels,0);
	}

	~Stranger(void)
	{
		enet_host_destroy(pHost);
		enet_deinitialize();
	}

	bool IsConnected(void) const
	{
		return pPeer->state==ENET_PEER_STATE_CONNECTED;
	}

	void Step(void)
	{
		ENetEvent E;
		while(enet_host_service(pHost,&E,0)>0)
		{
			if(E.type==ENET_EVENT_TYPE_RECEIVE)
			{
				enet_packet_destroy(E.packet);
			}
		}
	}

	void Send(size_t Size,uint32_t Flags)
	{
		const std::string Data(Size,'x');
		enet_peer_send(pPeer,0,enet_packet_create(Data.data(),Data.size(),Flags));
	}
};

static void TestStrangers(void)
{
	WithEnet Net(SHORT_LOST_MS);
	Pair P(Net,{});
	const auto IsRefused=[&](size_t Size,uint32_t Flags)
	{
		Stranger S(P.Host.Net->Port(),NUM_CHANNELS);
		const int NumGone=P.Host.Count(NetEvent::Kind::Gone),NumReceived=P.Host.Count(NetEvent::Kind::Received);
		CHECK(Net.Wait(P.Both(),[&](void) {S.Step();return S.IsConnected()&&(P.Host.Count(NetEvent::Kind::Connected)==NumGone+2);}));
		S.Send(Size,Flags);
		S.Send(1,ENET_PACKET_FLAG_RELIABLE); //In the same channel: arrives only if the first one did
		const uint32_t Start=Net.Now();
		CHECK(Net.Wait(P.Both(),[&](void) {S.Step();return (Net.Now()-Start>200)||(P.Host.Count(NetEvent::Kind::Received)>NumReceived);}));
		const bool IsOut=P.Host.Count(NetEvent::Kind::Received)==NumReceived;
		enet_peer_disconnect_now(S.pPeer,0);
		CHECK(Net.Wait(P.Both(),[&](void) {return P.Host.Count(NetEvent::Kind::Gone)==NumGone+1;}));
		return IsOut;
	};
	CHECK(!IsRefused(10,ENET_PACKET_FLAG_RELIABLE));
	CHECK(!IsRefused(MAX_MESSAGE,ENET_PACKET_FLAG_RELIABLE));
	CHECK(IsRefused(MAX_MESSAGE+1,ENET_PACKET_FLAG_RELIABLE));
	CHECK(IsRefused(0,ENET_PACKET_FLAG_RELIABLE));

	//Two kinds that the game never sends. They are not guaranteed, so what comes later arrives
	const struct
	{
		uint32_t Flags;
		size_t Size;
	} KINDS[]={{ENET_PACKET_FLAG_UNSEQUENCED,7},{ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT,5000}};
	for(const auto& Kind: KINDS)
	{
		Stranger S(P.Host.Net->Port(),NUM_CHANNELS);
		const int NumConnected=P.Host.Count(NetEvent::Kind::Connected);
		CHECK(Net.Wait(P.Both(),[&](void) {S.Step();return S.IsConnected()&&(P.Host.Count(NetEvent::Kind::Connected)>NumConnected);}));
		const size_t NumBefore=P.Host.Events.size();
		S.Send(Kind.Size,Kind.Flags);
		S.Step();
		S.Send(1,ENET_PACKET_FLAG_RELIABLE);
		CHECK(Net.Wait(P.Both(),[&](void) {S.Step();return P.Host.Events.size()>NumBefore;}));
		CHECK((P.Host.Events.back().Data=="x")&&(P.Host.Events.size()==NumBefore+1));
	}

	//The right program has three channels
	const int NumConnected=P.Host.Count(NetEvent::Kind::Connected);
	Stranger S(P.Host.Net->Port(),1);
	bool WasConnected=false;
	CHECK(Net.Wait(P.Both(),[&](void) {S.Step();WasConnected=WasConnected||S.IsConnected();return WasConnected&&!S.IsConnected();}));
	CHECK(P.Host.Count(NetEvent::Kind::Connected)==NumConnected);
	CHECK(!IsGone(P.Client));
}

//A part of a few bytes can announce a long message, and ENet takes the memory for all of it
static void TestLyingParts(void)
{
	const struct
	{
		uint16_t Size;
		uint32_t Count,Number,Total,Offset;
		bool IsRefused;
	} PARTS[]={
		{548,3,0,1200,0,false}, //As ENet cuts for the smallest packets
		{548,3,1,1200,548,false},
		{104,3,2,1200,1096,false},
		{30,1,0,MAX_MESSAGE,0,true},
		{1200,1,0,1200,0,true}, //Needs no parts
		{30,3,0,MAX_MESSAGE,0,true},
		{547,3,0,1200,0,true},
		{548,3,3,1200,1644,true},
		{548,3,0,MAX_MESSAGE,0,true}, //Too few parts
		{548,MAX_MESSAGE,0,MAX_MESSAGE,0,true},
		{548,46,0,MAX_MESSAGE+1,0,true},
		{548,3,1,1200,500,true},
		{30,3,2,1200,1096,true}, //The last one leaves a hole
		{1,2,1,MAX_MESSAGE,MAX_MESSAGE-1,true},
	};
	WithEnet Net(LOST_MS);
	Pair P(Net,{});
	for(const auto& Part: PARTS)
	{
		Stranger S(P.Host.Net->Port(),NUM_CHANNELS);
		CHECK(Net.Wait(P.Both(),[&](void) {S.Step();return S.IsConnected()&&enet_list_empty(&S.pPeer->sentReliableCommands);}));
		ENetProtocol Lie={};
		Lie.header.command=ENET_PROTOCOL_COMMAND_SEND_FRAGMENT|ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE;
		Lie.sendFragment.startSequenceNumber=ENET_HOST_TO_NET_16(1);
		Lie.sendFragment.dataLength=ENET_HOST_TO_NET_16(Part.Size);
		Lie.sendFragment.fragmentCount=ENET_HOST_TO_NET_32(Part.Count);
		Lie.sendFragment.fragmentNumber=ENET_HOST_TO_NET_32(Part.Number);
		Lie.sendFragment.totalLength=ENET_HOST_TO_NET_32(Part.Total);
		Lie.sendFragment.fragmentOffset=ENET_HOST_TO_NET_32(Part.Offset);
		S.pPeer->channels[0].outgoingReliableSequenceNumber=Part.Number; //Part 0 has number 1
		const std::string Data(Part.Size,'x');
		enet_peer_queue_outgoing_command(S.pPeer,&Lie,enet_packet_create(Data.data(),Data.size(),ENET_PACKET_FLAG_RELIABLE),0,Part.Size);

		//The host confirms what it takes
		const uint32_t Start=Net.Now();
		bool IsTaken=false;
		CHECK(Net.Wait(P.Both(),[&](void)
		{
			S.Step();
			IsTaken=enet_list_empty(&S.pPeer->sentReliableCommands)&&enet_list_empty(&S.pPeer->outgoingSendReliableCommands);
			return IsTaken||(Part.IsRefused&&(Net.Now()-Start>200));
		}));
		if(IsTaken==Part.IsRefused)
		{
			printf("part %u of %u, %u bytes of %u\n",(unsigned)Part.Number,(unsigned)Part.Count,(unsigned)Part.Size,(unsigned)Part.Total);
			CHECK(!"refused");
		}
		enet_peer_disconnect_now(S.pPeer,0);
	}
	CHECK((P.Host.Count(NetEvent::Kind::Received)==0)&&!IsGone(P.Client));
}

//He leaves out a message, so that all later ones wait for it
static void TestMissingMessage(void)
{
	const struct
	{
		size_t Size;
		int Count;
		bool IsCut;
	} FLOODS[]={{MAX_MESSAGE,30,false},{MAX_MESSAGE,50,true},{1,3000,false},{1,6000,true}};
	for(const auto& Flood: FLOODS)
	{
		WithEnet Net(LOST_MS);
		Program Host=Net.Open();
		Stranger S(Host.Net->Port(),NUM_CHANNELS);
		CHECK(Net.Wait({&Host},[&](void) {S.Step();return S.IsConnected()&&(Host.Peer()>0);}));
		S.pPeer->channels[0].outgoingReliableSequenceNumber++;
		for(int m=0;m<Flood.Count;m++)
		{
			S.Send(Flood.Size,ENET_PACKET_FLAG_RELIABLE);
		}
		//Until all is confirmed, or he is out
		CHECK(Net.Wait({&Host},[&](void)
		{
			S.Step();
			return IsGone(Host)||(enet_list_empty(&S.pPeer->sentReliableCommands)&&enet_list_empty(&S.pPeer->outgoingSendReliableCommands));
		}));
		CHECK((IsGone(Host)==Flood.IsCut)&&(Host.Count(NetEvent::Kind::Received)==0));
	}
}

//What a game never does: thousands of messages at once. The others must not notice, and he must be out
static void TestManyAtOnce(void)
{
	const int NUM_HOSTILE=10;
	const uint32_t FRAME_MS=16;
	const int MOST_FRAMES=100; //With 256 messages in each, 150 would be too few for all
	const int ALL_COUNTS[]={4000,1300}; //In each channel: too many, and just not too many
	for(const int Count: ALL_COUNTS)
	{
		WithEnet Net(LOST_MS);
		Pair P(Net,{});
		std::vector<std::unique_ptr<Stranger>> Hostile;
		int NumFrames=0;
		uint32_t FrameAt=Net.Now();
		const auto WaitFrames=[&](const std::function<bool(void)>& IsDone)
		{
			return Net.Wait({&P.Client},[&](void)
			{
				for(const auto& pS: Hostile)
				{
					pS->Step();
				}
				if(Net.Now()-FrameAt>=FRAME_MS)
				{
					FrameAt=Net.Now();
					NumFrames++;
					for(NetEvent& E: P.Host.Net->Receive(0))
					{
						P.Host.Events.push_back(std::move(E));
					}
				}
				return IsDone();
			});
		};
		const auto SendAll=[&](Stranger& S,int Num)
		{
			for(int m=0;m<Num*NUM_CHANNELS;m++)
			{
				enet_peer_send(S.pPeer,m%NUM_CHANNELS,enet_packet_create("x",1,ENET_PACKET_FLAG_RELIABLE));
			}
		};

		//He leaves out the first message of each channel
		for(int h=0;h<NUM_HOSTILE;h++)
		{
			Hostile.push_back(std::make_unique<Stranger>(P.Host.Net->Port(),NUM_CHANNELS));
			Stranger& S=*Hostile.back();
			CHECK(WaitFrames([&](void) {return S.IsConnected();}));
			for(int c=0;c<NUM_CHANNELS;c++)
			{
				S.pPeer->channels[c].outgoingReliableSequenceNumber++;
			}
			SendAll(S,Count);
		}
		CHECK(WaitFrames([&](void)
		{
			for(const auto& pS: Hostile)
			{
				if(pS->IsConnected()&&!(enet_list_empty(&pS->pPeer->sentReliableCommands)&&enet_list_empty(&pS->pPeer->outgoingSendReliableCommands)))
				{
					return false;
				}
			}
			return true;
		}));
		CHECK(P.Host.Count(NetEvent::Kind::Received)==0);
		const bool IsOut=Count*NUM_CHANNELS>4096;
		CHECK(P.Host.Count(NetEvent::Kind::Gone)==(IsOut?NUM_HOSTILE:0));

		//Now he sends them, and all the others can be read
		for(const auto& pS: Hostile)
		{
			for(int c=0;pS->IsConnected()&&(c<NUM_CHANNELS);c++)
			{
				enet_uint16& Number=pS->pPeer->channels[c].outgoingReliableSequenceNumber;
				const enet_uint16 Last=std::exchange(Number,enet_uint16(0));
				enet_peer_send(pS->pPeer,c,enet_packet_create("x",1,ENET_PACKET_FLAG_RELIABLE));
				Number=Last;
			}
		}
		const int NumAll=IsOut?0:NUM_HOSTILE*NUM_CHANNELS*(Count+1);
		NumFrames=0;
		CHECK(WaitFrames([&](void) {return (NumFrames>=MOST_FRAMES)||(P.Host.Count(NetEvent::Kind::Received)==NumAll);}));
		CHECK(P.Host.Count(NetEvent::Kind::Received)==NumAll);

		//A plain flood
		CHECK(WaitFrames([&](void)
		{
			for(const auto& pS: Hostile)
			{
				if(pS->IsConnected()&&enet_list_empty(&pS->pPeer->outgoingSendReliableCommands))
				{
					SendAll(*pS,500);
				}
			}
			return IsGone(P.Client)||(P.Host.Count(NetEvent::Kind::Gone)>=NUM_HOSTILE);
		}));
		P.Client.Net->Send(1,Channel::Match,"still here");
		CHECK(WaitFrames([&](void) {return IsGone(P.Client)||(!P.Host.Events.empty()&&(P.Host.Events.back().Data=="still here"));}));
		CHECK(!IsGone(P.Client)&&(P.Host.Count(NetEvent::Kind::Gone)==NUM_HOSTILE));
	}
}

//The game can stand still, as when a window is moved: that is not the silence of the others
static void TestPause(void)
{
	const int LOST=500;
	WithEnet Net(LOST);
	Pair P(Net,{});
	const uint32_t Start=Net.Now();
	while(Net.Now()-Start<2*LOST)
	{
		Net.Pass();
	}
	P.Client.Net->Send(1,Channel::Match,"back");
	CHECK(Net.Wait(P.Both(),[&](void) {return !P.Host.Received(Channel::Match).empty()||IsGone(P.Host);}));
	CHECK(!IsGone(P.Host)&&!IsGone(P.Client));
}

//A socket of 127.0.0.1 can not send to another computer
static void TestUnreachable(void)
{
	WithEnet Net(SHORT_LOST_MS);
	Pair P(Net,{});
	const int Far=P.Host.Net->Connect({0x01020304,9});
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		P.Client.Net->Send(1,Channel::Match,"x");
		return IsGone(P.Host);
	}));
	CHECK((P.Host.Events.back().Peer==Far)&&(P.Host.Received(Channel::Match).size()>20)&&!IsGone(P.Client));
}

//Anyone can send any bytes to the port
static void TestRandomPackets(void)
{
	WithEnet Net(LOST_MS);
	Pair P(Net,{});
	std::mt19937 Dice(39);
	ENetAddress To={};
	enet_address_set_host_ip(&To,"127.0.0.1");
	To.port=P.Host.Net->Port();
	const ENetSocket Socket=enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
	int Left=20000;
	CHECK(Net.Wait(P.Both(),[&](void)
	{
		for(int i=0;(i<50)&&(Left>0);i++,Left--)
		{
			std::string Data(1+Dice()%200,'\0');
			for(char& Byte: Data)
			{
				Byte=char(Dice()%3==0?Dice():Dice()%16);
			}
			if(Dice()%4==0) //Starts as a connection does: to nobody, with a time, command 2
			{
				const std::string Start("\x8f\xff\0\0\x82\xff\0\1",8);
				Data.replace(0,std::min(Data.size(),Start.size()),Start);
			}
			ENetBuffer Buffer;
			Buffer.data=&Data[0];
			Buffer.dataLength=Data.size();
			enet_socket_send(Socket,&To,&Buffer,1);
		}
		return Left==0;
	}));
	enet_socket_destroy(Socket);
	P.Client.Net->Send(1,Channel::Match,"still here");
	CHECK(Net.Wait(P.Both(),[&](void) {return !P.Host.Received(Channel::Match).empty();}));
	CHECK((P.Host.Received(Channel::Match)[0]=="still here")&&!IsGone(P.Client));
}

static const int NUM_ECHOES=2000;

//The other program: sends back what it gets, until he leaves
static int Echo(void)
{
	OpenError Error;
	const auto Net=OpenEnet(LOCAL,Error);
	if(!Net)
	{
		return 1;
	}
	printf("%d\n",Net->Port());
	fflush(stdout);
	const uint32_t Start=enet_time_get();
	while(enet_time_get()-Start<2*TOO_LONG_MS) //Also when the test died
	{
		for(const NetEvent& E: Net->Receive(5))
		{
			if(E.What==NetEvent::Kind::Received)
			{
				Net->Send(E.Peer,E.Which,E.Data);
			}
			if(E.What==NetEvent::Kind::Gone)
			{
				return 0;
			}
		}
	}
	return 1;
}

static std::string OwnPath;

static void TestTwoPrograms(void)
{
#ifdef _WIN32
	const std::string Command="\"\""+OwnPath+"\" --echo\""; //cmd.exe removes the outer quotes
#else
	const std::string Command="'"+OwnPath+"' --echo";
#endif
	FILE* const Pipe=popen(Command.c_str(),"r");
	int Port=0;
	CHECK((Pipe!=NULL)&&(fscanf(Pipe,"%d",&Port)==1));
	OpenError Error;
	Program P={OpenEnet(LOCAL,Error),{}};
	const int Peer=P.Net->Connect({LOCAL.Ip,uint16_t(Port)});
	int Sent=0;
	const uint32_t Start=enet_time_get();
	while((P.Received(Channel::Match).size()<size_t(NUM_ECHOES))&&!IsGone(P)&&(enet_time_get()-Start<TOO_LONG_MS))
	{
		for(NetEvent& E: P.Net->Receive(5))
		{
			P.Events.push_back(std::move(E));
		}
		for(int i=0;(i<50)&&(P.Peer()==Peer)&&(Sent<NUM_ECHOES);i++)
		{
			P.Net->Send(Peer,Channel::Match,Numbered(Sent++));
		}
	}
	CheckAllInOrder(P.Received(Channel::Match),NUM_ECHOES);
	P.Net.reset();
	CHECK((Pipe!=NULL)&&(pclose(Pipe)==0));
}

int main(int argc,char** argv)
{
	if((argc>1)&&(strcmp(argv[1],"--echo")==0))
	{
		return Echo();
	}
	OwnPath=argv[0];
	InitChecks(argc,argv);
	RUN(TestInMemory);
	RUN(TestSameInMemory);
	RUN(TestWithEnet);
	RUN(TestPortInUse);
	RUN(TestFreePort);
	RUN(TestFindComputer);
	RUN(TestStrangers);
	RUN(TestLyingParts);
	RUN(TestMissingMessage);
	RUN(TestManyAtOnce);
	RUN(TestPause);
	RUN(TestUnreachable);
	RUN(TestRandomPackets);
	RUN(TestTwoPrograms);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
