#include "core/settings.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <limits>
#include <map>
#include "core/bonus.h"
#include "core/mapfile.h"

void SetDefaultGameOptions(struct GameOptions* GO)
{
	memset(GO,0,sizeof(*GO)); //It goes through the network, gaps included
	GO->BonusRepart[0]=150; //No bonus
	GO->BonusRepart[BONUS_LONGER_BLAST]=50;
	GO->BonusRepart[BONUS_MORE_BOMBS]=45;
	GO->BonusRepart[BONUS_LONGEST_BLAST]=14;
	GO->BonusRepart[BONUS_SHORT_FUSE]=20;
	GO->BonusRepart[BONUS_NORMAL_FUSE]=10;
	GO->BonusRepart[BONUS_LONG_FUSE]=20;
	GO->BonusRepart[BONUS_FAKE_BOMBS]=20;
	GO->BonusRepart[BONUS_REMOTE_BOMBS]=25;
	GO->BonusRepart[BONUS_NUCLEAR]=8;
	GO->BonusRepart[BONUS_BLOW_UP_ALL]=15;
	GO->BonusRepart[BONUS_TELEPORT]=10;
	GO->BonusRepart[BONUS_MORE_MINES]=20;
	GO->BonusRepart[BONUS_REVERSED_KEYS]=15;
	const MapPlan Plan=DefaultMap();
	std::copy(std::begin(Plan.Starts),std::end(Plan.Starts),GO->StartPos);
	GO->BLOC_COND=50;
	GO->SIMULBOMB=10;
	GO->NBBOMB=1;
	GO->NBBLAST=1;
	GO->RETNUCL=true;
	GO->MORTPNT=3;
	GO->AKPNT=1;
	GO->REV_TOUT=15000;
	GO->MCH_TOUT=25000;
	GO->BOTLEVEL=3;
}

GameRules RulesOf(const struct GameOptions& GO)
{
	GameRules Rules={};
	std::copy(std::begin(GO.StartPos),std::end(GO.StartPos),Rules.Starts);
	Rules.StartBombs=GO.NBBOMB;
	Rules.StartReach=GO.NBBLAST;
	Rules.StartMines=GO.NBMINE;
	Rules.MostBombs=GO.SIMULBOMB;
	Rules.NuclearTakesRemote=GO.RETNUCL!=0;
	Rules.NuclearRemovesRemote=GO.DISPRETNUCL!=0;
	Rules.NormalFuseEndsReversed=GO.CANREV!=0;
	Rules.ReversedMs=GO.REV_TOUT;
	Rules.FuseMs=GO.MCH_TOUT;
	Rules.SuddenDeathMs=GO.SDDEATH_TOUT;
	Rules.IsTeamPlay=GO.TEAMPLAY!=0;
	Rules.KillPoints=GO.MORTPNT;
	Rules.SuicidePoints=GO.AKPNT;
	Rules.BotLevel=GO.BOTLEVEL;
	Rules.EndsRounds=true;
	return Rules;
}

uint8_t ValidTeam(uint8_t Team)
{
	return Team<=NUM_TEAMS?Team:VOID_TEAM;
}

void LimitBlockSize(struct SETTINGS* pSettings)
{
	pSettings->FILE_BLOCK_SIZE=std::clamp(pSettings->FILE_BLOCK_SIZE,MIN_FILE_BLOCK,MAX_FILE_BLOCK);
}

