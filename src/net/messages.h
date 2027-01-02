#ifndef _NET_MESSAGES_H_
#define _NET_MESSAGES_H_
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "core/board.h"
#include "core/player.h"
#include "core/settings.h"

//What the programs of one match tell each other. docs/protocol.md explains each field and its range.
//NAME is the one of that document

const uint16_t PROTOCOL_VERSION=1;
const size_t MAX_MESSAGE=24576; //In bytes

const uint8_t NOBODY_THERE=255; //In the place of a player
const size_t MAX_SAMPLES=32;
const size_t MAX_MATCH_EVENTS=512;
const int MAX_HEIRS=15;

const size_t MAX_SKIN_FILES=16;
const uint32_t MAX_SKIN_FILE=16*1024*1024; //In bytes
const uint32_t MAX_SKIN_TOTAL=32*1024*1024;
const uint32_t SKIN_BLOCK=1200;
const uint32_t MAX_SKIN_BLOCKS=(MAX_SKIN_FILE+SKIN_BLOCK-1)/SKIN_BLOCK; //Of one file

struct Cell
{
	uint8_t X; //Column
	uint8_t Y;
};

struct PixelPlace
{
	uint16_t X; //In pixels
	uint16_t Y;
};

struct Walk
{
	uint8_t Look; //Not LOOK_DEAD
	int8_t X; //-1 left, 1 right
	int8_t Y; //-1 up, 1 down
};

//Goes before all others. Every version can read it
struct HelloMessage
{
	static constexpr const char* NAME="HELLO";
	uint16_t Version=PROTOCOL_VERSION;
};

enum class RefuseReason: uint8_t //Other versions can send more
{
	OtherVersion=1,
	Full,
	NoSpectators,
	TooManySpectators,
	NotKnown
};

//Every version can read it
struct RefusedMessage
{
	static constexpr const char* NAME="REFUSED";
	RefuseReason Reason;
	uint16_t Version=PROTOCOL_VERSION; //Of the host
};

enum class JoinKind: uint8_t
{
	Play,
	Watch,
	ComeBack //After the host left
};

struct NewPlayer
{
	std::string Name;
	uint8_t Team;
	bool IsBot;
};

struct JoinMessage
{
	static constexpr const char* NAME="JOIN";
	JoinKind Kind;
	std::vector<NewPlayer> Players; //None but to play
};

struct WelcomeMessage
{
	static constexpr const char* NAME="WELCOME";
	uint8_t Id; //Of the program that gets it
	uint8_t HostId;
	bool Migrates; //Another one can become host
	std::string Game; //Name
};

struct RulesMessage
{
	static constexpr const char* NAME="RULES";
	struct GameOptions Options; //Without TEAM1 to TEAM4: the players hold their teams
	std::string Map; //Empty for the default one
};

enum class MatchEventType: uint8_t
{
	BombExploded=1,
	Bonus,
	Cow,
	Teleport,
	Death,
	Beep,
	Killed,
	Suicide,
	SuddenDeath
};

struct MatchEvent
{
	MatchEventType Type;
	uint8_t Player; //Or NOBODY_THERE
	struct Cell At;
	uint8_t Other; //Player or NOBODY_THERE
};

struct TileRecord
{
	static constexpr const char* NAME="Tile";
	struct Cell At;
	struct Tile Now;
};

struct BombRecord
{
	static constexpr const char* NAME="Bomb";
	uint8_t Owner;
	uint8_t Slot;
	struct Cell At;
	uint8_t FirstPicture;
	uint32_t LitAt;
	uint8_t Reach;
	uint8_t TriggerReach;
	uint8_t MustExplode;
};

struct BombGoneRecord
{
	static constexpr const char* NAME="Bomb gone";
	uint8_t Owner;
	uint8_t Slot;
};

struct BlastRecord
{
	static constexpr const char* NAME="Blast";
	uint8_t Owner;
	uint8_t Slot;
	struct Cell At;
	uint8_t Type;
	uint32_t LitAt;
};

struct BlastGoneRecord
{
	static constexpr const char* NAME="Blast gone";
	uint8_t Owner;
	uint8_t Slot;
};

struct PlayerRecord
{
	static constexpr const char* NAME="Player";
	uint8_t Number;
	uint8_t Id; //Of his program
	bool InGame,IsDead,IsBot,HasRemote,HasFakes,IsReversed;
	std::string Name;
	uint8_t Team;
	struct PixelPlace At;
	uint8_t Jump; //One more each time the host puts him somewhere
	uint8_t MaxBombs;
	uint8_t BombsLeft;
	uint8_t Reach;
	uint8_t MinesLeft;
	uint8_t FuseType;
	uint32_t FuseAt;
	uint32_t ReversedAt;
	uint16_t Kills;
	uint16_t Suicides;
	uint32_t Rounds;
};

