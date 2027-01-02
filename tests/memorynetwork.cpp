#include "memorynetwork.h"
#include <algorithm>
#include <utility>

static const size_t DATAGRAM=1350; //ENet cuts longer messages. One lost part holds up all
static const uint32_t RETRY_MS=50; //On top of the way there and back. Two times longer after each try, up to LostMs/10
static const int MAX_TRIES=10;

struct Flight
{
	uint32_t DueAt;
	uint32_t Number; //In its channel
	std::string Data;
};

//One of the two programs of a link, and what is on the way to it
struct MemoryNetwork::End
{
	MemoryTransport* pProgram=NULL;
	uint16_t Port=0;
	int Peer=0; //How this program calls the other one
	bool IsConnected=false; //It was told
	bool IsOver=false; //It was told, or it left
	uint32_t ConnectedAt=0;
	bool IsEnding=false; //The other one leaves
	uint32_t EndsAt=0;
	std::vector<Flight> OnTheWay[NUM_CHANNELS];
	uint32_t LastDueAt[NUM_CHANNELS]={};
	uint32_t LastNumber[NUM_CHANNELS]={};
	uint32_t LastSeen=0; //In Channel::Places
	size_t Unsent=0;
	double FreeAt=0; //A slow line has passed all that was sent before
};

struct MemoryNetwork::Link
{
	End Ends[2]; //The one that connects comes first
	uint32_t SilentSince=0;
	bool IsSilent=false;
};

class MemoryTransport: public Transport
{
public:
	MemoryTransport(MemoryNetwork& Net,uint16_t OwnPort): Net(Net),OwnPort(OwnPort)
	{
		Net.Programs[OwnPort]=this;
	}

	~MemoryTransport(void) override
	{
		for(const auto& pLink: Net.Links)
		{
			for(int e=0;e<2;e++)
			{
				if(pLink->Ends[e].pProgram!=this)
				{
					continue;
				}
				MemoryNetwork::End& Other=pLink->Ends[1-e];
				for(std::vector<Flight>& Lost: Other.OnTheWay)
				{
					Lost.clear();
				}
				StartEnd(*pLink,Other,0);
				pLink->Ends[e].pProgram=NULL;
				pLink->Ends[e].IsOver=true;
			}
		}
		Net.Programs.erase(OwnPort);
	}

	int Connect(Address To) override
	{
		if(CountLinks()>=MAX_PEERS)
		{
			return -1;
		}
		auto pLink=std::make_unique<MemoryNetwork::Link>();
		MemoryNetwork::End& Own=pLink->Ends[0];
		MemoryNetwork::End& Other=pLink->Ends[1];
		Own.pProgram=this;
		Own.Port=OwnPort;
		Own.Peer=++LastPeer;
		Other.Port=To.Port;
		const auto Found=Net.Programs.find(To.Port);
		if((Found!=Net.Programs.end())&&(Found->second->CountLinks()<MAX_PEERS))
		{
			Other.pProgram=Found->second;
			Other.Peer=++Other.pProgram->LastPeer;
		}
		else
		{
			Other.IsOver=true;
			pLink->IsSilent=true; //Nobody answers
			pLink->SilentSince=Net.Now;
		}
		const int WayMs=Net.LineBetween(*pLink).DelayMs;
		Own.ConnectedAt=Net.Now+2*WayMs;
		Other.ConnectedAt=Net.Now+3*WayMs;
		Net.Links.push_back(std::move(pLink));
		return LastPeer;
	}

	void Send(int Peer,Channel Which,const std::string& Data) override
	{
		int e;
		MemoryNetwork::Link* const pLink=Find(Peer,e);
		if((pLink==NULL)||!pLink->Ends[e].IsConnected)
		{
			return;
		}
		MemoryNetwork::End& To=pLink->Ends[1-e];
		if(Data.empty()||(Data.size()>MAX_MESSAGE)||(To.Unsent+Data.size()>MAX_WAITING))
		{
			Events.push_back({NetEvent::Kind::Gone,Peer,Channel::Match,""});
			pLink->Ends[e].IsOver=true;
			StartEnd(*pLink,To,0);
			return;
		}
		Net.PutMessage(*pLink,To,Which,Data);
	}