//The ranges of the dialog
void LimitGameOptions(struct GameOptions* GO)
{
	const uint8_t MAX_POINTS=32;
	const uint8_t MAX_MINES=8;
	const uint8_t MAX_REACH=20;
	const uint8_t MAX_BOMBS=50;
	const uint8_t PERCENT=100;
	const uint32_t MAX_SUDDEN_DEATH=1000*1000;
	const uint32_t EXPERT=3;

	GO->MORTPNT=std::min(GO->MORTPNT,MAX_POINTS);
	GO->AKPNT=std::min(GO->AKPNT,MAX_POINTS);
	GO->NBMINE=std::min(GO->NBMINE,MAX_MINES);
	GO->NBBLAST=std::clamp<uint8_t>(GO->NBBLAST,1,MAX_REACH);
	GO->SIMULBOMB=std::min(GO->SIMULBOMB,MAX_BOMBS);
	GO->NBBOMB=std::min(GO->NBBOMB,GO->SIMULBOMB);
	GO->BLOC_COND=std::min(GO->BLOC_COND,PERCENT);
	GO->SDDEATH_TOUT=std::min(GO->SDDEATH_TOUT,MAX_SUDDEN_DEATH);
	GO->BOTLEVEL=std::min(GO->BOTLEVEL,EXPERT);
	GO->TEAM1=ValidTeam(GO->TEAM1);
	GO->TEAM2=ValidTeam(GO->TEAM2);
	GO->TEAM3=ValidTeam(GO->TEAM3);
	GO->TEAM4=ValidTeam(GO->TEAM4);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		GO->StartPos[2*p]=std::min<uint8_t>(GO->StartPos[2*p],19);
		GO->StartPos[2*p+1]=std::min<uint8_t>(GO->StartPos[2*p+1],14);
	}
}

void LimitSettings(struct SETTINGS* pSettings)
{
	if(pSettings->SERVER_TYPE>ST_NORMAL)
		pSettings->SERVER_TYPE=ST_NORMAL;
	if(pSettings->NET_TOUT>4) //One of the five connections of the dialog
		pSettings->NET_TOUT=2;
	if((pSettings->Depth%8!=0)||(pSettings->Depth<8)||(pSettings->Depth>32))
		pSettings->Depth=16;
	pSettings->Volume=std::clamp<int32_t>(pSettings->Volume,8500,10000);
	pSettings->Brightness=std::clamp<int32_t>(pSettings->Brightness,0,10000);
	pSettings->Contrast=std::clamp<int32_t>(pSettings->Contrast,0,20000);
	pSettings->TEVERY=std::clamp<uint32_t>(pSettings->TEVERY,500,99999);
	pSettings->MAPDELAY=std::min<uint32_t>(pSettings->MAPDELAY,99);
	LimitBlockSize(pSettings);
	LimitGameOptions(&pSettings->GO);
}

