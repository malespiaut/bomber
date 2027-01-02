#include "net/enettransport.h"
#include <enet/enet.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <utility>

static const size_t MAX_WAITING_PARTS=4096; //Of one peer: each part also takes memory of its own
//Of one peer at once. Each millisecond makes room for one more
static const uint32_t MAX_MESSAGES=4096;
static const uint32_t MAX_DATAGRAMS=1024; //Of one Receive, so that a flood does not stop the game
static const uint32_t LONGEST_PAUSE_MS=250; //From one Receive to the next, without the waiting

static ENetAddress ToEnet(Address From)
{
	ENetAddress To={};
	To.host=ENET_HOST_TO_NET_32(From.Ip);
	To.port=From.Port;
	return To;
}

//A message with holes, from a changed program, must not show what was in the memory before
static void* ENET_CALLBACK AllocateZeros(size_t Size)
{
	return calloc(1,Size);
}

//ENet takes the memory for the whole message at its first part, so a few bytes could announce much.
//ENet cuts a message in equal parts, only the last one can be shorter
static bool IsLyingPart(const ENetProtocolSendFragment& Part)
{
	const size_t HEADERS_SIZE=sizeof(ENetProtocolHeader)+sizeof(ENetProtocolSendFragment);
	const size_t SMALLEST=ENET_PROTOCOL_MINIMUM_MTU-HEADERS_SIZE;
	const size_t LARGEST=ENET_PROTOCOL_MAXIMUM_MTU-HEADERS_SIZE;
	const size_t Size=ENET_NET_TO_HOST_16(Part.dataLength);
	const size_t Count=ENET_NET_TO_HOST_32(Part.fragmentCount);
	const size_t Number=ENET_NET_TO_HOST_32(Part.fragmentNumber);
	const size_t Total=ENET_NET_TO_HOST_32(Part.totalLength);
	const size_t Offset=ENET_NET_TO_HOST_32(Part.fragmentOffset);
	if((Total>MAX_MESSAGE)||(Count<2)||(Count>Total)||(Number>=Count)||(Offset>=Total))
	{
		return true;
	}
	const bool IsLast=Number==Count-1;
	const size_t Usual=IsLast?Offset/Number:Size;
	if((Usual<SMALLEST)||(Usual>LARGEST)||(Offset!=Number*Usual)||((Count-1)*Usual>=Total)||(Count*Usual<Total))
	{
		return true;
	}
	return IsLast&&(Size!=Total-Offset);
}

//A changed program could fill the memory with parts that ENet does not count. So a datagram that
//ENet would not send for this game is ignored: 0 for a good one
static int ENET_CALLBACK RefuseStrange(ENetHost* pHost,ENetEvent*)
{
	const size_t TIME_SIZE=sizeof(enet_uint16);
	const uint8_t* const pData=pHost->receivedData;
	const size_t Size=pHost->receivedDataLength;
	if(Size<sizeof(ENetProtocolHeader)-TIME_SIZE)
	{
		return 1;
	}

	const bool HasTime=((pData[0]<<8)&ENET_PROTOCOL_HEADER_FLAG_SENT_TIME)!=0;
	size_t At=sizeof(ENetProtocolHeader)-(HasTime?0:TIME_SIZE);
	for(int Count=0;At<Size;Count++)
	{
		const int Command=pData[At]&ENET_PROTOCOL_COMMAND_MASK;
		const size_t PartSize=Command<ENET_PROTOCOL_COMMAND_COUNT?enet_protocol_command_size(Command):0;
		if((Count>=ENET_PROTOCOL_MAXIMUM_PACKET_COMMANDS)||(PartSize==0)||(PartSize>Size-At))
		{
			return 1;
		}

		ENetProtocol Part;
		memcpy(&Part,pData+At,PartSize);
		At+=PartSize;
		size_t DataSize=0;
		switch(Command)
		{
		case ENET_PROTOCOL_COMMAND_SEND_RELIABLE: DataSize=ENET_NET_TO_HOST_16(Part.sendReliable.dataLength); break;
		case ENET_PROTOCOL_COMMAND_SEND_UNRELIABLE: DataSize=ENET_NET_TO_HOST_16(Part.sendUnreliable.dataLength); break;
		case ENET_PROTOCOL_COMMAND_SEND_FRAGMENT:
			if(IsLyingPart(Part.sendFragment))
			{
				return 1;
			}
			DataSize=ENET_NET_TO_HOST_16(Part.sendFragment.dataLength);
			break;
		case ENET_PROTOCOL_COMMAND_SEND_UNSEQUENCED:
		case ENET_PROTOCOL_COMMAND_SEND_UNRELIABLE_FRAGMENT: return 1;
		default: continue; //Without data
		}
		if((DataSize==0)||(DataSize>Size-At))
		{
			return 1;
		}
		At+=DataSize;
	}
	return 0;
}