	void Leave(int Peer) override
	{
		int e;
		MemoryNetwork::Link* const pLink=Find(Peer,e);
		if(pLink==NULL)
		{
			return;
		}
		pLink->Ends[e].IsOver=true;
		MemoryNetwork::End& To=pLink->Ends[1-e];
		StartEnd(*pLink,To,*std::max_element(To.LastDueAt,To.LastDueAt+NUM_CHANNELS));
	}

	std::vector<NetEvent> Receive(int) override
	{
		for(const auto& pLink: Net.Links)
		{
			for(int e=0;e<2;e++)
			{
				if((pLink->Ends[e].pProgram==this)&&!pLink->Ends[e].IsOver)
				{
					Net.Tell(*pLink,e,Events);
				}
			}
		}
		const auto IsDone=[](const auto& pLink) {return pLink->Ends[0].IsOver&&pLink->Ends[1].IsOver;};
		Net.Links.erase(std::remove_if(Net.Links.begin(),Net.Links.end(),IsDone),Net.Links.end());
		return std::exchange(Events,{});
	}

	int DelayOf(int Peer) const override
	{
		int e;
		const MemoryNetwork::Link* const pLink=Find(Peer,e);
		return pLink==NULL?0:2*Net.LineBetween(*pLink).DelayMs;
	}

	Address AddressOf(int Peer) const override
	{
		int e;
		const MemoryNetwork::Link* const pLink=Find(Peer,e);
		return pLink==NULL?Address{0,0}:MemoryNetwork::At(pLink->Ends[1-e].Port);
	}

	uint16_t Port(void) const override
	{
		return OwnPort;
	}

private:
	MemoryNetwork& Net;
	const uint16_t OwnPort;
	int LastPeer=0;
	std::vector<NetEvent> Events;

	int CountLinks(void) const
	{
		int Count=0;
		for(const auto& pLink: Net.Links)
		{
			for(const MemoryNetwork::End& E: pLink->Ends)
			{
				Count+=(E.pProgram==this)&&!E.IsOver;
			}
		}
		return Count;
	}

	MemoryNetwork::Link* Find(int Peer,int& e) const
	{
		for(const auto& pLink: Net.Links)
		{
			for(e=0;e<2;e++)
			{
				const MemoryNetwork::End& E=pLink->Ends[e];
				if((E.pProgram==this)&&(E.Peer==Peer)&&!E.IsOver)
				{
					return pLink.get();
				}
			}
		}
		return NULL;
	}

	//Not before this time
	void StartEnd(MemoryNetwork::Link& L,MemoryNetwork::End& Other,uint32_t After)
	{
		Other.IsEnding=true;
		Other.EndsAt=std::max<uint32_t>(After,Net.Now+Net.LineBetween(L).DelayMs);
	}
};

MemoryNetwork::MemoryNetwork(uint32_t Seed,int LostMs): LostMs(LostMs),Dice(Seed) {}
MemoryNetwork::~MemoryNetwork(void)=default;

std::unique_ptr<Transport> MemoryNetwork::Open(uint16_t Port)
{
	if(Port==0)
	{
		Port=++LastPort;
	}
	if(Programs.count(Port)!=0)
	{
		return nullptr;
	}
	return std::make_unique<MemoryTransport>(*this,Port);
}

Address MemoryNetwork::At(uint16_t Port)
{
	return {0x7f000001,Port};
}

Line& MemoryNetwork::LineOf(uint16_t Port)
{
	return Lines[Port];
}

Line MemoryNetwork::LineBetween(const Link& L) const
{
	Line Sum;
	for(const End& E: L.Ends)
	{
		const auto Found=Lines.find(E.Port);
		if(Found==Lines.end())
		{
			continue;
		}
		Sum.DelayMs+=Found->second.DelayMs;
		Sum.JitterMs+=Found->second.JitterMs;
		Sum.LossPercent=std::max(Sum.LossPercent,Found->second.LossPercent);
		Sum.IsCut=Sum.IsCut||Found->second.IsCut;
		Sum.BytesPerMs=std::max(Sum.BytesPerMs,Found->second.BytesPerMs); //One end only has it
	}
	return Sum;
}