struct PlayerLeftRecord
{
	static constexpr const char* NAME="Player left";
	uint8_t Number;
};

struct MatchRecord
{
	static constexpr const char* NAME="Match";
	uint32_t Round;
	uint32_t StartedAt;
	uint32_t WonAt;
	bool IsSudden;
	uint32_t WallsAt;
	uint8_t WallColumn;
	uint8_t SecondsLeft;
	uint8_t Roster; //One more each time a player comes or leaves
};

//Of a player who left, or of his team
struct LeftScoreRecord
{
	static constexpr const char* NAME="Score";
	uint8_t Index;
	uint8_t Team; //VOID_TEAM for a player
	std::string Name; //Empty for a team
	uint32_t Kills;
	uint32_t Suicides;
	uint32_t Rounds;
};

//Each one goes out with its place in this list, from 1
using Record=std::variant<TileRecord,BombRecord,BombGoneRecord,BlastRecord,BlastGoneRecord,PlayerRecord,PlayerLeftRecord,MatchRecord,LeftScoreRecord>;

struct ChangesMessage
{
	static constexpr const char* NAME="CHANGES";
	uint32_t Number;
	uint32_t Time;
	bool IsWhole;
	std::vector<MatchEvent> Events;
	std::vector<Record> Records; //In the order of the changes
};

struct PlayerPlace
{
	struct PixelPlace At;
	struct Walk Goes;
	uint16_t DelayMs;
};

struct PlacesMessage
{
	static constexpr const char* NAME="PLACES";
	uint32_t Time;
	uint32_t LastChange;
	uint8_t Roster;
	uint32_t Ack; //Number of the last sample that the host handled
	std::vector<PlayerPlace> Players;
};

struct OwnPlace
{
	struct PixelPlace At;
	uint8_t Jump;
	struct Walk Goes;
	Deed Does;
};

struct Sample
{
	uint32_t SeenAt; //V of the document
	std::vector<OwnPlace> Players; //As many as NumPlayers of the message
};

struct MovesMessage
{
	static constexpr const char* NAME="MOVES";
	uint32_t First; //Number of the first sample
	uint8_t NumPlayers;
	std::vector<Sample> Samples;
};

enum class ChatTo: uint8_t
{
	All,
	Team,
	Player
};

struct ChatMessage
{
	static constexpr const char* NAME="CHAT";
	uint8_t From; //Which one of his own players
	ChatTo To;
	uint8_t Player; //NOBODY_THERE but for ChatTo::Player
	uint8_t Roster;
	std::string Text;
};

struct SaidMessage
{
	static constexpr const char* NAME="SAID";
	uint8_t From; //Player, or NOBODY_THERE for the host itself
	ChatTo To;
	std::string Text;
};

struct Heir
{
	uint8_t Id;
	uint32_t Address; //192.168.1.2 is 0xC0A80102. 0 for the computer of the host
	uint16_t Port;
	bool CanHost;
};

struct HeirsMessage
{
	static constexpr const char* NAME="HEIRS";
	std::vector<Heir> Heirs; //Who joined first comes first
};

enum class LeaveReason: uint8_t
{
	HostLeaves=1,
	TooManyMessages
};

struct LeavingMessage
{
	static constexpr const char* NAME="LEAVING";
	LeaveReason Reason;
};

struct SkinFile
{
	std::string Name;
	uint32_t Size;
};

struct SkinMessage
{
	static constexpr const char* NAME="SKIN";
	std::string Skin; //Empty for the default one
	std::vector<SkinFile> Files;
};

//GetMessage is a macro of Windows
struct GetBlockMessage
{
	static constexpr const char* NAME="GET";
	uint8_t File;
	uint32_t From; //First block
};

struct BlockMessage
{
	static constexpr const char* NAME="BLOCK";
	uint8_t File;
	uint32_t Number;
	std::string Data;
};

//Each one goes out with its place in this list, from 1. HELLO and REFUSED keep theirs for ever
using Message=std::variant<HelloMessage,RefusedMessage,JoinMessage,WelcomeMessage,RulesMessage,ChangesMessage,PlacesMessage,MovesMessage,
	ChatMessage,SaidMessage,HeirsMessage,LeavingMessage,SkinMessage,GetBlockMessage,BlockMessage>;

bool IsSkinFileName(const std::string& Name); //A file that a host may send

//What a message can hold of a text of this computer: a settings file could have anything
std::string CleanText(const std::string& Text,size_t MaxBytes=BMAX_NAME-1);
std::vector<NewPlayer> CleanPlayers(std::vector<NewPlayer> Players);

std::string WriteMessage(Message M);
//Nothing if it is too short, too long, unknown, or if one field is out of its range. Who may send it
//and when is for the caller to check
std::optional<Message> ReadMessage(const std::string& Data);
#endif