static void ENET_CALLBACK CountFreed(ENetPacket* pPacket)
{
	*(size_t*)pPacket->userData-=pPacket->dataLength;
}

class EnetTransport: public Transport
{
public:
	EnetTransport(Address Own,int LostMs): LostMs(LostMs)
	{
		ENetCallbacks Callbacks={};
		Callbacks.malloc=AllocateZeros;
		Callbacks.free=free;
		IsReady=enet_initialize_with_callbacks(ENET_VERSION,&Callbacks)==0;
		if(!IsReady)
		{
			return;
		}
		const ENetAddress At=ToEnet(Own);
		pHost=enet_host_create(&At,MAX_PEERS,NUM_CHANNELS,0,0);
		if(pHost!=NULL)
		{
			pHost->maximumPacketSize=MAX_MESSAGE;
			pHost->maximumWaitingData=MAX_WAITING; //Then ENet takes nothing more: HasTooMuch
			pHost->intercept=RefuseStrange;
			ReceivedAt=enet_time_get();
		}
	}

	~EnetTransport(void) override
	{
		for(size_t s=0;(pHost!=NULL)&&(s<Slots.size());s++)
		{
			enet_peer_disconnect_now(&pHost->peers[s],0);
		}
		enet_host_destroy(pHost);
		if(IsReady)
		{
			enet_deinitialize();
		}
	}

	EnetTransport(const EnetTransport&)=delete;

	bool IsOpen(void) const
	{
		return pHost!=NULL;
	}

	int Connect(Address To) override
	{
		const ENetAddress At=ToEnet(To);
		ENetPeer* const pPeer=enet_host_connect(pHost,&At,NUM_CHANNELS,0);
		if(pPeer==NULL)
		{
			return -1;
		}
		return StartSlot(SlotOf(pPeer));
	}

	void Send(int Peer,Channel Which,const std::string& Data) override
	{
		const int s=FindSlot(Peer);
		if((s<0)||(pHost->peers[s].state!=ENET_PEER_STATE_CONNECTED))
		{
			return;
		}
		Slot& S=Slots[s];
		if(Data.empty()||(Data.size()>MAX_MESSAGE)||(S.Unsent+Data.size()>MAX_WAITING))
		{
			End(s);
			return;
		}

		//Without the flag UNSEQUENCED, ENet drops the older ones
		ENetPacket* const pPacket=enet_packet_create(Data.data(),Data.size(),Which==Channel::Places?0:ENET_PACKET_FLAG_RELIABLE);
		pPacket->userData=&S.Unsent;
		pPacket->freeCallback=CountFreed;
		S.Unsent+=Data.size();
		if(enet_peer_send(&pHost->peers[s],uint8_t(Which),pPacket)!=0)
		{
			enet_packet_destroy(pPacket);
			End(s);
		}
	}

	void Leave(int Peer) override
	{
		const int s=FindSlot(Peer);
		if(s<0)
		{
			return;
		}
		Slots[s].Id=0; //No event any more
		Slots[s].LeftAt=enet_time_get();
		enet_peer_disconnect_later(&pHost->peers[s],0);
	}

	std::vector<NetEvent> Receive(int WaitMs) override
	{
		const uint32_t LastAt=ReceivedAt;
		const uint32_t MostWaitMs=WaitMs;
		const uint32_t FirstDatagram=pHost->totalReceivedPackets;
		int NumErrors=0;
		ENetEvent E;
		//No limit for the events: ENet does not read the socket before it has given all of them, and
		//the others would look silent. MAX_MESSAGES limits them
		while(pHost->totalReceivedPackets-FirstDatagram<MAX_DATAGRAMS)
		{
			const int Result=enet_host_service(pHost,&E,Events.empty()?WaitMs:0);
			WaitMs=0;
			if(Result>0)
			{
				AddEvent(E);
				continue;
			}
			//One peer that can not be reached must not stop the others
			if((Result==0)||(++NumErrors>MAX_PEERS))
			{
				break;
			}
		}
		ReceivedAt=enet_time_get();
		const uint32_t PassedMs=ReceivedAt-LastAt;
		CheckSlots(PassedMs-std::min(PassedMs,MostWaitMs),PassedMs); //Much to read also takes time
		return std::exchange(Events,{});
	}

