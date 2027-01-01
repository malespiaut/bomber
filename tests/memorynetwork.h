//A network in memory. The test gives it its time, so that a match of minutes takes no time and is
//always the same. It behaves like ENet: see the .cpp
#ifndef _MEMORYNETWORK_H_
#define _MEMORYNETWORK_H_
#include <deque>
#include <map>
#include <memory>
#include "line.h"
#include "net/transport.h"

class MemoryTransport;

//It must live longer than what it opens
class MemoryNetwork
{
public:
	explicit MemoryNetwork(uint32_t Seed,int LostMs=LOST_MS);
	~MemoryNetwork(void);

	std::unique_ptr<Transport> Open(uint16_t Port=0); //0 for any free one. Empty if it is in use
	static Address At(uint16_t Port);
	Line& LineOf(uint16_t Port); //Between this program and all others. The lines of both ends add up

	uint32_t Now=1000; //In milliseconds. Only the test changes it

private:
	friend class MemoryTransport;
	struct Link;
	struct End;

	const int LostMs;
	std::mt19937 Dice;
	uint16_t LastPort=40000;
	std::map<uint16_t,MemoryTransport*> Programs;
	std::map<uint16_t,Line> Lines;
	std::deque<std::unique_ptr<Link>> Links;

	Line LineBetween(const Link& L) const;
	void PutMessage(Link& L,End& To,Channel Which,const std::string& Data);
	void Tell(Link& L,int e,std::vector<NetEvent>& Events);
};
#endif
