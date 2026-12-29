//Drives the loop of the real game, without window, sound or keyboard
#include "general.h"
#include "bomber.h"
#include "core/random.h"
#include "clock.h"
#include "loadfile.h"
#include "maps.h"
#include "check.h"
#include "acceptdriver.h"
#include <dinput.h>
#include <charconv>
#include <stdexcept>

extern struct SETTINGS Settings;
extern struct Random Dice;
extern struct Bomber Bombers[MAX_PLAYERS];
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern struct Bomb Bombs[MAX_PLAYERS][TOT_BOMB];
extern struct Blast Blasts[MAX_PLAYERS][TOT_BLAST];
extern int NumPlayers;
extern DWORD RefreshRate,NetSendTime;
extern LPDIRECTINPUTDEVICE lpDIDevice;
extern char szCurMap[BMAX_PATH];
extern char szWorkingDirectory[MAX_PATH],szMapsDir[MAX_PATH];

static const int COLUMNS=20;
static const int ROWS=15;
static const int CELL_SIZE=32;

//In the order of BONUSES
static const int BONUS_TYPES[]={BN_BLAST,BN_SIMUL,BN_RAD,BN_CRT,BN_STD,BN_LNG,BN_RIG,BN_RET,
	BN_NUCL,BN_ALLEXPL,BN_TELEPORT,BN_MINE,BN_REVERSE};
static const int NB_BONUSES=sizeof(BONUS_TYPES)/sizeof(BONUS_TYPES[0]);
static_assert(NB_BONUSES==sizeof(BONUSES)/sizeof(BONUSES[0]),"one type for each bonus");

static LONGLONG NowMs;

static struct ClockTime ReadScriptClock(void)
{
	const struct ClockTime Time={NowMs,1000};
	return Time;
}

//Its keys are pressed by the scripts
class FakeKeyboard: public IDirectInputDeviceA
{
public:
	BYTE Keys[256];

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {return 0;}

	STDMETHODIMP GetDeviceState(DWORD Size,LPVOID pState)
	{
		memcpy(pState,Keys,Size);
		return DI_OK;
	}

	//Not used by the game loop
	STDMETHODIMP GetCapabilities(LPDIDEVCAPS) {return DI_OK;}
	STDMETHODIMP EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA,LPVOID,DWORD) {return DI_OK;}
	STDMETHODIMP GetProperty(REFGUID,LPDIPROPHEADER) {return DI_OK;}
	STDMETHODIMP SetProperty(REFGUID,LPCDIPROPHEADER) {return DI_OK;}
	STDMETHODIMP Acquire(void) {return DI_OK;}
	STDMETHODIMP Unacquire(void) {return DI_OK;}
	STDMETHODIMP GetDeviceData(DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD) {return DI_OK;}
	STDMETHODIMP SetDataFormat(LPCDIDATAFORMAT) {return DI_OK;}
	STDMETHODIMP SetEventNotification(HANDLE) {return DI_OK;}
	STDMETHODIMP SetCooperativeLevel(HWND,DWORD) {return DI_OK;}
	STDMETHODIMP GetObjectInfo(LPDIDEVICEOBJECTINSTANCEA,DWORD,DWORD) {return DI_OK;}
	STDMETHODIMP GetDeviceInfo(LPDIDEVICEINSTANCEA) {return DI_OK;}
	STDMETHODIMP RunControlPanel(HWND,DWORD) {return DI_OK;}
	STDMETHODIMP Initialize(HINSTANCE,DWORD,REFGUID) {return DI_OK;}
};

static FakeKeyboard FakeKeys;

static struct Tile& GetBloc(Cell C)
{
	if((C.first<1)||(C.first>COLUMNS)||(C.second<1)||(C.second>ROWS))
		throw std::runtime_error("the board has 20 columns and 15 rows");
	return Blocs[C.first-1][C.second-1];
}

static struct Bomber& GetBomber(int NumPlayer)
{
	if((NumPlayer<1)||(NumPlayer>NumPlayers))
		throw std::runtime_error("this match has "+std::to_string(NumPlayers)+" players");
	return Bombers[NumPlayer-1];
}

static BYTE TeamNumber(Team T)
{
	return T==Team::Red?RED_TEAM:T==Team::Blue?BLUE_TEAM:VOID_TEAM;
}

static BYTE BonusType(const std::string& Bonus)
{
	for(int b=0;b<NB_BONUSES;b++)
		if(Bonus==BONUSES[b])
			return BONUS_TYPES[b];
	return 0;
}

