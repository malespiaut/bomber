//Drives the loop of the real game, without window, sound or keyboard
#include "general.h"
#include "bomber.h"
#include "core/keyboard.h"
#include "core/match.h"
#include "clock.h"
#include "platform/window.h"
#include "maps.h"
#include "skins.h"
#include "picturedriver.h"
#include "check.h"
#include "driverparts.h"
#include <stdexcept>

extern struct SETTINGS Settings;
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern DWORD NetSendTime;
extern char szCurMap[BMAX_PATH];

static LONGLONG NowMs;

static struct ClockTime ReadScriptClock(void)
{
	const struct ClockTime Time={NowMs,1000};
	return Time;
}

//The game reads its files in the current folder
static void FindFiles(const std::string& Map)
{
	if(!DoesFileExist("bmap.txt"))
		throw std::runtime_error("the current folder does not hold the data of the game");
	EnumMaps("maps/");
	if(!Map.empty()&&!DoesMapExist(Map.c_str()))
		throw std::runtime_error("no map "+Map);
}

//Does what MainGame does before its loop
void StartMatch(const struct Match& M)
{
	InitChecks(0,NULL);
	FindFiles(M.Map);
	SetDefaultOptions(&Settings);
	Settings.ENABLESON=FALSE;
	strcpy(Settings.szSelMap,M.Map.c_str());
	SetOptions(M,Settings.GO);
	ReadClock=ReadScriptClock;
	Dice.State=M.Seed;
	NetSendTime=200;

	for(int p=0;p<M.NbPlayers;p++)
	{
		InitBomber(p);
		BCtrl[p].Control=CTRL_KB;
	}
	SetPlayers(M);

	strcpy(szCurMap,Settings.szSelMap);
	InitBlocs(Settings.GO.BLOC_COND);
	InitTimers();
	StartMatch(TheGame);
	ResetGame();
	PlaceAll(M);
}

void SetKey(int NumPlayer,Key K,KeyState State)
{
	const struct Controls& C=Settings.C;
	const BYTE* const KEYS[]={C.DIKey_UP,C.DIKey_DOWN,C.DIKey_LEFT,C.DIKey_RIGHT,C.DIKey_FIRE1,C.DIKey_FIRE2,C.DIKey_FIRE3};
	const WindowEventType Type=State==KeyState::Held?WindowEventType::KeyPressed:WindowEventType::KeyReleased;
	HandleWindowEvent({Type,"",PlaceOfDirectInput(KEYS[(int)K][GetBomber(NumPlayer).Keys])});
}

void RunFrame(int Ms)
{
	NowMs+=Ms;
	HandleWindowEvents();
	GameLoop();
}

//Does what MainGame does before its loop
void OpenScreen(const std::string& Skin)
{
	EnumSkins("skins/");
	if(!DoesSkinExist(Skin.c_str()))
		throw std::runtime_error("no skin "+Skin);
	strcpy(Settings.szSelSkin,Skin.c_str());
	InitFileSystem();
	InitDrawing();
	LoadSprites();
}
