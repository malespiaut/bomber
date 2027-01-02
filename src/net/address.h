#ifndef _NET_ADDRESS_H_
#define _NET_ADDRESS_H_
#include <optional>
#include <string>
#include "net/transport.h"

struct TypedAddress
{
	std::string Name; //Of a computer that must be looked for. Empty if the address is complete
	struct Address At;
};

//"192.168.1.2" or a name, both with or without ":31999". Nothing if it can not be one
std::optional<TypedAddress> ReadAddress(const std::string& Text);
#endif