void MemoryNetwork::PutMessage(Link& L,End& To,Channel Which,const std::string& Data)
{
	const int c=int(Which);
	const Line Way=LineBetween(L);
	const bool IsSure=Which!=Channel::Places;
	uint32_t SentAt=Now;
	if(Way.BytesPerMs>0)
	{
		const size_t HEADERS=40; //Of UDP and ENet
		To.FreeAt=std::max<double>(To.FreeAt,Now)+double(Data.size()+HEADERS)/Way.BytesPerMs;
		SentAt=uint32_t(To.FreeAt);
	}
	uint32_t DueAt=SentAt;
	for(size_t Part=0;Part*DATAGRAM<Data.size();Part++)
	{
		uint32_t PartAt=SentAt+TripMs(Way,Dice);
		const uint32_t FirstRetryMs=2*(Way.DelayMs+Way.JitterMs)+RETRY_MS;
		uint32_t RetryMs=FirstRetryMs;
		for(int Try=0;IsLost(Way,Dice)&&(Try<MAX_TRIES);Try++)
		{
			if(!IsSure)
			{
				return;
			}
			PartAt+=RetryMs;
			RetryMs=std::max<uint32_t>(FirstRetryMs,std::min<uint32_t>(2*RetryMs,LostMs/10));
		}
		DueAt=std::max(DueAt,PartAt);
	}
	if(IsSure) //It waits for those before it, in its channel only
	{
		DueAt=To.LastDueAt[c]=std::max(DueAt,To.LastDueAt[c]);
		To.Unsent+=Data.size();
	}
	To.OnTheWay[c].push_back({DueAt,++To.LastNumber[c],Data});
}

void MemoryNetwork::Tell(Link& L,int e,std::vector<NetEvent>& Events)
{
	End& To=L.Ends[e];
	const bool IsCut=LineBetween(L).IsCut||(L.Ends[1-e].pProgram==NULL&&!To.IsEnding);
	if(IsCut&&!L.IsSilent)
	{
		L.SilentSince=Now;
	}
	L.IsSilent=IsCut;
	if(IsCut&&(Now-L.SilentSince>=uint32_t(LostMs)))
	{
		Events.push_back({NetEvent::Kind::Gone,To.Peer,Channel::Match,""});
		To.IsOver=true;
		return;
	}

	if(!To.IsConnected)
	{
		if(IsCut||(Now<To.ConnectedAt))
		{
			return;
		}
		To.IsConnected=true;
		Events.push_back({NetEvent::Kind::Connected,To.Peer,Channel::Match,""});
	}

	//In the order of their time, over all channels
	std::vector<std::pair<uint32_t,NetEvent>> Due;
	for(int c=0;c<NUM_CHANNELS;c++)
	{
		const bool IsSure=Channel(c)!=Channel::Places;
		std::vector<Flight>& All=To.OnTheWay[c];
		std::stable_sort(All.begin(),All.end(),[](const Flight& A,const Flight& B) {return A.DueAt<B.DueAt;});
		size_t Used=0;
		for(;(Used<All.size())&&(All[Used].DueAt<=Now)&&!(IsCut&&IsSure);Used++) //What is sure is sent again until the line is back
		{
			const Flight& F=All[Used];
			if(!IsSure&&(IsCut||(F.Number<To.LastSeen)))
			{
				continue;
			}
			To.LastSeen=IsSure?To.LastSeen:F.Number;
			To.Unsent-=IsSure?F.Data.size():0;
			Due.push_back({F.DueAt,{NetEvent::Kind::Received,To.Peer,Channel(c),F.Data}});
		}
		All.erase(All.begin(),All.begin()+Used);
	}
	std::stable_sort(Due.begin(),Due.end(),[](const auto& A,const auto& B) {return A.first<B.first;});
	for(auto& D: Due)
	{
		Events.push_back(std::move(D.second));
	}

	const bool HasAll=To.OnTheWay[int(Channel::Match)].empty()&&To.OnTheWay[int(Channel::Skins)].empty();
	if(To.IsEnding&&!IsCut&&HasAll&&(Now>=To.EndsAt))
	{
		Events.push_back({NetEvent::Kind::Gone,To.Peer,Channel::Match,""});
		To.IsOver=true;
	}
}