	int DelayOf(int Peer) const override
	{
		const int s=FindSlot(Peer);
		return s<0?0:pHost->peers[s].roundTripTime;
	}

	Address AddressOf(int Peer) const override
	{
		const int s=FindSlot(Peer);
		if(s<0)
		{
			return {0,0};
		}
		const ENetAddress& At=pHost->peers[s].address;
		return {ENET_NET_TO_HOST_32(At.host),At.port};
	}

	uint16_t Port(void) const override
	{
		return pHost->address.port;
	}

private:
	//What ENet does not know of its peer with the same index
	struct Slot
	{
		int Id=0; //0: the game does not know this peer, or not any more
		uint32_t ConnectId=0; //Of ENet, to notice another connection
		uint32_t HeardAt=0;
		uint32_t LeftAt=0;
		size_t Unsent=0; //In bytes
		uint32_t NumMessages=0; //Received lately: MAX_MESSAGES
	};

	const int LostMs;
	bool IsReady=false;
	ENetHost* pHost=NULL;
	std::array<Slot,MAX_PEERS> Slots;
	int LastId=0;
	uint32_t ReceivedAt=0; //When the last call ended
	std::vector<NetEvent> Events;

	int SlotOf(const ENetPeer* pPeer) const
	{
		return pPeer-pHost->peers;
	}

	int FindSlot(int Peer) const
	{
		for(size_t s=0;(Peer>0)&&(s<Slots.size());s++)
		{
			if(Slots[s].Id==Peer)
			{
				return s;
			}
		}
		return -1;
	}

	int StartSlot(int s)
	{
		Slots[s].Id=++LastId;
		Slots[s].ConnectId=pHost->peers[s].connectID;
		Slots[s].HeardAt=enet_time_get();
		Slots[s].LeftAt=0;
		Slots[s].NumMessages=0;
		return LastId;
	}

	void TellGone(int s)
	{
		if(Slots[s].Id!=0)
		{
			Events.push_back({NetEvent::Kind::Gone,Slots[s].Id,Channel::Match,""});
		}
		Slots[s].Id=0;
	}

	//Also tells the other one, if he can hear it
	void End(int s)
	{
		enet_peer_disconnect_now(&pHost->peers[s],0);
		TellGone(s);
	}

	void AddEvent(const ENetEvent& E)
	{
		const int s=SlotOf(E.peer);
		switch(E.type)
		{
		case ENET_EVENT_TYPE_CONNECT:
			if(E.peer->channelCount!=NUM_CHANNELS)
			{
				End(s);
				return;
			}
			//Else ENet drops messages on purpose when the delay grows
			enet_peer_throttle_configure(E.peer,ENET_PEER_PACKET_THROTTLE_INTERVAL,ENET_PEER_PACKET_THROTTLE_ACCELERATION,0);
			//Short enough for some of them to get lost
			enet_peer_ping_interval(E.peer,RetryMs());
			if(Slots[s].Id==0)
			{
				StartSlot(s);
			}
			Events.push_back({NetEvent::Kind::Connected,Slots[s].Id,Channel::Match,""});
			return;

		case ENET_EVENT_TYPE_RECEIVE:
			if(Slots[s].Id!=0)
			{
				Events.push_back({NetEvent::Kind::Received,Slots[s].Id,Channel(E.channelID),std::string((const char*)E.packet->data,E.packet->dataLength)});
			}
			enet_packet_destroy(E.packet);
			if(++Slots[s].NumMessages>MAX_MESSAGES)
			{
				End(s);
			}
			return;

		case ENET_EVENT_TYPE_DISCONNECT:
			TellGone(s);
			return;

		default:
			return;
		}
	}

	uint32_t RetryMs(void) const
	{
		return std::max(LostMs/10,1);
	}

