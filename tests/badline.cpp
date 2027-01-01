#include "badline.h"
#include <enet/enet.h>
#include <list>

struct Datagram
{
	uint32_t DueAt;
	bool IsToHost;
	std::string Data;
};

struct BadLine::Sockets
{
	ENetSocket Near; //The other program sends to this one
	ENetSocket Far; //The host gets everything from this one
	ENetAddress Own={};
	ENetAddress Host={};
	ENetAddress Client={}; //Known with his first packet
	std::list<Datagram> OnTheWay;
	std::mt19937 Dice;
};

static ENetSocket OpenSocket(ENetAddress& Own)
{
	enet_address_set_host_ip(&Own,"127.0.0.1");
	Own.port=0;
	const ENetSocket S=enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
	enet_socket_bind(S,&Own);
	enet_socket_set_option(S,ENET_SOCKOPT_NONBLOCK,1);
	enet_socket_get_address(S,&Own);
	return S;
}

BadLine::BadLine(Address To,const Line& Like,uint32_t Seed): Now(Like),pSockets(std::make_unique<Sockets>())
{
	enet_initialize();
	ENetAddress Unused={};
	pSockets->Near=OpenSocket(pSockets->Own);
	pSockets->Far=OpenSocket(Unused);
	pSockets->Host.host=ENET_HOST_TO_NET_32(To.Ip);
	pSockets->Host.port=To.Port;
	pSockets->Dice.seed(Seed);
}

BadLine::~BadLine(void)
{
	enet_socket_destroy(pSockets->Near);
	enet_socket_destroy(pSockets->Far);
	enet_deinitialize();
}

Address BadLine::At(void) const
{
	return {ENET_NET_TO_HOST_32(pSockets->Own.host),pSockets->Own.port};
}

void BadLine::Step(void)
{
	Sockets& S=*pSockets;
	const uint32_t Time=enet_time_get();
	for(const bool IsToHost: {true,false})
	{
		char Bytes[4096];
		ENetBuffer Buffer;
		Buffer.data=Bytes;
		Buffer.dataLength=sizeof(Bytes);
		ENetAddress From={};
		int Size;
		while((Size=enet_socket_receive(IsToHost?S.Near:S.Far,&From,&Buffer,1))>0)
		{
			if(IsToHost)
			{
				S.Client=From;
			}
			if(Now.IsCut||IsLost(Now,S.Dice))
			{
				NumSwallowed++;
				continue;
			}
			S.OnTheWay.push_back({Time+TripMs(Now,S.Dice),IsToHost,std::string(Bytes,Size)});
		}
	}

	for(auto D=S.OnTheWay.begin();D!=S.OnTheWay.end();)
	{
		if(int32_t(Time-D->DueAt)<0)
		{
			++D;
			continue;
		}
		ENetBuffer Buffer;
		Buffer.data=&D->Data[0];
		Buffer.dataLength=D->Data.size();
		enet_socket_send(D->IsToHost?S.Far:S.Near,D->IsToHost?&S.Host:&S.Client,&Buffer,1);
		D=S.OnTheWay.erase(D);
	}
}
