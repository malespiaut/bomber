//Drives the loop of the real game, without window, sound or keyboard
#include "general.h"
#include "bomber.h"
#include "core/match.h"
#include "clock.h"
#include "maps.h"
#include "skins.h"
#include "picturedriver.h"
#include "check.h"
#include "driverparts.h"
#include <dinput.h>
#include <stdexcept>

extern struct SETTINGS Settings;
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern DWORD NetSendTime;
extern LPDIRECTINPUTDEVICE lpDIDevice;
extern char szCurMap[BMAX_PATH];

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
	lpDIDevice=&FakeKeys;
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
	FakeKeys.Keys[KEYS[(int)K][GetBomber(NumPlayer).Keys]]=State==KeyState::Held?0x80:0;
}

void RunFrame(int Ms)
{
	NowMs+=Ms;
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