	//ENet waits two times longer after each try, without end, and sends no ping meanwhile. One
	//unlucky message would hold up the match for seconds, and make a good line look lost
	void RetrySoon(ENetPeer& P) const
	{
		const uint32_t MostMs=std::max(RetryMs(),P.roundTripTime+4*P.roundTripTimeVariance);
		for(ENetListIterator i=enet_list_begin(&P.sentReliableCommands);i!=enet_list_end(&P.sentReliableCommands);i=enet_list_next(i))
		{
			ENetOutgoingCommand& Sent=*(ENetOutgoingCommand*)i;
			Sent.roundTripTimeout=std::min(Sent.roundTripTimeout,MostMs);
			const uint32_t NextAt=Sent.sentTime+Sent.roundTripTimeout;
			if(int32_t(NextAt-P.nextTimeout)<0)
			{
				P.nextTimeout=NextAt;
			}
		}
	}

	static bool HasTooMuch(const ENetPeer& P)
	{
		if(P.totalWaitingData>=MAX_WAITING)
		{
			return true;
		}
		size_t NumParts=0;
		for(size_t c=0;c<P.channelCount;c++)
		{
			ENetChannel& C=P.channels[c];
			NumParts+=enet_list_size(&C.incomingReliableCommands)+enet_list_size(&C.incomingUnreliableCommands);
		}
		return NumParts>MAX_WAITING_PARTS;
	}

	//ENet itself notices a lost connection up to two times too late
	void CheckSlots(uint32_t PauseMs,uint32_t PassedMs)
	{
		const uint32_t Now=ReceivedAt;
		for(size_t s=0;s<Slots.size();s++)
		{
			Slot& S=Slots[s];
			ENetPeer& P=pHost->peers[s];
			S.NumMessages-=std::min(S.NumMessages,PassedMs);
			if(P.state==ENET_PEER_STATE_DISCONNECTED)
			{
				S.ConnectId=S.LeftAt=0;
				continue;
			}
			if(S.ConnectId!=P.connectID) //A stranger who is not connected yet
			{
				S.ConnectId=P.connectID;
				S.HeardAt=Now;
				S.LeftAt=0;
			}
			if(PauseMs>LONGEST_PAUSE_MS) //This program was busy: nobody else was silent
			{
				S.HeardAt+=PauseMs-LONGEST_PAUSE_MS;
			}
			if((P.lastReceiveTime!=0)&&(int32_t(P.lastReceiveTime-S.HeardAt)>0))
			{
				S.HeardAt=P.lastReceiveTime;
			}

			RetrySoon(P);

			const bool IsLost=int32_t(Now-S.HeardAt)>=LostMs;
			const bool IsLeaving=(S.LeftAt!=0)&&(Now-S.LeftAt>=uint32_t(LostMs)); //He does not confirm what was sent
			if(IsLost||IsLeaving||HasTooMuch(P))
			{
				End(s);
			}
		}
	}
};

std::unique_ptr<Transport> OpenEnet(Address Own,OpenError& Error,int LostMs)
{
	auto Opened=std::make_unique<EnetTransport>(Own,LostMs);
	if(Opened->IsOpen())
	{
		Error=OpenError::None;
		return Opened;
	}
	//ENet does not say why. With any other port it works: then it is the port
	const bool IsPort=(Own.Port!=0)&&EnetTransport({Own.Ip,0},LostMs).IsOpen();
	Error=IsPort?OpenError::PortInUse:OpenError::NoNetwork;
	return nullptr;
}

std::unique_ptr<Transport> OpenFreePort(Address First,int NumPorts,OpenError& Error)
{
	std::unique_ptr<Transport> pOpened;
	for(int p=0;(p<NumPorts)&&!pOpened;p++)
	{
		pOpened=OpenEnet({First.Ip,uint16_t(First.Port+p)},Error);
	}
	return pOpened;
}

bool FindComputer(const std::string& Name,uint32_t& Ip)
{
	ENetAddress Found={};
	if(enet_initialize()!=0)
	{
		return false;
	}
	const bool IsFound=enet_address_set_host(&Found,Name.c_str())==0;
	enet_deinitialize();
	Ip=ENET_NET_TO_HOST_32(Found.host);
	return IsFound;
}
