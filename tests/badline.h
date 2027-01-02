//A bad line of real UDP packets to one program, for one other program. It runs in the test itself
#ifndef _BADLINE_H_
#define _BADLINE_H_
#include <memory>
#include "line.h"
#include "net/transport.h"

class BadLine
{
public:
	BadLine(Address To,const Line& Like,uint32_t Seed);
	~BadLine(void);

	Address At(void) const; //Connect to this address instead of To
	void Step(void); //Passes on what is due. Call it again and again

	Line Now;
	int NumSwallowed=0; //Packets that were lost

private:
	struct Sockets;
	std::unique_ptr<Sockets> pSockets;
};
#endif