//Gives every saved setting, with its name in the file, to V: to write or to read it.
//Not saved: DEBUG, which the command line decides, and StartPos, which the map gives
template<class SettingsType,class Visitor>
static void VisitSettings(SettingsType& S,Visitor& V)
{
	V.Section("General");
	V.String("configuration",S.szConfigName);
	V.String("skin",S.szSelSkin);
	V.String("map",S.szSelMap);
	V.Number("rounds before another map",S.MAPDELAY);
	V.Flag("save scores",S.SAVESCORES);
	V.Flag("window",S.DBGMODE);
	V.Flag("vertical sync",S.VSYNC);
	V.Flag("bombs in team colour",S.BOMBTCOLOR);
	V.Flag("players in team colour",S.PLAYERTCOLOR);
	V.Flag("sound",S.ENABLESON);
	V.Number("volume",S.Volume);

	V.Section("Network");
	V.Flag("allow spectators",S.ALLOWSPECTATORS);
	V.Flag("another player can become host",S.MIGRATEHOST);
	V.Flag("show ping",S.SHOWPING);
	V.Flag("send skins",S.TELSVR);
	V.Flag("receive skins",S.TELCLNT);
	V.Flag("use skin of host",S.LOADSKIN);

	V.Section("Messages");
	V.String("message F1",S.TM.F1TxtMsg);
	V.String("message F2",S.TM.F2TxtMsg);
	V.String("message F3",S.TM.F3TxtMsg);
	V.String("message F4",S.TM.F4TxtMsg);
	V.String("message F5",S.TM.F5TxtMsg);
	V.String("message F6",S.TM.F6TxtMsg);
	V.String("message F7",S.TM.F7TxtMsg);
	V.String("message F8",S.TM.F8TxtMsg);

	V.Section("Rules. Times are in milliseconds");
	V.Number("bombs at start",S.GO.NBBOMB);
	V.Number("mines at start",S.GO.NBMINE);
	V.Number("reach at start",S.GO.NBBLAST);
	V.Number("most bombs at once",S.GO.SIMULBOMB);
	V.Number("percentage of crates",S.GO.BLOC_COND);
	V.Number("points for a kill",S.GO.MORTPNT);
	V.Number("points lost for a suicide",S.GO.AKPNT);
	V.Flag("nuclear blast takes detonators",S.GO.RETNUCL);
	V.Flag("nuclear blast removes remote bombs bonus",S.GO.DISPRETNUCL);
	V.Flag("normal fuse ends reversed keys",S.GO.CANREV);
	V.Number("time of reversed keys",S.GO.REV_TOUT);
	V.Number("time of long and short fuses",S.GO.MCH_TOUT);
	V.Number("sudden death after",S.GO.SDDEATH_TOUT);
	V.Number("level of computer players",S.GO.BOTLEVEL);
	V.Flag("teams",S.GO.TEAMPLAY);

	V.Section("Chance of each bonus under a crate, from 0 to 255");
	const struct {const char* Name; int Bonus;} BONUSES[]={
		{"nothing",0},{"longer blast",3},{"one more bomb",4},{"longest blast",5},{"short fuse",6},
		{"normal fuse",7},{"long fuse",8},{"fake bombs",9},{"remote bombs",10},{"nuclear blast",11},
		{"blow up all bombs",12},{"teleport",14},{"one more mine",15},{"reversed keys",16},
	};
	for(const auto& B: BONUSES)
		V.Number(std::string("chance of ")+B.Name,S.GO.BonusRepart[B.Bonus]);

	V.Section("Players. Teams: 0 none, 1 red, 2 blue. Keys: numbers of Windows");
	const decltype(&S.GO.TEAM1) TEAMS[]={&S.GO.TEAM1,&S.GO.TEAM2,&S.GO.TEAM3,&S.GO.TEAM4};
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		const std::string Player="player "+std::to_string(p+1)+" ";
		V.String(Player+"name",S.Nom[p]);
		V.Flag(Player+"is the computer",S.IsIA[p]);
		V.Number(Player+"team",*TEAMS[p]);
		V.Number(Player+"key up",S.C.Key_UP[p]);
		V.Number(Player+"key down",S.C.Key_DOWN[p]);
		V.Number(Player+"key left",S.C.Key_LEFT[p]);
		V.Number(Player+"key right",S.C.Key_RIGHT[p]);
		V.Number(Player+"key bomb",S.C.Key_FIRE1[p]);
		V.Number(Player+"key detonator",S.C.Key_FIRE2[p]);
		V.Number(Player+"key fake bomb",S.C.Key_FIRE3[p]);
	}

	//To remove with DirectSound, DirectDraw, DirectInput and DirectPlay
	V.Section("DirectX");
	V.Flag("high quality sound",S.HISOUND);
	V.Flag("shared sound buffers",S.DUPSBUFF);
	V.Number("colour depth",S.Depth);
	V.Number("brightness",S.Brightness);
	V.Number("contrast",S.Contrast);
	V.Flag("page flip",S.USEFLIP);
	V.Flag("triple buffer",S.USETBUFFER);
	V.Flag("sprites in video memory",S.SPRVIDEO);
	V.Flag("directplay protocol",S.USEDPPROTO);
	V.Flag("search games in background",S.ASYNCENUM);
	V.Flag("search games again",S.ENUMEVERY);
	V.Number("time between searches",S.TEVERY);
	V.Number("connection speed",S.NET_TOUT);
	V.Number("type of server",S.SERVER_TYPE);
	V.Number("block size of sent files",S.FILE_BLOCK_SIZE);
	V.Flag("directinput",S.USEDINPUT);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		const std::string Player="player "+std::to_string(p+1)+" directinput ";
		V.Number(Player+"up",S.C.DIKey_UP[p]);
		V.Number(Player+"down",S.C.DIKey_DOWN[p]);
		V.Number(Player+"left",S.C.DIKey_LEFT[p]);
		V.Number(Player+"right",S.C.DIKey_RIGHT[p]);
		V.Number(Player+"bomb",S.C.DIKey_FIRE1[p]);
		V.Number(Player+"detonator",S.C.DIKey_FIRE2[p]);
		V.Number(Player+"fake bomb",S.C.DIKey_FIRE3[p]);
	}
}

