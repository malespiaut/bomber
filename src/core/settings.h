#ifndef _CORE_SETTINGS_H_
#define _CORE_SETTINGS_H_
#include <cstdint>
#include <string>

const int MAX_PLAYERS=4;
const int BMAX_NAME=32;
const int BMAX_PATH=128;
const int NUM_BONUS=17;

const uint8_t NUM_TEAMS=2;
const uint8_t VOID_TEAM=0;
const uint8_t RED_TEAM=1;
const uint8_t BLUE_TEAM=2;

const int ST_DEDICATED=0;
const int ST_MULTICAST=1;
const int ST_NORMAL=2;

const uint32_t MIN_FILE_BLOCK=64;
const uint32_t MAX_FILE_BLOCK=4096; //Must fit in DP_BUFSIZE with the headers

//Sent as it is to the other players: its layout must not change
struct GameOptions
{
	uint8_t BonusRepart[NUM_BONUS+1];
	uint8_t StartPos[2*MAX_PLAYERS];
	uint8_t NBBOMB;
	uint8_t NBBLAST;
	uint8_t BLOC_COND;
	uint8_t SIMULBOMB;
	uint8_t NBMINE;
	uint8_t MORTPNT;
	uint8_t AKPNT;
	int32_t RETNUCL;
	int32_t DISPRETNUCL;
	int32_t CANREV;
	uint32_t REV_TOUT;
	uint32_t MCH_TOUT;
	uint32_t SDDEATH_TOUT;
	uint32_t BOTLEVEL;
	int32_t TEAMPLAY;
	uint8_t TEAM1;
	uint8_t TEAM2;
	uint8_t TEAM3;
	uint8_t TEAM4;
};

struct Controls
{
	uint8_t Key_UP[4];
	uint8_t Key_DOWN[4];
	uint8_t Key_LEFT[4];
	uint8_t Key_RIGHT[4];
	uint8_t Key_FIRE1[4];
	uint8_t Key_FIRE2[4];
	uint8_t Key_FIRE3[4];
	uint8_t DIKey_UP[4];
	uint8_t DIKey_DOWN[4];
	uint8_t DIKey_LEFT[4];
	uint8_t DIKey_RIGHT[4];
	uint8_t DIKey_FIRE1[4];
	uint8_t DIKey_FIRE2[4];
	uint8_t DIKey_FIRE3[4];
};

struct TextMessages
{
	char F1TxtMsg[BMAX_PATH];
	char F2TxtMsg[BMAX_PATH];
	char F3TxtMsg[BMAX_PATH];
	char F4TxtMsg[BMAX_PATH];
	char F5TxtMsg[BMAX_PATH];
	char F6TxtMsg[BMAX_PATH];
	char F7TxtMsg[BMAX_PATH];
	char F8TxtMsg[BMAX_PATH];
};

struct SETTINGS
{
	char szConfigName[BMAX_PATH];
	char Nom[MAX_PLAYERS][BMAX_NAME];
	int32_t IsIA[MAX_PLAYERS];
	char szSelSkin[BMAX_PATH];
	char szSelMap[BMAX_PATH];
	int32_t ALLOWSPECTATORS;
	int32_t DBGMODE;
	int32_t USEDPPROTO;
	int32_t MIGRATEHOST;
	int32_t USEDINPUT;
	int32_t USEFLIP;
	int32_t USETBUFFER;
	int32_t DEBUG;
	int32_t DUPSBUFF;
	int32_t SPRVIDEO;
	int32_t ASYNCENUM;
	int32_t ENUMEVERY;
	int32_t Depth;
	uint32_t TEVERY;
	uint32_t NET_TOUT;
	int32_t ENABLESON;
	int32_t HISOUND;
	int32_t VSYNC;
	int32_t SHOWPING;
	int32_t TELSVR;
	int32_t TELCLNT;
	int32_t LOADSKIN;
	int32_t SAVESCORES;
	int32_t BOMBTCOLOR;
	int32_t PLAYERTCOLOR;
	int32_t VOICE; //No longer used, but keeps the layout of the settings files
	uint32_t SERVER_TYPE;
	uint32_t FILE_BLOCK_SIZE;
	uint32_t MAPDELAY;
	int32_t Volume;
	int32_t Brightness;
	int32_t Contrast;
	struct TextMessages TM;
	struct Controls	C;
	struct GameOptions GO;
	uint8_t cksum;
};

//They bring back into their ranges values that come from a file or from a host
uint8_t ValidTeam(uint8_t Team);
void LimitBlockSize(struct SETTINGS* pSettings);
void LimitGameOptions(struct GameOptions* GO);
void LimitSettings(struct SETTINGS* pSettings);

//A settings file: one "name = value" per line. A line starting with # is a comment.
//Names and messages keep the encoding that they have in the struct
std::string SettingsToText(const struct SETTINGS& Settings);
//What the text does not give, or gives wrong, stays as it was. A number out of its range is
//corrected. False for a damaged file or another format: then nothing changes
bool SettingsFromText(const std::string& Text,struct SETTINGS& Settings);
#endif
