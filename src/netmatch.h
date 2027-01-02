#ifndef _NETMATCH_H_
#define _NETMATCH_H_
#include <memory>
#include <string>
#include <vector>
#include "net/address.h"
#include "net/client.h"
#include "net/host.h"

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
	friend class NetMatch; //It goes on with the match
	std::optional<TypedAddress> Wanted; //Until it is connected
	bool IsTold=false; //The player has read that it looks for the address
	std::vector<NewPlayer> Players;
	std::string Shown;
	std::unique_ptr<Transport> pNet; //Goes after the client
	std::unique_ptr<Client> pClient;

	bool Prepare(void); //Looks for the name and opens the network. False if it can not
};

//The scores of teams are kept without a language: see TEAM_MARKS. Names: those of this player
void NameTeams(std::vector<SavedScore>& Scores,const char* const (&Names)[NUM_TEAMS+1]);

//The match that this program plays with others, as their host or their client. The game has one, and
//none while it plays alone
class NetMatch
{
public:
	//A host: first the network, as it can fail. Nobody gets in before the second step. Why not, or empty
	std::string Open(void);
	void Begin(Game& G,const HostSetup& Setup);
	void Follow(Joining&& J); //A client, once it plays
	//Tells the others. Takes up to a second as a host, so that they all hear it
	void Stop(uint32_t Now);

	bool IsOn(void) const {return pHost||pClient;}
	bool IsClient(void) const {return bool(pClient);}
	bool HasOthers(void) const; //On other computers
	bool IsWaiting(void) const {return pClient&&pClient->IsWaiting();}
	std::string EndText(void) const {return pClient?::EndText(*pClient):"";} //Empty while it goes on
	uint16_t Port(void) const {return pNet?pNet->Port():0;}
	int DelayOf(int Player) const;
	const RulesMessage& Rules(void) const;
	void SetRules(const GameOptions& Options,const std::string& Map); //Only as a host

	//Plays one step and fills G, with its events. See Host::Step and Client::Step. A client does not use G.Now
	void Step(uint32_t Now,Game& G,const StepInput& Keys);
	std::vector<std::string> TakeNews(void); //Who came and who left since the last call

private:
	struct Guest
	{
		uint8_t Id; //Of his program
		std::string Name;
		long Kills; //As the texts want it
		long Suicides;
	};

	std::unique_ptr<Transport> pNet; //Goes after the others
	std::unique_ptr<Host> pHost;
	std::unique_ptr<Client> pClient;
	std::vector<Guest> Guests;
	std::vector<std::string> News;

	void SeeGuests(const Game& G);
};
#endif
