#ifndef _NET_TRANSPORT_H_
#define _NET_TRANSPORT_H_
#include <cstdint>
#include <string>
#include <vector>
#include "net/messages.h"

const uint16_t GAME_PORT=31998; //Of a host. If it is in use, one of the next ones
const int NUM_GAME_PORTS=4;
const int MAX_PEERS=16;
const int LOST_MS=5000; //Without a sign of life
//In bytes, for one peer: sent but not arrived, or arrived but not in turn, as an earlier one was lost
const size_t MAX_WAITING=1024*1024;

struct Address
{
	uint32_t Ip; //192.168.1.2 is 0xC0A80102
	uint16_t Port;
};

//There is no order between two channels
enum class Channel: uint8_t
{
	Match, //Arrives once and in order
	Places, //Can be lost. One that comes after a newer one is dropped
	Skins //As Match
};
const int NUM_CHANNELS=3;

struct NetEvent
{
	enum class Kind
	{
		Connected, //Also for a Connect of this program
		Received,
		Gone //Left, lost, or never there. The last event of this peer. Not after a Leave of this program
	};
	Kind What;
	int Peer; //A number from 1 that no later peer gets again
	Channel Which; //Of Received
	std::string Data;
};

//What a session needs of a network. One serves for a host and for a client. Nothing happens but in
//these functions. A number of a peer that is gone is ignored
class Transport
{
public:
	virtual ~Transport(void)=default; //Ends all connections at once: what has not arrived is lost

	virtual int Connect(Address To)=0; //Gives the peer, or -1 without room. Connected or Gone follows
	//Goes out with the next Receive. A message longer than MAX_MESSAGE, or more than MAX_WAITING,
	//ends the connection: the other one would miss something
	virtual void Send(int Peer,Channel Which,const std::string& Data)=0;
	virtual void Leave(int Peer)=0; //After all that was sent has arrived
	//Not always everything at once: call it again and again. It waits for WaitMs at most, until something comes
	virtual std::vector<NetEvent> Receive(int WaitMs)=0;

	virtual int DelayOf(int Peer) const=0; //There and back, in milliseconds
	virtual Address AddressOf(int Peer) const=0;
	virtual uint16_t Port(void) const=0; //Of this program
};
#endif
