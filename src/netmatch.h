#ifndef _NETMATCH_H_
#define _NETMATCH_H_
#include <memory>
#include <string>
#include <vector>
#include "net/address.h"
#include "net/client.h"

//What the game does with src/net: texts for the player, and which program he talks to

//Why a client is not in the game any more, in the language of the player
std::string EndText(const Client& C);

//For the players who join by its address. Empty for the usual port, which nobody has to type
std::string PortText(uint16_t Port);

//From the address that the player typed to the first match. Each step is short, but for the one that
//looks for a name: the text of the step before tells it
class Joining
{
public:
	void Start(const std::string& Address,const std::vector<NewPlayer>& Players);
	void Step(uint32_t Now);

	bool IsPlaying(void) const {return pClient&&pClient->IsPlaying();}
	const std::string& Text(void) const {return Shown;} //What happens, or why it failed. Empty at first
	Client* Result(void) const {return pClient.get();} //None before the connection

private:
	std::optional<TypedAddress> Wanted; //Until it is connected
	bool IsTold=false; //The player has read that it looks for the address
	std::vector<NewPlayer> Players;
	std::string Shown;
	std::unique_ptr<Transport> pNet; //Goes after the client
	std::unique_ptr<Client> pClient;

	bool Prepare(void); //Looks for the name and opens the network. False if it can not
};
#endif