static const char FORMAT_NAME[]="format";
static const char FORMAT[]="1"; //Another number is not read
static const char YES[]="yes";
static const char NO[]="no";

class SettingsWriter
{
public:
	std::string Text;

	void Section(const char* Title)
	{
		Text+=std::string("\n# ")+Title+"\n";
	}

	void String(const std::string& Name,std::string Value)
	{
		//The end of the line ends the value
		std::replace(Value.begin(),Value.end(),'\n',' ');
		std::replace(Value.begin(),Value.end(),'\r',' ');
		Text+=Name+" = "+Value+"\n";
	}

	void Number(const std::string& Name,int64_t Value)
	{
		String(Name,std::to_string(Value));
	}

	void Flag(const std::string& Name,int32_t Value)
	{
		String(Name,Value?YES:NO);
	}
};

static std::string Trim(const std::string& Text)
{
	const char BLANKS[]=" \t";
	const size_t First=Text.find_first_not_of(BLANKS);
	if(First==std::string::npos)
		return "";
	return Text.substr(First,Text.find_last_not_of(BLANKS)+1-First);
}

class SettingsReader
{
public:
	explicit SettingsReader(const std::string& Text)
	{
		for(size_t Start=0;Start<Text.size();)
		{
			const size_t End=std::min(Text.find('\n',Start),Text.size());
			AddLine(Text.substr(Start,End-Start));
			Start=End+1;
		}
	}

	bool IsFormatKnown(void) const
	{
		const auto Found=Values.find(FORMAT_NAME);
		return (Found!=Values.end())&&(Trim(Found->second)==FORMAT);
	}

	void Section(const char*)
	{
	}

	//shortcut: cuts a long text at a byte, which can break a UTF-8 letter. To do when the game holds UTF-8
	template<size_t Size>
	void String(const std::string& Name,char (&Value)[Size]) const
	{
		const auto Found=Values.find(Name);
		if(Found==Values.end())
			return;
		const std::string Kept=Found->second.substr(0,Size-1);
		memcpy(Value,Kept.c_str(),Kept.size()+1);
	}

	template<class Type>
	void Number(const std::string& Name,Type& Value) const
	{
		const auto Found=Values.find(Name);
		if(Found==Values.end())
			return;
		const std::string Digits=Trim(Found->second);
		char* End;
		const long long Read=strtoll(Digits.c_str(),&End,10); //Gives the nearest one if it is too big
		if(Digits.empty()||(*End!='\0'))
			return;
		using Limits=std::numeric_limits<Type>;
		Value=(Type)std::clamp<long long>(Read,Limits::min(),Limits::max());
	}

	void Flag(const std::string& Name,int32_t& Value) const
	{
		const auto Found=Values.find(Name);
		if(Found==Values.end())
			return;
		const std::string Word=Trim(Found->second);
		if((Word==YES)||(Word==NO))
			Value=(Word==YES);
	}

private:
	std::map<std::string,std::string> Values;

	void AddLine(std::string Line)
	{
		if(!Line.empty()&&(Line.back()=='\r'))
			Line.pop_back();
		const size_t Equal=Line.find('=');
		if((Equal==std::string::npos)||(Line[0]=='#'))
			return;
		//Spaces are part of a name, except the one after the sign
		std::string Value=Line.substr(Equal+1);
		if(!Value.empty()&&(Value[0]==' '))
			Value.erase(0,1);
		Values[Trim(Line.substr(0,Equal))]=Value;
	}
};

std::string SettingsToText(const struct SETTINGS& Settings)
{
	SettingsWriter Writer;
	Writer.Text="# Settings of Bomber\n";
	Writer.String(FORMAT_NAME,FORMAT);
	VisitSettings(Settings,Writer);
	return Writer.Text;
}

bool SettingsFromText(const std::string& Text,struct SETTINGS& Settings)
{
	if(Text.find('\0')!=std::string::npos)
		return false;
	SettingsReader Reader(Text);
	if(!Reader.IsFormatKnown())
		return false;
	VisitSettings(Settings,Reader);
	LimitSettings(&Settings);
	return true;
}