//The game reads its files in the current folder
static void FindFiles(const std::string& Map)
{
	if(_getcwd(szWorkingDirectory,MAX_PATH-10)==NULL)
		throw std::runtime_error("no current folder");
	strcat(szWorkingDirectory,"\\");
	sprintf(szMapsDir,"%sMaps\\",szWorkingDirectory);
	InitFileLoader(szWorkingDirectory,szWorkingDirectory);
	if(!DoesFileExist("BMap.txt"))
		throw std::runtime_error("the current folder does not hold the data of the game");
	EnumMaps(szMapsDir);
	if(!Map.empty()&&!DoesMapExist(Map.c_str()))
		throw std::runtime_error("no map "+Map);
}

static void SetRules(const struct Match& M)
{
	struct GameOptions& GO=Settings.GO;
	SetDefaultOptions(&Settings);
	Settings.ENABLESON=FALSE;
	strcpy(Settings.szSelMap,M.Map.c_str());
	if(!M.HasCrates)
		GO.BLOC_COND=0;
	GO.NBBOMB=M.NbBombs.value_or(GO.NBBOMB);
	GO.NBBLAST=M.Reach.value_or(GO.NBBLAST);
	GO.NBMINE=M.NbMines;
	GO.SDDEATH_TOUT=M.SuddenDeathMs;
	GO.CANREV=M.NormalFuseEndsReversed;
	GO.BOTLEVEL=M.BotLevel.value_or(GO.BOTLEVEL);
	GO.TEAMPLAY=!M.Teams.empty();
	const struct GameOptions Asked=GO;
	LimitGameOptions(&GO);
	if(memcmp(&Asked,&GO,sizeof(GO))!=0)
		throw std::runtime_error("the rules do not allow these numbers");
}

static void PlaceAll(const struct Match& M)
{
	for(const auto& [Where,What]: M.Board)
	{
		struct Tile& B=GetBloc(Where);
		B.Type=What.Thing==WALL?TILE_WALL:What.Thing==CRATE?TILE_CRATE:TILE_FLOOR;
		B.Bonus=BonusType(What.Bonus);
	}

	for(const auto& [Num,Where]: M.Starts)
	{
		if(GetBloc(Where).Type!=TILE_FLOOR)
			throw std::runtime_error("player "+std::to_string(Num)+" cannot start in a wall or crate");
		GetBomber(Num).X=float((Where.first-1)*CELL_SIZE+CELL_SIZE/2);
		GetBomber(Num).Y=float((Where.second-1)*CELL_SIZE+CELL_SIZE/2);
	}
}

//Does what MainGame does before its loop
void StartMatch(const struct Match& M)
{
	InitChecks(0,NULL);
	FindFiles(M.Map);
	SetRules(M);
	ReadClock=ReadScriptClock;
	Dice.State=M.Seed;
	lpDIDevice=&FakeKeys;
	RefreshRate=100;
	NetSendTime=200;

	NumPlayers=M.NbPlayers;
	for(int p=0;p<NumPlayers;p++)
	{
		InitBomber(p);
		Bombers[p].Etat=B_PLAYING;
		BCtrl[p].Control=CTRL_KB;
		if(M.BotLevel)
			Bombers[p].CmdCtrl=p+4; //After the keys of the four players
	}
	for(const auto& [Num,T]: M.Teams)
		GetBomber(Num).Team=TeamNumber(T);

	strcpy(szCurMap,Settings.szSelMap);
	InitBlocs(Settings.GO.BLOC_COND);
	InitTimers();
	ResetGame();
	PlaceAll(M);
}

void SetKey(int NumPlayer,Key K,KeyState State)
{
	const struct Controls& C=Settings.C;
	const BYTE* const KEYS[]={C.DIKey_UP,C.DIKey_DOWN,C.DIKey_LEFT,C.DIKey_RIGHT,C.DIKey_FIRE1,C.DIKey_FIRE2,C.DIKey_FIRE3};
	FakeKeys.Keys[KEYS[(int)K][GetBomber(NumPlayer).CmdCtrl]]=State==KeyState::Held?0x80:0;
}

void RunFrame(int Ms)
{
	NowMs+=Ms;
	GameLoop();
}

struct Player GetPlayer(int NumPlayer)
{
	const struct Bomber& B=GetBomber(NumPlayer);
	struct Player P;
	P.Column=(B.X+CELL_SIZE/2)/CELL_SIZE;
	P.Row=(B.Y+CELL_SIZE/2)/CELL_SIZE;
	P.IsAlive=B.Sens!=B_MORT;
	P.Kills=B.Frag;
	P.Suicides=B.AK;
	P.Points=BPOINTS(NumPlayer-1);
	return P;
}

int GetTeamPoints(Team T)
{
	return TPOINTS(TeamNumber(T));
}

int GetRound(void)
{
	return Bombers[0].Parties;
}

int CountCrates(void)
{
	int Nb=0;
	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			Nb+=Blocs[x][y].Type==TILE_CRATE;
	return Nb;
}

