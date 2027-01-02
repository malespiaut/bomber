#ifndef _NET_ENETTRANSPORT_H_
#define _NET_ENETTRANSPORT_H_
#include <memory>
#include "net/transport.h"

enum class OpenError
{
	None,
	PortInUse, //Or not allowed
	NoNetwork
};

//Own: Ip 0 for all networks of this computer, and Port 0 for any free one. Empty if it fails
std::unique_ptr<Transport> OpenEnet(Address Own,OpenError& Error,int LostMs=LOST_MS);
//The first one that is not in use, of NumPorts from the one of First on
std::unique_ptr<Transport> OpenFreePort(Address First,int NumPorts,OpenError& Error);

//Asks the network for the address of a computer. That can take seconds
bool FindComputer(const std::string& Name,uint32_t& Ip);
#endif
