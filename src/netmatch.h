#ifndef _NETMATCH_H_
#define _NETMATCH_H_
#include <memory>
#include <string>
#include <vector>
#include "net/address.h"
#include "net/client.h"
#include "net/host.h"
#include "platform/files.h"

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

//What a host offers to the others. Without files if it may not send them, or if they are too many or too large
enum class Sending
{
	Name,
	Files
};
SkinData ReadSkin(const GameFolders& Folders,const std::string& Name,Sending What);
//Of another player: nothing of it stays if it can not be complete. Never changes a skin that is there
bool SaveSkin(const GameFolders& Folders,const SkinData& Skin);

//Who writes, and to whom. By program, as the numbers of the players change when one leaves
struct ChatWay
{
	int From=0; //Which one of this computer
	ChatTo To=ChatTo::All;
	uint8_t Id=0; //For ChatTo::Player: his program, which one of it, and his name
	int Nth=0;
	std::string Name;
};

struct ChatLine
{
	std::string Text;
	uint8_t Color; //Of the player who wrote it
};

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

	bool HasOwn(int Nth) const {return IsOn()&&(NumberOf(OwnId(),Nth)>=0);} //A player of this computer
	ChatWay NextWay(const ChatWay& Way) const; //To all, his team, then each player on another computer
	ChatLine StartOf(const ChatWay& Way) const; //What goes before the text while he types
	std::string Say(uint32_t Now,const ChatWay& Way,const std::string& Text); //Why it can not, or empty
	std::vector<ChatLine> TakeChat(void); //What was written since the last call, here or elsewhere

	//The one that this computer can use now, as the host does. Once: when its name is known, or when its files are
	//here. To save and load them stops the picture for a moment, so a new one waits until nobody here walks
	std::optional<std::string> NewSkin(const GameFolders& Folders,bool MayReceive);

private:
	struct Guest
	{
		uint8_t Id; //Of his program
		std::string Name;
		long Kills; //As the texts want it
		long Suicides;
		uint8_t Team;
		uint8_t Color;
		bool IsBot;
	};

	std::unique_ptr<Transport> pNet; //Goes after the others
	std::unique_ptr<Host> pHost;
	std::unique_ptr<Client> pClient;
	std::vector<Guest> Guests; //By the number of the player
	std::vector<std::string> News;
	std::vector<ChatLine> Chat;
	ChatLimit Limit{CHAT_BURST};
	bool IsSkinSeen=false; //The one of the host
	uint32_t LastRound=0;
	bool IsQuiet=false; //A round starts, or the players of this computer are dead

	const Seats& AllSeats(void) const {return pClient?pClient->Players():pHost->AllSeats();}
	uint8_t OwnId(void) const {return pClient?pClient->Id():pHost->Id();}
	int NumberOf(uint8_t Id,int Nth) const; //-1 if he is gone
	void SeeGuests(const Game& G);
};
#endif