//A player does not see the bonus under a crate
std::vector<std::string> LookAt(Cell C)
{
	const struct Tile& B=GetBloc(C);
	std::vector<std::string> Things;
	if(B.Type==TILE_WALL)
		Things.push_back(WALL);
	if(B.Type==TILE_CRATE)
		Things.push_back(CRATE);
	for(int b=0;b<NB_BONUSES;b++)
		if((B.Type==TILE_FLOOR)&&(B.Bonus==BONUS_TYPES[b]))
			Things.push_back(std::string("the bonus ")+BONUSES[b]);

	for(int p=0;p<NumPlayers;p++)
	{
		for(int b=0;b<TOT_BOMB;b++)
			if((Bombs[p][b].Etat==B_PLAYING)&&(Bombs[p][b].X==C.first-1)&&(Bombs[p][b].Y==C.second-1))
				Things.push_back(Bombs[p][b].BSpr==BB_MINESPR?MINE:BOMB);
		for(int s=0;s<TOT_BLAST;s++)
			if((Blasts[p][s].Etat==B_PLAYING)&&(Blasts[p][s].X==C.first-1)&&(Blasts[p][s].Y==C.second-1))
				Things.push_back(BLAST);
	}
	return Things;
}

//The shortest text that gives the same float again
static std::string ExactText(float Value)
{
	char Text[32];
	return std::string(Text,std::to_chars(Text,Text+sizeof(Text),Value).ptr);
}

static std::string DescribeLook(const struct Bomber& B)
{
	const char* const DIRECTIONS[]={"?","left","right","up","down"};
	if(B.Sens==B_MORT)
		return "dead";
	return DIRECTIONS[B.Sens]+std::string(" ")+std::to_string(B.Sprite);
}

static std::string DescribeKit(const struct Bomber& B)
{
	std::string Kit="bombs "+std::to_string(B.NbBomb)+"/"+std::to_string(B.SimulBomb);
	Kit+=" reach "+std::to_string(B.Blast)+" mines "+std::to_string(B.NbMine);
	Kit+=B.BType==BB_LNG?" long":B.BType==BB_CRT?" short":"";
	Kit+=B.RetOpt?" remote":"";
	Kit+=B.RigOpt?" fake":"";
	Kit+=B.Reverse==-1?" reversed":"";
	return Kit;
}

static void AddThing(std::string* pText,const std::string& Thing)
{
	*pText+=(pText->empty()?"":", ")+Thing;
}

//The bonus under a crate is told too
static std::string DescribeBloc(const struct Tile& B)
{
	std::string Text=B.Type==TILE_WALL?"wall":B.Type==TILE_CRATE?"crate":"";
	for(int b=0;b<NB_BONUSES;b++)
		if(B.Bonus==BONUS_TYPES[b])
			AddThing(&Text,BONUSES[b]);
	return Text;
}

static std::string CellName(int X,int Y)
{
	return "cell "+std::to_string(X+1)+","+std::to_string(Y+1);
}

std::map<std::string,std::string> DescribeAll(void)
{
	std::map<std::string,std::string> All;
	All["round"]=std::to_string(GetRound());
	All["red points"]=std::to_string(GetTeamPoints(Team::Red));
	All["blue points"]=std::to_string(GetTeamPoints(Team::Blue));

	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			All[CellName(x,y)]=DescribeBloc(Blocs[x][y]);

	for(int p=0;p<NumPlayers;p++)
	{
		const std::string Num=std::to_string(p+1);
		const struct Player P=GetPlayer(p+1);
		All["p"+Num+" x"]=ExactText(Bombers[p].X);
		All["p"+Num+" y"]=ExactText(Bombers[p].Y);
		All["p"+Num+" look"]=DescribeLook(Bombers[p]);
		All["p"+Num+" kit"]=DescribeKit(Bombers[p]);
		All["p"+Num+" score"]=std::to_string(P.Points)+" points, "+std::to_string(P.Kills)+" kills, "+std::to_string(P.Suicides)+" suicides";

		for(const struct Bomb& B: Bombs[p])
			if(B.Etat==B_PLAYING)
				AddThing(&All[CellName(B.X,B.Y)],"bomb p"+Num+" "+std::to_string(B.NSpr)+" reach "+std::to_string(B.Blast));
		for(const struct Blast& B: Blasts[p])
			if(B.Etat==B_PLAYING)
				AddThing(&All[CellName(B.X,B.Y)],(B.Type==TILE_CRATE?"burning p":"blast p")+Num);
	}

	for(int x=0;x<COLUMNS;x++)
		for(int y=0;y<ROWS;y++)
			if(All[CellName(x,y)].empty())
				All[CellName(x,y)]="floor";
	return All;
}
