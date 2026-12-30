#include "ui/optionsscreen.h" //Before the macros min and max of Windows
#include <windows.h> //Then: general.h leaves the hooks out
#include "general.h"
#include "bomber.h"
#include "core/bonus.h"
#include "core/match.h"
#include "core/scores.h"
#include "core/walk.h"
#include "clock.h"
#include "core/crates.h"
#include "core/keyboard.h"
#include "core/scorefile.h"
#include "debug.h"
#include "windowtext.h"
#include "maps.h"
#include "skins.h"
#include "configs.h"
#include "check.h"
#include "fakedplay.h"
#include "heardsound.h"
#include "platform/drawing.h"
#include "platform/language.h"
#include "platform/window.h"
#include "ui/matchview.h"
#include "ui/textline.h"
#include "platform/sound.h"
#include "ibomber.h"
#include "resource.h"
#include <fstream>
#include <iterator>
#include <string>

extern struct SETTINGS Settings;
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern struct TEXTMESSAGE txtMsg[TOT_TXTMSG];
extern const char* TeamName[NUM_TEAMS+1];
extern BOOL bReset,bConnected,bDedicated,bDemoMode,bPause,bQuit,bExit;
extern int NbSkins,NbMaps,NbConfigs;
extern class HeldKeys Keyboard;
extern HINSTANCE hInst;
extern BOOL bConsole;
extern HWND hWndCon;
extern LPDIRECTPLAY4A lpDP;
extern struct Controls TmpC;
extern int i;
extern char szCurMap[BMAX_PATH];
extern BOOL bChat;
extern char ChatText[BMAX_PATH];
extern const char* szScoreFile;
extern char szCmdLine[],szSessionName[BMAX_NAME];
extern DWORD SleepTime;
extern BOOL bLockedSessionName;
extern char Buff[BMAX_PATH],szCurConfig[BMAX_PATH];
extern int AffScoreX;

static char szTestDir[MAX_PATH];
static BOOL bRefuseWindows=TRUE;
static int NbRefused;

//Message boxes fail at once instead of waiting for the user
static LRESULT CALLBACK RefuseWindows(int Code,WPARAM wParam,LPARAM lParam)
{
	if((Code==HCBT_CREATEWND)&&bRefuseWindows)
	{
		NbRefused++;
		return 1;
	}
	return CallNextHookEx(NULL,Code,wParam,lParam);
}

//A local game of two players, far from each other on an empty map
static void Setup(void)
{
	char szFolder[MAX_PATH];
	CHECK((_getcwd(szFolder,MAX_PATH)!=NULL)&&(strcmp(szFolder,szTestDir)==0)); //The game never changes it
	bRefuseWindows=TRUE;
	SetDefaultOptions(&Settings);
	Settings.ENABLESON=FALSE;
	szCurConfig[0]='\0';
	bConnected=bDedicated=bDemoMode=bPause=bExit=FALSE;
	CloseDrawing();
	memset(Bombs,0,sizeof(Bombs));
	memset(Blasts,0,sizeof(Blasts));
	memset(NumBombs,0,sizeof(NumBombs));
	memset(NumBlasts,0,sizeof(NumBlasts));
	memset(Blocs,0,sizeof(Blocs));
	TheGame.Scores.clear();
	memset(txtMsg,0,sizeof(txtMsg));
	Keyboard.ReleaseAll();
	for(int x=0;x<20;x++)
		for(int y=0;y<15;y++)
			Blocs[x][y].Type=TILE_FLOOR;
	TheGame.Now=TickCount();
	TheGame.StepSeconds=0.01f;
	NumPlayers=2;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		InitBomber(p);
		Bombers[p].InGame=TRUE;
		Bombers[p].Team=VOID_TEAM;
		BCtrl[p].Control=CTRL_KB;
	}
}

static void MoveTo(int Num,int x,int y)
{
	Bombers[Num].X=float(x*32+16);
	Bombers[Num].Y=float(y*32+16);
}

//Eight players have left. Number 2 has the lowest score, all are below 20 victims
static void FillScores(void)
{
	TheGame.Scores.resize(MAX_SCORES);
	for(int s=0;s<MAX_SCORES;s++)
	{
		TheGame.Scores[s]={};
		sprintf(TheGame.Scores[s].Name,"left%d",s);
		TheGame.Scores[s].Kills=s==2?1:5+s;
	}
	Bombers[0].Kills=20;
}

static void TestFullScores(void)
{
	FillScores();
	const std::vector<struct SavedScore>& Scores=TheGame.Scores;
	KeepLeaver(TheGame,0,TeamName,GetRules());
	CHECK((strcmp(Scores[2].Name,Bombers[0].Name)==0)&&(Scores[2].Kills==20));
	CHECK(strcmp(Scores[7].Name,"left7")==0);

	FillScores();
	Settings.GO.TEAMPLAY=TRUE;
	Bombers[0].Team=RED_TEAM;
	KeepScore(TheGame,CurrentScores(TheGame,TeamName,GetRules())[1],GetRules());
	CHECK((strcmp(Scores[2].Name,LSZ_REDTEAM)==0)&&(Scores[2].Kills==20));
	CHECK(strcmp(Scores[7].Name,"left7")==0);
}

static void SetLongNames(void)
{
	NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		memset(Bombers[p].Name,'a'+p,BMAX_NAME-1);
		Bombers[p].Name[BMAX_NAME-1]='\0';
	}
}

static const uint32_t BLACK=0;

static void OpenWithFont(void)
{
	CHECK(OpenDrawing()&&LoadFont(DATA_FOLDER "LiberationSans-Bold.ttf"));
}

static void Erase(void)
{
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,BLACK);
}

static uint32_t ColorAt(int X,int Y)
{
	return GetPicture()[Y*PICTURE_WIDTH+X]&0xffffff;
}

static int PanelWidth(void)
{
	return MeasurePanel(CurrentScores(TheGame,TeamName,GetRules()),GetRules()).Width;
}

static void TestScorePanel(void)
{
	const uint32_t BLUE=0x800000;
	OpenWithFont();
	NumPlayers=1;
	const int USUAL_WIDTH=PanelWidth();
	SetLongNames();
	const int XperScore=PanelWidth();
	Erase();
	Keyboard.Press(PLACE_TAB);
	do
		GereAffScore();
	while(AffScoreX<XperScore);
	CHECK(XperScore>USUAL_WIDTH);
	CHECK((ColorAt(XperScore-2,240)==BLUE)&&(ColorAt(XperScore-1,240)==0));

	Keyboard.ReleaseAll();
	GereAffScore(); //It stays one frame more
	while(AffScoreX>0)
		GereAffScore();
	Erase();
	GereAffScore();
	CHECK(ColorAt(1,240)==0);
}

static void TestFinalScores(void)
{
	//Stored after the buffer that was too small
	const HINSTANCE hOldInst=hInst;
	Settings.SAVESCORES=FALSE;
	FillScores();
	ShowScores();
	CHECK(hInst==hOldInst);
	hInst=hOldInst;
}

//Only for Wine or Windows: presses a real key
static void HoldReturn(BOOL bHold)
{
	keybd_event(VK_RETURN,0x1c,bHold?0:KEYEVENTF_KEYUP,0);
	CHECK(((GetAsyncKeyState(VK_RETURN)&0x8000)!=0)==(bHold!=0));
}

static void TestReturnHeld(void)
{
	HoldReturn(TRUE);
	Bombers[0].BombsLeft=2;
	MoveTo(0,1,1);
	PlaceBomb(TheGame,0,BOMB_NORMAL);
	MoveTo(0,2,1);
	PlaceBomb(TheGame,0,BOMB_NORMAL);
	CHECK((Bombs[0][0].X==1)&&(Bombs[0][1].X==2)&&(NumBombs[0]==2));

	//These bonuses are for another player
	MoveTo(0,5,5);
	for(int t=0;t<50;t++)
	{
		Blocs[5][5].Bonus=t%2?BONUS_LONG_FUSE:BONUS_REVERSED_KEYS;
		WalkPlayer(TheGame,0,0,0,GetRules());
	}
	CHECK((Bombers[0].FuseType==BOMB_NORMAL)&&(Bombers[0].Steering==1));
	CHECK((Bombers[1].FuseType==BOMB_LONG)&&(Bombers[1].Steering==-1));
	HoldReturn(FALSE);
}

static void TestTooManyBombs(void)
{
	static struct Bomb Before[MAX_PLAYERS][MAX_BOMBS];
	for(int b=0;b<MAX_BOMBS;b++)
		Bombs[0][b].InUse=TRUE;
	memcpy(Before,Bombs,sizeof(Bombs));
	Bombers[0].BombsLeft=1;
	MoveTo(0,1,1);
	PlaceBomb(TheGame,0,BOMB_NORMAL);
	CHECK(memcmp(Before,Bombs,sizeof(Bombs))==0);
	CHECK((Bombers[0].BombsLeft==1)&&!Blocs[1][1].Blocked);
}

static void TestNoBonusWeight(void)
{
	memset(Settings.GO.BonusRepart,0,sizeof(Settings.GO.BonusRepart));
	CHECK(ChooseBonus(Dice,Settings.GO.BonusRepart)==0);
}

static void TestClock(void)
{
	const LONGLONG F=10000000;
	const LONGLONG Wrap=(LONGLONG)1<<32;
	CHECK(CounterToMs(5*F,F)==5000);
	CHECK(CounterToMs(Wrap+F,F)-CounterToMs(Wrap-F,F)==2000);

	//After 2^32 ms, the differences are still right
	CHECK(CounterToMs(Wrap*10000+F,F)-CounterToMs(Wrap*10000-F,F)==2000);

	const LONGLONG Fast=3000000000LL;
	const LONGLONG Late=(LONGLONG)1<<62;
	CHECK(CounterToMs(Late+Fast,Fast)-CounterToMs(Late,Fast)==1000);
}

static LONGLONG NowMs;

static struct ClockTime ReadTestClock(void)
{
	const struct ClockTime Time={NowMs,1000};
	return Time;
}

static void TestRandAsWindows(void)
{
	const unsigned int SEEDS[]={0,1,42,0x7fffffff,0x80000000,0xffffffff};
	for(int s=0;s<6;s++)
	{
		int NbWrong=0;
		srand(SEEDS[s]);
		Dice.State=SEEDS[s];
		for(int d=0;d<100000;d++)
			NbWrong+=(NextRandom(Dice)!=rand());
		CHECK(NbWrong==0);
	}
}

//One minute between four bots. Returns what happened in each frame
static std::vector<DWORD> PlayMatch(unsigned int Seed)
{
	const int FRAME=20;
	std::vector<DWORD> Trace;
	NowMs=5000;
	Dice.State=Seed;
	bDedicated=TRUE; //Reads no keyboard
	memset(Bombers,0,sizeof(Bombers));
	StartMatch(TheGame);
	NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		InitBomber(p);
		Bombers[p].Keys=p+4;
		Bombers[p].InGame=TRUE;
		BCtrl[p].Control=CTRL_KB;
	}
	Settings.GO.BOTLEVEL=2; //They hesitate, by chance
	InitTimers();
	ResetAll();
	for(int f=0;f<60000/FRAME;f++)
	{
		NowMs+=FRAME;
		GameLoop();
		Trace.push_back(MemoryCRC((BYTE*)Bombers,sizeof(Bombers))^MemoryCRC((BYTE*)Blocs,sizeof(Blocs)));
	}
	return Trace;
}

static void TestSameMatchTwice(void)
{
	struct ClockTime (*const RealClock)(void)=ReadClock;
	ReadClock=ReadTestClock;
	const std::vector<DWORD> First=PlayMatch(7);
	CHECK(Bombers[0].Rounds>1); //The bots fight, and new boards are part of it
	CHECK(PlayMatch(7)==First);
	CHECK(PlayMatch(8)!=First);
	ReadClock=RealClock;
	ResetGame();
}

static void RemoveFolders(void)
{
	_rmdir((Folders.Data+"skins").c_str());
	_rmdir((Folders.Data+"maps").c_str());
	_rmdir((Folders.Saves+"configs").c_str());
}

//The board of the first match, for a game started at that time
static std::string FirstBoard(LONGLONG StartMs)
{
	NowMs=StartMs;
	CHECK(InitStartup("-CFG\"none\""));
	remove((Folders.Saves+"settings.txt").c_str());
	remove((Folders.Saves+"Bomber.dat").c_str());
	RemoveFolders();
	InitFolders(FolderOf(std::string(szTestDir)+"\\"),"");
	InitBlocs(Settings.GO.BLOC_COND);
	return std::string((char*)Blocs,sizeof(Blocs));
}

static void TestBoardsDiffer(void)
{
	struct ClockTime (*const RealClock)(void)=ReadClock;
	ReadClock=ReadTestClock;
	const std::string Board=FirstBoard(5000);
	CHECK(FirstBoard(5001)!=Board);
	CHECK(FirstBoard(5000)==Board);
	ReadClock=RealClock;
}

static void WriteFile(const char* szFile,const std::string& Data)
{
	FILE* F=fopen(szFile,"wb");
	fwrite(Data.data(),1,Data.size(),F);
	fclose(F);
}

static std::string ReadWholeFile(const char* szFile)
{
	std::ifstream F(szFile,std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(F),std::istreambuf_iterator<char>());
}

static void MakeMap(const char* szName,const std::string& Data)
{
	const std::string Dir=std::string("Maps\\")+szName;
	_mkdir(Dir.c_str());
	WriteFile((Dir+"\\BMap.txt").c_str(),Data);
}

static void RemoveMap(const char* szName)
{
	const std::string Dir=std::string("Maps\\")+szName;
	remove((Dir+"\\BMap.txt").c_str());
	_rmdir(Dir.c_str());
}

static void TestMapWithoutFile(void)
{
	_mkdir("Maps\\aaa");
	_mkdir("Maps\\bbc");
	MakeMap("bbb","");
	MakeMap("ccc","");
	CHECK(EnumMaps("maps/")==2);
	CHECK(DoesMapExist("bbb")&&DoesMapExist("ccc"));
	RemoveMap("bbb");
	RemoveMap("ccc");
	CHECK(EnumMaps("maps/")==0);
	RemoveMap("aaa");
	RemoveMap("bbc");
	CHECK(EnumMaps("maps/")==0);
}

static BOOL IsLoaded(const char* szCfg,struct SETTINGS* pSettings)
{
	return LoadConfigFile(szCfg,pSettings)==ConfigState::Good;
}

//Not the working folder: the game looks for nothing there
static void TestLongFolder(void)
{
	const std::string Folder=std::string(szTestDir)+"\\"+std::string(200-strlen(szTestDir),'l')+"\\";
	const std::string Map=Folder+"Maps\\m",Skin=Folder+"Skins\\s";
	_mkdir(Folder.c_str());
	InitFolders(FolderOf(Folder),"");
	_mkdir(Map.c_str());
	WriteFile((Map+"\\BMap.txt").c_str(),std::string(20*15,'x'));
	_mkdir(Skin.c_str());
	WriteFile((Skin+"\\a.wav").c_str(),"");
	WriteFile((Folder+"b.wav").c_str(),"");
	WriteFile((Folder+"Configs\\c.txt").c_str(),"");

	EnumAll();
	CHECK((NbSkins==1)&&(NbMaps==1)&&(NbConfigs==1));
	strcpy(Settings.szSelSkin,"s");
	InitFileSystem();
	CHECK(strcmp(Settings.szSelSkin,"s")==0);
	CHECK(!FindSkinFile(Folders,"a.wav").empty()&&!FindSkinFile(Folders,"b.wav").empty());
	LoadMapFile("m");
	CHECK((Blocs[0][0].Type==TILE_WALL)&&!txtMsg[0].Valide);

	Settings.MAPDELAY=42;
	SaveConfigFile("",&Settings);
	Settings.MAPDELAY=0;
	CHECK(IsLoaded("",&Settings)&&(Settings.MAPDELAY==42));
	FillScores();
	ShowScores();
	CHECK(ReadWholeFile((Folders.Saves+szScoreFile).c_str()).size()>0);
	CHECK(!DoesFileExist("settings.txt")&&!DoesFileExist(szScoreFile));

	remove((Map+"\\BMap.txt").c_str());
	_rmdir(Map.c_str());
	remove((Skin+"\\a.wav").c_str());
	_rmdir(Skin.c_str());
	for(const char* szFile: {"b.wav","Configs\\c.txt","settings.txt","Bomber.dat",szScoreFile})
		remove((Folder+szFile).c_str());
	RemoveFolders();
	InitFolders(FolderOf(std::string(szTestDir)+"\\"),"");
	CHECK(_rmdir(Folder.c_str())==0);
}

//A missing folder refuses files as a read-only one does
static void TestReadOnlyGame(void)
{
	const std::string User=FolderOf(std::string(szTestDir)+"\\user\\Bomber\\");
	InitFolders("missing/",User);
	Settings.MAPDELAY=42;
	strcpy(szCurConfig,"mine");
	SaveConfigFile("mine",&Settings);
	FillScores();
	ShowScores();
	for(const char* szFile: {"settings.txt","configs/mine.txt","Bomber.dat",szScoreFile})
		CHECK(DoesFileExist(User+szFile));

	EnumAll();
	CHECK((NbConfigs==1)&&IsLoaded("mine",&Settings)&&(Settings.MAPDELAY==42));
	for(const char* szFile: {"settings.txt","configs/mine.txt","Bomber.dat",szScoreFile})
		remove((User+szFile).c_str());
	RemoveFolders();
	CHECK((_rmdir("user\\Bomber")==0)&&(_rmdir("user")==0));
	InitFolders(FolderOf(std::string(szTestDir)+"\\"),"");
}

static void TestLongNames(void)
{
	const std::string Map(BMAX_PATH-14,'m'); //"Maps\\...\\BMap.txt" has one character too many
	const std::string Skin="Skins\\"+std::string(BMAX_PATH-10,'s');
	const std::string Config="Configs\\"+std::string(BMAX_PATH-4,'c')+".txt";
	_mkdir((std::string("Maps\\")+Map).c_str());
	WriteFile((std::string("Maps\\")+Map+"\\BMap.txt").c_str(),"");
	_mkdir(Skin.c_str());
	WriteFile(Config.c_str(),"");
	MakeMap("ok","");
	_mkdir("Skins\\ok");
	WriteFile("Configs\\ok.txt","");

	EnumAll();
	CHECK((NbMaps==1)&&DoesMapExist("ok"));
	CHECK((NbSkins==1)&&DoesSkinExist("ok"));
	CHECK((NbConfigs==1)&&DoesConfigExist("ok.txt"));

	//The name of a map can also come from a settings file
	LoadMapFile(std::string(BMAX_PATH-1,'m').c_str());
	CHECK(strlen(txtMsg[0].Text)==BMAX_PATH-1);
	CHECK(strlen(Buff)<BMAX_PATH);

	RemoveMap(Map.c_str());
	RemoveMap("ok");
	_rmdir(Skin.c_str());
	_rmdir("Skins\\ok");
	remove(Config.c_str());
	remove("Configs\\ok.txt");
	EnumAll();
	CHECK((NbMaps==0)&&(NbSkins==0)&&(NbConfigs==0));
}

typedef void (*DialogStep)(HWND);
static DialogStep pNextStep;
static UINT_PTR idStepTimer;

//Acts as the user, once the dialog waits for him
static VOID CALLBACK UseDialog(HWND,UINT,UINT_PTR idTimer,DWORD)
{
	HWND hDlg=NULL;
	DWORD dwOwner=0;
	do
	{
		hDlg=FindWindowEx(NULL,hDlg,"#32770",NULL);
		GetWindowThreadProcessId(hDlg,&dwOwner);
	}
	while((hDlg!=NULL)&&(dwOwner!=GetCurrentProcessId())); //Another program may show a dialog too
	if((hDlg==NULL)||!IsWindowVisible(hDlg))
		return;
	KillTimer(NULL,idTimer);
	pNextStep(hDlg);
}

static void NextStep(DialogStep Step,int Delay)
{
	pNextStep=Step;
	idStepTimer=SetTimer(NULL,0,Delay,UseDialog);
}

//Opens a dialog of the game, and lets Step use it
static int RunDialog(int IdDialog,DLGPROC pDlgProc,DialogStep Step)
{
	bRefuseWindows=FALSE;
	NextStep(Step,20);
	int Result=OpenDialog(IdDialog,NULL,pDlgProc);
	KillTimer(NULL,idStepTimer);
	bRefuseWindows=TRUE;
	return Result;
}

static void Click(HWND hDlg,int IdButton)
{
	SendMessage(hDlg,WM_COMMAND,IdButton,(LPARAM)GetDlgItem(hDlg,IdButton));
}

static void Cancel(HWND hDlg)
{
	Click(hDlg,IDCANCEL);
}

static void TypeLongName(HWND hDlg)
{
	HWND hEdit=GetDlgItem(hDlg,IDC_CFGNAME);
	SetWindowText(hEdit,"");
	for(int c=0;c<2*BMAX_PATH;c++)
		SendMessage(hEdit,WM_CHAR,'n',0);
	Click(hDlg,IDOK);
}

static void TestLongConfigName(void)
{
	CHECK(RunDialog(IDD_CFGNAME,(DLGPROC)DlgProcCfgName,TypeLongName)==TRUE);
	CHECK(strlen(szCurConfig)==BMAX_PATH-5);
	EnumAll();
	CHECK(NbConfigs==1);
	CHECK(remove((std::string("Configs\\")+szCurConfig+".txt").c_str())==0);
}

static void TypeForeignName(HWND hDlg)
{
	HWND hEdit=GetDlgItem(hDlg,IDC_SESSIONNAME);
	SetText(hEdit,"");
	for(const wchar_t c: std::wstring(L"\u00e9\u0142\u65e5\u20ac"))
		SendMessageW(hEdit,WM_CHAR,c,0);
	Click(hDlg,IDOK);
}

static void TestLettersOfDialogs(void)
{
	RunDialog(IDD_NAMESESSION,(DLGPROC)DlgProcNameSession,TypeForeignName);
	CHECK(strcmp(szSessionName,"éł日€")==0);
	strcpy(szSessionName,"Session");
}

static void PickDefaultConfig(HWND hDlg)
{
	SendDlgItemMessage(hDlg,IDC_CFGLIST,LB_SETCURSEL,0,0);
	Click(hDlg,IDOK);
}

//The settings of a player who changed one name and one message
static void TestLanguage(void)
{
	strcpy(Settings.Nom[1],"Paul");
	strcpy(Settings.TM.F2TxtMsg,"Bravo");
	strcpy(Settings.szLanguage,"en");
	UseLanguage();
	CHECK((strcmp(LSZ_PAUSE,"PAUSED")==0)&&(strcmp(TeamName[RED_TEAM],"Red Team")==0));
	CHECK((strcmp(Settings.Nom[0],"Player 1")==0)&&(strcmp(Settings.Nom[1],"Paul")==0));
	CHECK((strcmp(Settings.TM.F1TxtMsg,"No F1 Message")==0)&&(strcmp(Settings.TM.F2TxtMsg,"Bravo")==0));
	RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,PickDefaultConfig); //"system"
	CHECK((strcmp(LSZ_PAUSE,"PAUSED")!=0)==(SystemLanguage()=="fr"));

	strcpy(Settings.szLanguage,"fr");
	UseLanguage();
	CHECK((strcmp(LSZ_PAUSE,"PAUSE")==0)&&(strcmp(TeamName[RED_TEAM],"Equipe Rouge")==0));
	CHECK((strcmp(Settings.Nom[0],"Joueur 1")==0)&&(strcmp(Settings.TM.F8TxtMsg,"Pas de Message F8")==0));
}

static void PickSkin(HWND hDlg)
{
	SendDlgItemMessage(hDlg,IDC_SKINLIST,LB_SETCURSEL,1,0);
	Click(hDlg,IDOK);
}

//The name of a file can have any letter
static void TestForeignSkin(void)
{
	CHECK(_wmkdir(L"Skins\\\u00e9\u0142\u65e5")==0);
	EnumAll();
	RunDialog(IDD_SKINS,(DLGPROC)DlgProcSkins,PickSkin);
	CHECK(strcmp(Settings.szSelSkin,"éł日")==0);
	CHECK(_wrmdir(L"Skins\\\u00e9\u0142\u65e5")==0);
	EnumAll();
	Settings.szSelSkin[0]='\0';
	InitFileSystem();
}

static void PushKey(SDL_Scancode Place,const char* szLetter)
{
	SDL_Event E={};
	E.type=SDL_EVENT_KEY_DOWN;
	E.key.scancode=Place;
	CHECK(SDL_PushEvent(&E));
	E={};
	E.type=SDL_EVENT_TEXT_INPUT;
	E.text.text=szLetter;
	CHECK(SDL_PushEvent(&E));
}

//All keys can come in one frame. "&" is on the key 1 of a French keyboard
static void TestChatKey(void)
{
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	for(const char* szFirst: {"1","&"})
	{
		bConnected=TRUE;
		PushKey(SDL_SCANCODE_1,szFirst);
		PushKey(SDL_SCANCODE_H,"h");
		PushKey(SDL_SCANCODE_1,"1");
		HandleWindowEvents();
		CHECK(bChat&&(strcmp(ChatText,"h1")==0));
		bChat=FALSE;

		//Only a player of a network game chats, and not in a pause
		PushKey(SDL_SCANCODE_3,"3");
		HandleWindowEvents();
		CHECK(!bChat);
		bPause=TRUE;
		PushKey(SDL_SCANCODE_1,szFirst);
		HandleWindowEvents();
		CHECK(!bChat);
		bPause=bConnected=FALSE;
		PushKey(SDL_SCANCODE_1,szFirst);
		HandleWindowEvents();
		CHECK(!bChat);
	}
	CloseGameWindow();
	SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

//Again and again: what comes before the window is ready is forgotten
static Uint32 SDLCALL PushAgain(void* pEvent,SDL_TimerID,Uint32 Ms)
{
	SDL_PushEvent((SDL_Event*)pEvent);
	return Ms;
}

static int PlayersAfter(SDL_Event E)
{
	const SDL_TimerID Timer=SDL_AddTimer(50,PushAgain,&E);
	const int Result=InitLocalSession();
	SDL_RemoveTimer(Timer);
	return Result;
}

static void TestLocalPlayers(void)
{
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	const char* const FILES[]={"LiberationSans-Bold.ttf","sprites.bmp"};
	for(const char* szFile: FILES)
		WriteFile(szFile,ReadWholeFile((std::string(DATA_FOLDER)+szFile).c_str()));
	SDL_Event Close={},Escape={},Play={};
	Close.type=SDL_EVENT_WINDOW_CLOSE_REQUESTED;
	Escape.type=SDL_EVENT_KEY_DOWN;
	Escape.key.scancode=SDL_SCANCODE_ESCAPE;
	Play.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
	Play.button.button=SDL_BUTTON_LEFT;
	Play.button.clicks=1;
	Play.button.x=100; //On the button that starts the game
	Play.button.y=410;

	strcpy(Settings.Nom[0],"Same");
	strcpy(Settings.Nom[1],"Same");
	Settings.IsIA[1]=TRUE;
	Settings.GO.TEAM1=RED_TEAM;
	Settings.GO.TEAM3=BLUE_TEAM;
	Settings.DBGMODE=TRUE;
	CHECK(PlayersAfter(Close)==-1);
	CHECK(PlayersAfter(Escape)==0);
	CHECK((GetPicture()[PICTURE_WIDTH*PICTURE_HEIGHT-1]&0xffffff)!=0); //The walls around the menu are drawn
	CHECK((strcmp(Settings.Nom[0],"Same")==0)&&Settings.IsIA[1]&&(Settings.GO.TEAM3==BLUE_TEAM));

	const int Keys=Bombers[1].Keys;
	CHECK((PlayersAfter(Play)==1)&&(NumPlayers==2));
	CHECK((strcmp(Bombers[0].Name,"Same")==0)&&(Bombers[0].Team==RED_TEAM));
	CHECK((std::string(Bombers[1].Name)==std::string("Same")+LSZ_DP_IA)&&(Bombers[1].Keys==Keys+4));
	CHECK((Bombers[2].Team==VOID_TEAM)&&Settings.GO.TEAMPLAY);
	CHECK(strcmp(Settings.Nom[1],"Same")==0);

	CloseGameWindow();
	CloseDrawing();
	for(const char* szFile: FILES)
		remove(szFile);
	SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static void PressKey(int Place)
{
	HandleWindowEvent({WindowEventType::KeyPressed,"",Place});
}

static void ReleaseKey(int Place)
{
	HandleWindowEvent({WindowEventType::KeyReleased,"",Place});
}

static const int CONTROL=FindKey("Left Ctrl"),E_KEY=FindKey("E"); //Bomb and up of the first player

//What is typed does not move the players, and what is still down afterwards does nothing
static void TestKeysInChat(void)
{
	bConnected=TRUE;
	PressKey(E_KEY);
	PressKey(CONTROL);
	CHECK(GetHeldKeys(0).Up&&GetHeldKeys(0).Bomb);
	HandleWindowEvent({WindowEventType::NumberKey,"",1});
	CHECK(bChat&&!GetHeldKeys(0).Up&&!GetHeldKeys(0).Bomb);
	PressKey(9); //F
	PressKey(PLACE_PAUSE);
	PressKey(PLACE_MENU);
	CHECK(!GetHeldKeys(0).Right&&!bPause&&!bReset);

	PressKey(PLACE_RETURN);
	HandleWindowEvent({WindowEventType::EnterKey,""});
	CHECK(!bChat&&!GetHeldKeys(0).Up&&!GetHeldKeys(0).Bomb&&!GetHeldKeys(0).Right);
	ReleaseKey(E_KEY);
	PressKey(E_KEY);
	CHECK(GetHeldKeys(0).Up);

	//With Ctrl, the key 1 has no letter: the next one is of the text
	HandleWindowEvent({WindowEventType::NumberKey,"",1});
	PressKey(E_KEY);
	HandleWindowEvent({WindowEventType::Letters,"e"});
	CHECK(strcmp(ChatText,"e")==0);
	ChatText[0]='\0';
	bChat=bConnected=FALSE;
}

static void TestHotkeys(void)
{
	PressKey(PLACE_PAUSE);
	CHECK(bPause);
	PressKey(PLACE_PAUSE);
	CHECK(!bPause);

	const int32_t bWindow=Settings.DBGMODE;
	PressKey(PLACE_RETURN);
	CHECK(Settings.DBGMODE==bWindow);
	PressKey(PLACE_LEFT_ALT);
	PressKey(PLACE_RETURN);
	CHECK(Settings.DBGMODE==!bWindow);

	bReset=FALSE;
	PressKey(PLACE_MENU);
	CHECK(bReset);
	bReset=FALSE;
	bQuit=FALSE;
	PressKey(PLACE_ESCAPE);
	CHECK(bQuit);
	bQuit=FALSE;
}

//Four players at one keyboard
static void TestKeysOfAll(void)
{
	const uint8_t (&PLACES)[MAX_PLAYERS][NUM_ACTIONS]=Settings.C.Keys;
	for(const auto& Of: PLACES)
	{
		for(const int Place: Of)
		{
			PressKey(Place);
		}
	}
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		const struct Actions All=GetHeldKeys(p);
		CHECK(All.Up&&All.Down&&All.Left&&All.Right&&All.Bomb&&All.Detonator&&All.Fake);
		ReleaseKey(PLACES[p][0]);
		HandleWindowEvents(); //The next frame
		CHECK(!GetHeldKeys(p).Up&&GetHeldKeys(p).Down);
	}
	Settings.DBGMODE=TRUE;
	HandleWindowEvent({WindowEventType::FocusLost,""});
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		const struct Actions None=GetHeldKeys(p);
		CHECK(!None.Down&&!None.Left&&!None.Right&&!None.Bomb&&!None.Detonator&&!None.Fake);
	}
}

static void TestTypedLetters(void)
{
	bConnected=TRUE;
	HandleWindowEvent({WindowEventType::NumberKey,"",1});
	bConnected=FALSE;
	for(const char* szTyped: {"1","x","é","€","日"}) //"1" opened the chat
		HandleWindowEvent({WindowEventType::Letters,szTyped});
	HandleWindowEvent({WindowEventType::EraseKey,""});
	HandleWindowEvent({WindowEventType::Letters,"😀!"});
	CHECK(strcmp(ChatText,"xé€😀!")==0);
	HandleWindowEvent({WindowEventType::EnterKey,""});
	CHECK(!bChat&&(ChatText[0]=='\0'));
	HandleWindowEvent({WindowEventType::Letters,"x"});
	CHECK(ChatText[0]=='\0');
	ChatText[0]='\0';
	bChat=FALSE;
}

//In a window the match goes on behind another program
static void TestLeavesWindow(void)
{
	bQuit=FALSE;
	Settings.DBGMODE=TRUE;
	HandleWindowEvent({WindowEventType::FocusLost,""});
	CHECK(!bPause);
	HandleWindowEvent({WindowEventType::Minimised,""});
	CHECK(bPause);
	ResetPause();
	Settings.DBGMODE=FALSE;
	HandleWindowEvent({WindowEventType::FocusLost,""});
	CHECK(bPause);

	HandleWindowEvent({WindowEventType::KeyReleased,""});
	CHECK(!bQuit);
	bDemoMode=TRUE;
	HandleWindowEvent({WindowEventType::KeyReleased,""});
	CHECK(bQuit);
	bQuit=FALSE;
	CHECK(!bExit); //Only back to the menu
	HandleWindowEvent({WindowEventType::Closed,""});
	CHECK(bQuit&&bExit);
	bQuit=FALSE;
}

static void TestDirectPlayLetters(void)
{
	CHECK(ToAnsi("Émilie …")=="\xC9milie \x85");
	CHECK(FromAnsi("\xC9milie \x85")=="Émilie …");
	CHECK(ToAnsi("日")=="?");
	CHECK(FromAnsi(NULL).empty()&&ToAnsi("").empty());
	CHECK(FromWide(ToWide("\xe9 x").c_str())=="\xEF\xBF\xBD x"); //Not UTF-8
}

static void TestDedicatedVSync(void)
{
	bDedicated=Settings.VSYNC=TRUE;
	GereDT(TRUE);
	GereDT(FALSE);
	CHECK(TheGame.StepSeconds>0);
}

static void TestCommandLine(void)
{
	char szCfg[BMAX_PATH];

	strcpy(szCmdLine,"-SNAME\"My game\" -S12 -CFG\"mine\"");
	ReadSessionOptions();
	CHECK((strcmp(szSessionName,"My game")==0)&&bLockedSessionName);
	CHECK(SleepTime==12);
	GetCmdLineConfig(szCfg);
	CHECK(strcmp(szCfg,"mine")==0);

	sprintf(szCmdLine,"-SNAME\"%s\"",std::string(60,'n').c_str());
	ReadSessionOptions();
	CHECK(strlen(szSessionName)==BMAX_NAME-1);

	strcpy(szCmdLine,(std::string("-CFG\"")+std::string(200,'c')+"\"").c_str());
	GetCmdLineConfig(szCfg);
	CHECK(strlen(szCfg)<BMAX_PATH);

	strcpy(szCmdLine,"-SNAME\"open -CFG\"");
	ReadSessionOptions();
	CHECK(bLockedSessionName);
	strcpy(szCmdLine,"-DEDICATED");
	ReadSessionOptions();
	CHECK(!bLockedSessionName);
	GetCmdLineConfig(szCfg);
	CHECK(szCfg[0]=='\0');
	strcpy(szSessionName,"Session");
}

static void TestNameOfNextSession(void)
{
	strcpy(szCmdLine,"-DEMO -SNAME\"MINE\"");
	ReadSessionOptions();
	strcpy(szSessionName,"Chez Paul"); //As when this computer becomes the host of a joined session
	CHECK((InitGameSession()==1)&&bDemoMode);
	CHECK(strcmp(szSessionName,"MINE")==0);

	szCmdLine[0]='\0';
	ReadSessionOptions();
	strcpy(szSessionName,"Session");
}

static void TestConfigOption(void)
{
	char szCfg[BMAX_PATH];
	strcpy(szCmdLine,"-CFG\"My.cfg\"");
	GetCmdLineConfig(szCfg);
	CHECK(strcmp(szCfg,"My")==0);
	strcpy(szCmdLine,"-CFG\"My.CFG\"");
	GetCmdLineConfig(szCfg);
	CHECK(strcmp(szCfg,"My")==0);
	strcpy(szCmdLine,"-CFG\"My.txt\"");
	GetCmdLineConfig(szCfg);
	CHECK(strcmp(szCfg,"My")==0);
	strcpy(szCmdLine,"-CFG\"cfg\"");
	GetCmdLineConfig(szCfg);
	CHECK(strcmp(szCfg,"cfg")==0);

	//The last settings are used when the file is missing
	Settings.MAPDELAY=42;
	SaveConfigFile("",&Settings);
	SetDefaultOptions(&Settings);
	strcpy(szCurConfig,"missing");
	LoadStartConfig();
	CHECK((Settings.MAPDELAY==42)&&(szCurConfig[0]=='\0'));
	remove("settings.txt");
	LoadStartConfig();
	CHECK(Settings.MAPDELAY==0);
	remove("settings.txt");
	remove("Bomber.dat");
}

static void TestNewConfig(void)
{
	CHECK(CreateNewConfigFile("new"));
	CHECK(IsLoaded("new",&Settings));
	CHECK(strcmp(Settings.szConfigName,"new")==0);
	CHECK(remove("Configs\\new.txt")==0);
}

static BOOL HasText(const char* szFile,const char* szText)
{
	return ReadWholeFile(szFile).find(szText)!=std::string::npos;
}

static void TestSavedConfig(void)
{
	strcpy(Settings.Nom[0],"Émilie = #1 ");
	strcpy(Settings.TM.F8TxtMsg,"ça dépasse…");
	Settings.GO.NBMINE=7;
	Settings.C.Keys[3][6]=PLACE_F12;
	strcpy(szCurConfig,"été");
	SaveConfigFile(szCurConfig,&Settings);
	CHECK(HasText("Configs\\\xE9t\xE9.txt","\nplayer 1 name = \xC3\x89milie = #1 \n"));
	CHECK(ReadWholeFile("settings.txt")==ReadWholeFile("Configs\\\xE9t\xE9.txt"));
	CHECK(!DoesFileExist("settings.txt.tmp"));

	struct SETTINGS Loaded;
	memset(&Loaded,'z',sizeof(Loaded));
	Loaded.DEBUG=Settings.DEBUG;
	CHECK(IsLoaded("été",&Loaded));
	CHECK(strcmp(Loaded.Nom[0],Settings.Nom[0])==0);
	CHECK(strcmp(Loaded.TM.F8TxtMsg,Settings.TM.F8TxtMsg)==0);
	CHECK((Loaded.GO.NBMINE==7)&&(Loaded.C.Keys[3][6]==PLACE_F12)&&(Loaded.GO.StartPos[2]==19));
	remove("Configs\\\xE9t\xE9.txt");
	remove("settings.txt");
	remove("Bomber.dat");
}

static void TestInvalidConfig(void)
{
	struct SETTINGS Loaded,Before;
	memset(&Loaded,'z',sizeof(Loaded));
	Before=Loaded;

	WriteFile("Configs\\a.txt",std::string(sizeof(struct SETTINGS),'x'));
	CHECK(LoadConfigFile("a",&Loaded)==ConfigState::Damaged);
	WriteFile("Configs\\a.txt","");
	CHECK(LoadConfigFile("a",&Loaded)==ConfigState::Damaged);
	WriteFile("Configs\\a.txt","format = 1\nplayer 1 name = \xC9milie\n"); //Not UTF-8
	CHECK(LoadConfigFile("a",&Loaded)==ConfigState::Damaged);
	CHECK(LoadConfigFile("b",&Loaded)==ConfigState::Missing);
	CHECK(memcmp(&Loaded,&Before,sizeof(Before))==0);

	//The rest is kept, and the default value replaces what is missing
	WriteFile("Configs\\a.txt","format = 1\nmines at start = 99\nvolume = loud\nmap = circus\n?\n");
	CHECK(IsLoaded("a",&Loaded));
	CHECK((Loaded.GO.NBMINE==8)&&(Loaded.Volume==9300)&&(strcmp(Loaded.szSelMap,"circus")==0));
	remove("Configs\\a.txt");
}

static void StartWith(const char* szCfg)
{
	strcpy(szCurConfig,szCfg);
	memset(&Settings,'z',sizeof(Settings));
	NbRefused=0;
	LoadStartConfig();
}

//The binary files of the versions before the text ones
static void TestOldConfig(void)
{
	const std::string Old(3000,'\1');
	WriteFile("Bomber",Old);
	WriteFile("Configs\\mine.cfg",Old);

	StartWith("mine");
	CHECK(NbRefused>0); //A warning
	CHECK((strcmp(szCurConfig,"mine")==0)&&(Settings.GO.NBMINE==0)&&(Settings.Volume==9300));
	CHECK(ReadWholeFile("Configs\\mine.cfg")==Old);
	StartWith("mine"); //Now it has a new file
	CHECK(NbRefused==0);
	remove("Configs\\mine.txt");
	remove("Configs\\mine.cfg");

	remove("settings.txt");
	StartWith("");
	CHECK((NbRefused>0)&&(Settings.Volume==9300));
	CHECK(ReadWholeFile("Bomber")==Old);
	CHECK(HasText("settings.txt","volume = 9300\n"));
	remove("Bomber");
	remove("settings.txt");
	remove("Bomber.dat");
}

static void TestDamagedAtStart(void)
{
	WriteFile("settings.txt","damaged");
	StartWith("");
	CHECK((NbRefused>0)&&(Settings.Volume==9300)&&(Settings.GO.NBMINE==0));
	CHECK(ReadWholeFile("settings.txt")=="damaged"); //The player can repair it

	remove("settings.txt");
	StartWith("");
	CHECK((NbRefused==0)&&(Settings.Volume==9300));
	CHECK(HasText("settings.txt","volume = 9300\n"));
	remove("settings.txt");
	remove("Bomber.dat");
}

static void SelectSecondConfig(HWND hDlg)
{
	SendDlgItemMessage(hDlg,IDC_CFGLIST,LB_SETCURSEL,1,0);
	Click(hDlg,IDOK);
}

static BOOL bWarned;

static void CloseWarning(HWND hDlg)
{
	bWarned=GetDlgItem(hDlg,IDC_CFGLIST)==NULL;
	Click(hDlg,bWarned?IDOK:IDCANCEL);
}

static void SelectDamagedConfig(HWND hDlg)
{
	NextStep(CloseWarning,20);
	SelectSecondConfig(hDlg);
	Click(hDlg,IDCANCEL);
}

static void TestDamagedConfigChosen(void)
{
	WriteFile("Configs\\a.txt",std::string(sizeof(struct SETTINGS),'x'));
	strcpy(szCurConfig,"mine");
	const struct SETTINGS Before=Settings;
	bWarned=FALSE;
	CHECK(RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,SelectDamagedConfig)==0); //Still open for Cancel
	CHECK(bWarned);
	CHECK(memcmp(&Settings,&Before,sizeof(Before))==0);
	CHECK(strcmp(szCurConfig,"mine")==0);
	CHECK(remove("Configs\\a.txt")==0);
	CHECK(CreateNewConfigFile("a"));
	RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,SelectSecondConfig);
	CHECK(strcmp(szCurConfig,"a")==0);
	remove("Configs\\a.txt");
}

static void TestResetInPause(void)
{
	SetPause();
	Sleep(100);
	ResetGame();
	ResetPause();
	CHECK(TickCount()-TheGame.StartedAt<50);
}

static void TestLastDirection(void)
{
	MoveTo(1,5,5);
	Bombers[1].LastAxis=Axis::Horizontal;
	WalkPlayer(TheGame,1,WALK_SPEED,WALK_SPEED,GetRules());
	CHECK((Bombers[1].X>5*32+16)&&(Bombers[1].Y==5*32+16));
}

static void TestScoresAfterClose(void)
{
	remove(szScoreFile);
	for(const BOOL bClosed: {FALSE,TRUE})
	{
		TheGame.Scores.resize(2);
		strcpy(TheGame.Scores[0].Name,"a");
		strcpy(TheGame.Scores[1].Name,"b");
		NbRefused=0;
		bExit=bClosed;
		ShowScores();
		CHECK((NbRefused>0)==!bClosed);
		CHECK(DoesFileExist(szScoreFile)); //Saved all the same
		remove(szScoreFile);
	}
}

static void TestScoresAfterDemo(void)
{
	remove(szScoreFile);
	InitDemoSession();
	FillScores();
	ShowScores();
	CHECK(ReadWholeFile(szScoreFile).size()==0);

	bDemoMode=FALSE;
	FillScores();
	ShowScores();
	CHECK(ReadWholeFile(szScoreFile).size()==4+MAX_SCORES*sizeof(struct ScoreRecord));
	remove(szScoreFile);
}

static void AddScore(const char* szName,DWORD Kills,DWORD Suicides,DWORD Rounds)
{
	struct SavedScore Score={"",Kills,Suicides,Rounds};
	strcpy(Score.Name,szName);
	TheGame.Scores.push_back(Score);
}

//Two sessions give the file that the game wrote in December 2026
static void TestScoreFileBytes(void)
{
	remove(szScoreFile);
	AddScore("Player 1",300,20,100);
	AddScore("\xC9milie",0x01020304,0x05060708,0x090a0b0c);
	AddScore("a name of thirty-one characters",2,1,3);
	ShowScores();
	AddScore("Player 1",7,5,1);
	AddScore("",0,0,1);
	ShowScores();

	const std::string Expected=ReadWholeFile("..\\scores.dat");
	const std::string Written=ReadWholeFile(szScoreFile);
	CHECK((Expected.size()==4+4*sizeof(struct ScoreRecord))&&(Written.size()==Expected.size()));
	CHECK(Written.substr(0,4)==Expected.substr(0,4));
	for(size_t c=4;c<Written.size();c+=sizeof(struct ScoreRecord)) //The last 3 bytes of a score mean nothing
		CHECK(Written.substr(c,45)==Expected.substr(c,45));
	remove(szScoreFile);
}

static void TestDamagedScores(void)
{
	WriteFile(szScoreFile,"not scores");
	MsgBoxScores();
	CHECK(remove(szScoreFile)==0); //Fails when the file is still open
}

static void TestScoresNotWritable(void)
{
	remove(szScoreFile);
	_mkdir(szScoreFile); //No file can have this name
	FillScores();
	ShowScores();
	CHECK(_rmdir(szScoreFile)==0);
}

static void TestRandomMapWithoutMaps(void)
{
	EnumAll();
	CHECK(NbMaps==0);
	Settings.MAPDELAY=1;
	ResetAll();
	CHECK(Blocs[1][1].Type==TILE_WALL); //Of the default map
}

static void LayMine(int Num,int b,int x,int y)
{
	Bombs[Num][b].InUse=TRUE;
	Bombs[Num][b].Picture=PICTURE_MINE+1;
	Bombs[Num][b].FirstPicture=PICTURE_MINE;
	Bombs[Num][b].TriggerReach=4;
	Bombs[Num][b].X=x;
	Bombs[Num][b].Y=y;
	Blocs[x][y].Blocked|=BLOCKED_BY_BOMB;
	CountBombs(TheGame);
}

static void TestManyMines(void)
{
	MoveTo(1,5,5);
	LayMine(0,20,7,5);
	TriggerMines(TheGame,1);
	CHECK(!Bombs[0][20].InUse);
}

static void TestMineRange(void)
{
	const int DX[]={1,-1,0,0};
	const int DY[]={0,0,1,-1};
	Blocs[8][7].Blocked=BLOCKED_BY_BOMB; //The mine itself
	for(int d=0;d<4;d++)
	{
		CHECK(FreeDistance(TheGame,8,7,8,7)==0);
		for(int r=1;r<=6;r++)
			CHECK(FreeDistance(TheGame,8+r*DX[d],7+r*DY[d],8,7)==r);
		//Something between the two
		for(int o=1;o<4;o++)
		{
			Blocs[8+o*DX[d]][7+o*DY[d]].Type=TILE_WALL;
			CHECK(FreeDistance(TheGame,8+4*DX[d],7+4*DY[d],8,7)==NO_FREE_WAY);
			Blocs[8+o*DX[d]][7+o*DY[d]].Type=TILE_FLOOR;
		}
	}
}

static std::vector<DWORD> ReadBack(void)
{
	std::vector<DWORD> Colors;
	for(int y=0;y<480;y++)
		for(int x=0;x<640;x++)
			Colors.push_back(ColorAt(x,y));
	return Colors;
}

static void TestBlastRedraw(void)
{
	CHECK(OpenDrawing()&&LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	DrawBoard(TheGame);
	const std::vector<DWORD> Empty=ReadBack();
	Blasts[1][0].InUse=TRUE;
	Blasts[1][0].Type=TILE_CRATE;
	Blasts[1][0].X=7;
	Blasts[1][0].Y=8;
	Blasts[1][0].PictureMs=1;
	Blasts[1][0].LitAt=TickCount()-10000;
	CountBlasts(TheGame);
	DrawBoard(TheGame);
	DrawBlast(Blasts[1][0]);
	CHECK(ReadBack()!=Empty);
	BurnBlasts(TheGame);
	HandleEvents();
	CHECK(!Blasts[1][0].InUse);
	DrawBoard(TheGame);
	CHECK(ReadBack()==Empty);
}

//As on a dedicated server where nobody plays
static void TestPanelWithoutPlayers(void)
{
	NumPlayers=0;
	CHECK(OpenDrawing());
	const int XperScore=PanelWidth();
	Erase();
	Keyboard.Press(PLACE_TAB);
	do
		GereAffScore();
	while(AffScoreX<XperScore);
	const std::vector<DWORD> Back=ReadBack();
	CHECK(Back==std::vector<DWORD>(Back.size(),0));
	AffScoreX=0;
}

static void TestMessagesMoveUp(void)
{
	const char* const TEXTS[]={"first","second","third","fourth"};
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	for(int m=1;m<4;m++)
		AddMessage(TEXTS[m],100000,0);
	DrawBoard(TheGame);
	AffMessage();
	const std::vector<DWORD> LastThree=ReadBack();

	memset(txtMsg,0,sizeof(txtMsg));
	for(int m=0;m<4;m++)
		AddMessage(TEXTS[m],m==0?10:100000,0);
	DrawBoard(TheGame);
	AffMessage();
	CHECK(ReadBack()!=LastThree);
	Sleep(50);
	DrawBoard(TheGame);
	AffMessage();
	CHECK(!txtMsg[0].Valide&&txtMsg[3].Valide);
	CHECK(ReadBack()==LastThree);
}

static void PassTime(int Ms)
{
	for(int t=0;t<Ms;t+=20)
	{
		NowMs+=20;
		GameLoop();
	}
}

//The word is there, and a burning fuse waits for the end of the pause
static void TestPause(void)
{
	struct ClockTime (*const RealClock)(void)=ReadClock;
	ReadClock=ReadTestClock;
	InitTimers();
	OpenWithFont();
	CHECK(LoadSpriteFile(DATA_FOLDER "sprites.bmp"));
	ResetGame();
	MoveTo(0,1,1);
	MoveTo(1,18,13);
	TheGame.Now=TickCount();
	PlaceBomb(TheGame,0,BOMB_NORMAL);
	MoveTo(0,1,8);
	PassTime(1000);
	CHECK(Bombs[0][0].InUse);

	SetPause();
	const std::vector<char> Before((const char*)&TheGame.Bombs,(const char*)&TheGame.Bombs+sizeof(TheGame.Bombs));
	PassTime(20000);
	CHECK(memcmp(Before.data(),&TheGame.Bombs,Before.size())==0);
	const std::vector<DWORD> Shown=ReadBack();
	DrawBoard(TheGame);
	const std::vector<DWORD> Board=ReadBack();
	DrawMessage(LSZ_PAUSE,240,RGB(0,0,240));
	CHECK((ReadBack()==Shown)&&(Shown!=Board));

	ResetPause();
	PassTime(500);
	CHECK(Bombs[0][0].InUse);
	PassTime(4000);
	CHECK(!Bombs[0][0].InUse);

	ReadClock=RealClock;
	InitTimers();
	ResetGame();
}

//The longest ones that the game can hold
static void TestLongLines(void)
{
	OpenWithFont();
	Erase();
	SetLongNames();
	memset(ChatText,'W',BMAX_PATH-BMAX_NAME-3);
	ChatText[BMAX_PATH-BMAX_NAME-3]='\0';
	bChat=TRUE;
	ShowChatText();
	bChat=FALSE;
	ChatText[0]='\0';
	const std::string Message(2*BMAX_PATH,'W');
	for(int m=0;m<3;m++)
		AddMessage(Message.c_str(),2500,RGB(0,0,240));
	AffMessage();

	int NbAtEdges=0,NbInside=0;
	for(int y=0;y<PICTURE_HEIGHT;y++)
		for(int x=0;x<PICTURE_WIDTH;x++)
			((x<3)||(x>=PICTURE_WIDTH-3)?NbAtEdges:NbInside)+=ColorAt(x,y)!=BLACK;
	CHECK((NbAtEdges==0)&&(NbInside>5000));
}

//A skin of another player can be anything. LoadSkin gets its name from the host
static void TestBadSkins(void)
{
	const std::string Good=ReadWholeFile(DATA_FOLDER "sprites.bmp");
	std::string Huge=Good;
	Huge[18]=Huge[19]=Huge[20]=0x7f; //Its width
	_mkdir("Skins\\bad");
	WriteFile("sprites.bmp",Good);
	CHECK(OpenDrawing());
	LoadSprites();
	DrawBoard(TheGame);
	const std::vector<DWORD> Default=ReadBack();
	NbRefused=0;

	for(const std::string& Data: {std::string(),std::string("no picture"),Good.substr(0,Good.size()/2),Huge})
	{
		for(const BOOL bDuringMatch: {FALSE,TRUE})
		{
			WriteFile("Skins\\bad\\sprites.bmp",Data);
			memset(txtMsg,0,sizeof(txtMsg));
			CHECK(OpenDrawing());
			Settings.szSelSkin[0]='\0';
			if(bDuringMatch)
			{
				LoadSkin("bad");
			}
			else
			{
				EnumAll();
				strcpy(Settings.szSelSkin,"bad");
				InitFileSystem();
				LoadSprites();
			}
			CHECK(txtMsg[0].Valide&&(strstr(txtMsg[0].Text,"bad")!=NULL)&&!txtMsg[1].Valide);
			DrawBoard(TheGame);
			CHECK(ReadBack()==Default);
		}
	}

	//Repaired, it is used without a word
	WriteFile("Skins\\bad\\sprites.bmp",ReadWholeFile(DATA_FOLDER "skins/mario/sprites.bmp"));
	memset(txtMsg,0,sizeof(txtMsg));
	LoadSprites();
	DrawBoard(TheGame);
	CHECK(!txtMsg[0].Valide&&(ReadBack()!=Default));
	CHECK(NbRefused==0);

	remove("sprites.bmp");
	remove("Skins\\bad\\sprites.bmp");
	_rmdir("Skins\\bad");
	Settings.szSelSkin[0]='\0';
	EnumAll();
	InitFileSystem();
}

static void TestMapFiles(void)
{
	const std::string Floor(20,'.');
	std::string Map=";"+std::string(300,'x')+"\n1"+std::string(18,'.')+"x\n";
	for(int y=1;y<14;y++)
		Map+=Floor+"\n";
	MakeMap("m",Map+std::string(18,'.')+"2x\n");
	LoadMapFile("m");
	CHECK((Blocs[0][0].Type==TILE_FLOOR)&&(Blocs[19][0].Type==TILE_WALL)&&(Blocs[1][1].Type==TILE_FLOOR)&&(Blocs[19][14].Type==TILE_WALL));
	CHECK((Settings.GO.StartPos[2]==18)&&(Settings.GO.StartPos[3]==14));
	CHECK(!txtMsg[0].Valide);

	//Position 1 would be in a wall of the default map
	MakeMap("m",Floor+"\n.1");
	LoadMapFile("m");
	CHECK(Blocs[1][1].Type==TILE_WALL);
	CHECK((Settings.GO.StartPos[0]==0)&&(Settings.GO.StartPos[1]==0));
	CHECK((strstr(txtMsg[0].Text,"m\\BMap.txt")!=NULL)&&!txtMsg[1].Valide); //Told once

	RemoveMap("m");
}

//The pixels that the dialog gets
static void TestMapPreview(void)
{
	const COLORREF WALL=RGB(0,0,0),FLOOR=RGB(128,128,128),UNTOUCHED=RGB(255,255,255);
	const HDC hScreen=GetDC(NULL),hDC=CreateCompatibleDC(hScreen);
	const HBITMAP hBitmap=CreateCompatibleBitmap(hScreen,100,100);
	const HGDIOBJ hOld=SelectObject(hDC,hBitmap);
	PatBlt(hDC,0,0,100,100,WHITENESS);

	const std::string Floor(20,'.');
	std::string Map="2x"+std::string(17,'.')+"1\n"+Floor+"\n";
	for(int y=2;y<14;y++)
		Map+=Floor+"\n";
	MakeMap("m",Map+"4"+std::string(18,'.')+"3\n");
	ShowMapPreview(hDC,"m");
	CHECK((GetPixel(hDC,0,0)==RGB(20,200,20))&&(GetPixel(hDC,79,0)==RGB(200,20,20)));
	CHECK((GetPixel(hDC,79,59)==RGB(20,20,200))&&(GetPixel(hDC,0,59)==RGB(20,200,200)));
	CHECK((GetPixel(hDC,4,0)==WALL)&&(GetPixel(hDC,7,3)==WALL)&&(GetPixel(hDC,8,0)==FLOOR)&&(GetPixel(hDC,4,4)==FLOOR));
	CHECK((GetPixel(hDC,80,0)==UNTOUCHED)&&(GetPixel(hDC,0,60)==UNTOUCHED));

	//A damaged map: the default one, as in the match
	MakeMap("m",Floor+"\n.1");
	ShowMapPreview(hDC,"m");
	CHECK((GetPixel(hDC,0,0)==RGB(200,20,20))&&(GetPixel(hDC,4,4)==WALL)&&(GetPixel(hDC,8,4)==FLOOR));
	CHECK(!txtMsg[0].Valide&&(GetPicture()==NULL));

	//The menu behind the dialog stays as it was
	CHECK(OpenDrawing());
	for(int y=0;y<PICTURE_HEIGHT;y+=2)
		FillArea(y,y,3,1,RGB(y,200,y/2));
	const std::vector<uint32_t> Before(GetPicture(),GetPicture()+PICTURE_WIDTH*PICTURE_HEIGHT);
	ShowMapPreview(hDC,"m");
	CHECK(std::equal(Before.begin(),Before.end(),GetPicture()));
	CloseDrawing();
	RemoveMap("m");

	SelectObject(hDC,hOld);
	DeleteObject(hBitmap);
	DeleteDC(hDC);
	ReleaseDC(NULL,hScreen);
}

static void ListenToSounds(void)
{
	UseFileAsCard();
	Settings.ENABLESON=TRUE;
	Settings.HISOUND=FALSE;
	Settings.Volume=10000;
	InitSounds();
}

//Each file has its own level
static void TestSoundsOfEvents(void)
{
	const int LENGTH=2000;
	const struct {const char* szFile;EventType Type;int Level;} SOUNDS[]=
	{
		{"explosion.wav",EventType::BombExploded,1000},
		{"bonus.wav",EventType::BonusHeard,2000},
		{"vache.wav",EventType::CowHeard,3000},
		{"teleport.wav",EventType::TeleportHeard,4000},
		{"mort.wav",EventType::DeathHeard,5000},
		{"suicide.wav",EventType::PlayerSuicide,6000},
		{"beep.wav",EventType::BeepHeard,7000},
		{"beep.wav",EventType::SuddenDeathStarted,7000}
	};
	InitFileSystem();
	for(const auto& S: SOUNDS)
		SaveWave(S.szFile,Flat(LENGTH,S.Level));

	for(int Player=0;Player<2;Player++)
	{
		for(const auto& S: SOUNDS)
		{
			ListenToSounds();
			TheGame.Events.push_back({S.Type,Player,3,3,0,0});
			HandleEvents();
			Listen(LENGTH);
			CloseSounds();
			const std::vector<struct Frame> Heard=ReadHeard();
			CHECK((Heard.size()==size_t(LENGTH))&&IsAbout(Heard[0].Left,S.Level)&&IsAbout(Heard[LENGTH-1].Right,S.Level));
		}
	}
	for(const auto& S: SOUNDS)
		remove(S.szFile);
}

static void TestPlaceOfExplosion(void)
{
	const int LEVEL=10000;
	const int FAINT=1388; //0.7 of the way to one side: 17.15 dB less
	const int LENGTH=2000;
	InitFileSystem();
	SaveWave("explosion.wav",Flat(LENGTH,LEVEL));
	for(int Column: {3,17})
	{
		ListenToSounds();
		Settings.HISOUND=TRUE;
		InitSounds();
		TheGame.Events.push_back({EventType::BombExploded,0,Column,3,0,0});
		HandleEvents();
		Listen(LENGTH);
		CloseSounds();
		const std::vector<struct Frame> Heard=ReadHeard();
		CHECK(Heard.size()==size_t(LENGTH));
		const struct Frame F=Heard.empty()?Frame():Heard[0];
		CHECK(IsAbout(F.Left,Column<10?LEVEL:FAINT)&&IsAbout(F.Right,Column<10?FAINT:LEVEL));
	}
	remove("explosion.wav");
}

//Without the files or without the card, the game goes on and shows no message
static void TestNoSounds(void)
{
	InitFileSystem();
	NbRefused=0;
	ListenToSounds();
	StartSound(SoundNumber(Sound::Beep),0);
	CloseSounds();

	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"none");
	InitSounds();
	StartSound(SoundNumber(Sound::Beep),0);
	CloseSounds();
	CHECK(NbRefused==0);
}

static void TestSoundTurnedOff(void)
{
	SaveWave("beep.wav",Flat(100,1000));
	remove(HEARD);
	UseFileAsCard();
	Settings.ENABLESON=FALSE;
	InitSounds();
	CHECK(!DoesFileExist(HEARD));
	remove("beep.wav");
}

static void CreateThenCancel(HWND hDlg)
{
	CreateNewConfigFile("other");
	strcpy(szCurConfig,"other"); //As the dialog for the name does
	Click(hDlg,IDCANCEL);
}

static void TypeMines(HWND hDlg)
{
	SetWindowText(GetDlgItem(hDlg,IDC_NBMINE),"5");
	NextStep(CreateThenCancel,20); //In the next dialog
	Click(hDlg,IDOK);
}

static void ChangeMessage(HWND hDlg)
{
	SetWindowText(GetDlgItem(hDlg,IDC_F1TXT),"new");
	NextStep(SelectSecondConfig,20);
	Click(hDlg,IDOK);
}

//A click on a control of the options
static void PushClick(const char* szLabel)
{
	Menu M;
	bool IsConfirmed;
	for(const struct Control& C: MakeOptionsScreen(M,Settings,Settings,szCurConfig,{},IsConfirmed).Controls)
	{
		if(C.Label==szLabel)
		{
			SDL_Event E={};
			E.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
			E.button.button=SDL_BUTTON_LEFT;
			E.button.clicks=1;
			E.button.x=C.Place.Left+C.Place.Width/2;
			E.button.y=C.Place.Top+C.Place.Height/2;
			CHECK(SDL_PushEvent(&E));
			E.type=SDL_EVENT_MOUSE_BUTTON_UP;
			CHECK(SDL_PushEvent(&E));
			return;
		}
	}
	CHECK(false);
}

//Step: in the first dialog that opens
static bool UseOptions(const std::vector<const char*>& Clicks,DialogStep Step=NULL)
{
	for(const char* szLabel: Clicks)
	{
		PushClick(szLabel);
	}
	bRefuseWindows=Step==NULL;
	if(Step!=NULL)
	{
		NextStep(Step,20);
	}
	const bool Result=ChangeOptions();
	KillTimer(NULL,idStepTimer);
	bRefuseWindows=TRUE;
	return Result;
}

static void OpenForOptions(void)
{
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free)&&OpenDrawing());
	strcpy(Settings.szLanguage,"en");
	UseLanguage();
	strcpy(szCurConfig,"mine");
	SaveConfigFile("mine",&Settings);
}

static void CloseAfterOptions(void)
{
	CloseGameWindow();
	SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
	strcpy(Settings.szLanguage,"system");
	UseLanguage();
	remove("Configs\\mine.txt");
	remove("settings.txt");
	remove("Bomber.dat");
}

static void TestConfirmedOptions(void)
{
	OpenForOptions();
	CHECK(UseOptions({LSZ_LANGUAGE,LSZ_SOUND,LSZ_OK}));
	CHECK(Settings.ENABLESON&&(strcmp(Settings.szLanguage,"system")==0));
	CHECK((strcmp(LSZ_PAUSE,"PAUSED")!=0)==(SystemLanguage()=="fr"));
	CHECK(HasText("settings.txt","\nsound = yes\n")&&HasText("Configs\\mine.txt","\nsound = yes\n"));

	//The dialogs that open from there change the same settings
	CHECK(UseOptions({LSZ_RULES,LSZ_CONFIGS,LSZ_SOUND,LSZ_OK},TypeMines));
	CHECK((strcmp(szCurConfig,"mine")==0)&&HasText("Configs\\mine.txt","\nmines at start = 5\n")&&!Settings.ENABLESON);
	remove("Configs\\other.txt");

	//The player hears of it when they can not be saved
	remove("settings.txt");
	_mkdir("settings.txt");
	NbRefused=0;
	CHECK(UseOptions({LSZ_SOUND,LSZ_OK}));
	CHECK((NbRefused==1)&&Settings.ENABLESON);
	CHECK(_rmdir("settings.txt")==0);
	remove("settings.txt.tmp");
	CloseAfterOptions();
}

static void TestCancelledOptions(void)
{
	OpenForOptions();
	CreateNewConfigFile("a");
	const struct SETTINGS Before=Settings;
	PushClick(LSZ_FULLSCREEN);
	CHECK(UseOptions({LSZ_SOUND,LSZ_MESSAGES,LSZ_CONFIGS,LSZ_CANCEL},ChangeMessage)); //The manager saves them in "mine"
	CHECK(memcmp(&Settings,&Before,sizeof(Before))==0);
	CHECK(strcmp(szCurConfig,"mine")==0);
	struct SETTINGS Loaded;
	CHECK(IsLoaded("mine",&Loaded)&&(SettingsToText(Loaded)==SettingsToText(Before)));

	//The close button cancels too, and ends the program
	PushClick(LSZ_SOUND);
	SDL_Event Close={};
	Close.type=SDL_EVENT_WINDOW_CLOSE_REQUESTED;
	CHECK(SDL_PushEvent(&Close));
	CHECK(!UseOptions({})&&(memcmp(&Settings,&Before,sizeof(Before))==0));
	remove("Configs\\a.txt");
	CloseAfterOptions();
}

static void JoinNothing(HWND hDlg)
{
	Click(hDlg,IDOK);
	CHECK(KillTimer(hDlg,1)); //The timer still exists
	Click(hDlg,IDCANCEL);
}

static void TestNoSessionChosen(void)
{
	static FakeDPlay DPlay;
	lpDP=&DPlay;
	Settings.ENUMEVERY=TRUE;
	CHECK(RunDialog(IDD_SESSIONS,(DLGPROC)DlgProcSessions,JoinNothing)==-1);
	lpDP=NULL;
}

class FakeLostSession: public FakeDPlay
{
	STDMETHODIMP GetSessionDesc(LPVOID,LPDWORD) {return DPERR_NOCONNECTION;}
};

static void GiveUp(HWND hDlg)
{
	EndDialog(hDlg,-5);
}

static void WaitForClose(HWND)
{
	NextStep(GiveUp,2000);
}

static void TestLostSession(void)
{
	static FakeLostSession DPlay;
	lpDP=&DPlay;
	CHECK(RunDialog(IDD_WAITSESSION,(DLGPROC)DlgProcWaitSession,WaitForClose)==0);
	CHECK(RunDialog(IDD_WAITSPLAYING,(DLGPROC)DlgProcWaitSPlaying,WaitForClose)==0);
	lpDP=NULL;
}

//As Windows tells a dialog about the keyboard
static void SendKey(HWND hDlg,UINT Message,WPARAM Virtual,uint8_t Place,WORD Flags=0)
{
	const uint8_t Scan=ScanOfPlace(Place);
	PostMessage(hDlg,Message,Virtual,MAKELPARAM(1,(Scan&0x7f)|((Scan&0x80)!=0?KF_EXTENDED:0)|Flags));
}

//A button of the mouse, and a key that stayed down, are not the answer
static void PressMouseThenA(HWND hDlg)
{
	PostMessage(hDlg,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(5,5));
	PostMessage(hDlg,WM_LBUTTONUP,0,MAKELPARAM(5,5));
	SendKey(hDlg,WM_KEYDOWN,VK_SPACE,FindKey("Space"),KF_REPEAT);
	SendKey(hDlg,WM_KEYDOWN,'A',FindKey("A"));
	NextStep(GiveUp,2000);
}

static struct {UINT Message; WPARAM Virtual; const char* szName;} NextKey;

static void PressNextKey(HWND hDlg)
{
	CHECK(GetFocus()==hDlg); //It gets the real keys too
	SendKey(hDlg,NextKey.Message,NextKey.Virtual,FindKey(NextKey.szName));
	NextStep(GiveUp,2000);
}

static void PressAltGr(HWND hDlg)
{
	keybd_event(VK_RMENU,0x38,KEYEVENTF_EXTENDEDKEY,0);
	SendKey(hDlg,WM_KEYDOWN,VK_CONTROL,FindKey("Left Ctrl"));
	SendKey(hDlg,WM_SYSKEYDOWN,VK_MENU,FindKey("Right Alt"));
	NextStep(GiveUp,2000);
}

static int AskKey(DialogStep Step)
{
	return RunDialog(IDD_PRESSKEY,(DLGPROC)DlgProcPressKey,Step);
}

static void TestPressedKey(void)
{
	CHECK(AskKey(PressMouseThenA)==FindKey("A"));
	const decltype(NextKey) KEYS[]={{WM_KEYDOWN,VK_RETURN,"Return"},{WM_KEYDOWN,VK_ESCAPE,"Escape"},{WM_KEYDOWN,VK_TAB,"Tab"},
		{WM_KEYDOWN,VK_UP,"Up"},{WM_KEYDOWN,VK_UP,"Keypad 8"},{WM_SYSKEYDOWN,VK_MENU,"Left Alt"},{WM_SYSKEYDOWN,VK_F10,"F10"},
		{WM_KEYDOWN,VK_CONTROL,"Left Ctrl"},{WM_KEYDOWN,VK_CONTROL,"Right Ctrl"},{WM_KEYDOWN,VK_NUMLOCK,"Numlock"}};
	for(const auto& K: KEYS)
	{
		NextKey=K;
		CHECK(AskKey(PressNextKey)==FindKey(K.szName));
	}
	CHECK(AskKey(PressAltGr)==FindKey("Right Alt"));
	keybd_event(VK_RMENU,0x38,KEYEVENTF_EXTENDEDKEY|KEYEVENTF_KEYUP,0);
}

static std::string TextOf(HWND hDlg,int Id)
{
	char szText[BMAX_PATH];
	GetText(GetDlgItem(hDlg,Id),szText,BMAX_PATH);
	return szText;
}

static void AnswerW(HWND hDlg)
{
	SendKey(hDlg,WM_KEYDOWN,'Z',FindKey("W")); //As on a French keyboard
}

static void ChooseKeys(HWND hDlg)
{
	CHECK(TextOf(hDlg,IDC_UPLBL)=="E");
	Click(hDlg,IDC_CTRL4);
	CHECK((TextOf(hDlg,IDC_UPLBL)==KeyLabel(FindKey("Up")))&&(TextOf(hDlg,IDC_FIRE2LBL)==KeyLabel(FindKey("Delete"))));
	NextStep(AnswerW,20);
	Click(hDlg,IDB_DOWN);
	CHECK(TextOf(hDlg,IDC_DOWNLBL)==KeyLabel(FindKey("W")));
	Click(hDlg,IDOK);
}

static void CancelKeys(HWND hDlg)
{
	NextStep(AnswerW,20);
	Click(hDlg,IDB_FIRE3);
	Click(hDlg,IDCANCEL);
}

static void ResetKeys(HWND hDlg)
{
	Click(hDlg,IDB_RESETCTRL);
	Click(hDlg,IDOK);
}

static void TestControlsDialog(void)
{
	struct Controls Expected=TmpC=Settings.C;
	Expected.Keys[3][1]=FindKey("W");
	RunDialog(IDD_CONTROLS,(DLGPROC)DlgProcControls,ChooseKeys);
	CHECK(memcmp(&TmpC,&Expected,sizeof(TmpC))==0);
	RunDialog(IDD_CONTROLS,(DLGPROC)DlgProcControls,CancelKeys);
	CHECK(memcmp(&TmpC,&Expected,sizeof(TmpC))==0);
	RunDialog(IDD_CONTROLS,(DLGPROC)DlgProcControls,ResetKeys);
	CHECK(memcmp(&TmpC,&Settings.C,sizeof(TmpC))==0);

	//The arrows and the keypad share numbers in Windows
	CHECK(!KeyLabel(FindKey("Up")).empty()&&(KeyLabel(FindKey("Up"))!=KeyLabel(FindKey("Keypad 8"))));
}

static void DoubleClick(HWND hDlg,int IdList)
{
	HWND hList=GetDlgItem(hDlg,IdList);
	const LPARAM SecondLine=MAKELPARAM(10,SendMessage(hList,LB_GETITEMHEIGHT,0,0)*3/2);
	PostMessage(hList,WM_LBUTTONDOWN,MK_LBUTTON,SecondLine);
	PostMessage(hList,WM_LBUTTONUP,0,SecondLine);
	PostMessage(hList,WM_LBUTTONDBLCLK,MK_LBUTTON,SecondLine);
	PostMessage(hList,WM_LBUTTONUP,0,SecondLine);
	NextStep(GiveUp,2000);
}

static void DoubleClickSkin(HWND hDlg)
{
	DoubleClick(hDlg,IDC_SKINLIST);
}

static void DoubleClickConfig(HWND hDlg)
{
	DoubleClick(hDlg,IDC_CFGLIST);
}

static void TestDoubleClick(void)
{
	_mkdir("Skins\\s");
	CreateNewConfigFile("a");
	EnumAll();
	RunDialog(IDD_SKINS,(DLGPROC)DlgProcSkins,DoubleClickSkin);
	CHECK(strcmp(Settings.szSelSkin,"s")==0);
	RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,DoubleClickConfig);
	CHECK(strcmp(szCurConfig,"a")==0);

	remove("Configs\\a.txt");
	_rmdir("Skins\\s");
	EnumAll();
	Settings.szSelSkin[0]='\0';
	InitFileSystem();
}

static void CloseWindowThenWait(HWND hDlg)
{
	PostMessage(hDlg,WM_CLOSE,0,0);
	NextStep(GiveUp,2000);
}

static void TestCancelConfigName(void)
{
	strcpy(szCurConfig,"mine");
	CHECK(RunDialog(IDD_CFGNAME,(DLGPROC)DlgProcCfgName,CloseWindowThenWait)==0);
	CHECK(strcmp(szCurConfig,"mine")==0);
	EnumAll();
	CHECK(NbConfigs==0);
}

static void TestLogNotWritable(void)
{
	Settings.DEBUG=TRUE;
	remove("debug.txt");
	_mkdir("debug.txt"); //No file can have this name
	ClearOutFile();
	OutFile("a");
	OutFileInt(1);
	OutFileEx2("%s","a");
	OutFileLF();
	CHECK(_rmdir("debug.txt")==0);
}

static std::string ReadLog(void)
{
	std::string Text;
	FILE* F=fopen("debug.txt","rb");
	for(int c=fgetc(F);c!=EOF;c=fgetc(F))
		Text+=(char)c;
	fclose(F);
	return Text;
}

static void TestLongLogText(void)
{
	ClearOutFile();
	Settings.DEBUG=TRUE;
	WarningMsg(std::string(250,'p').c_str(),"title");
	const std::string Log=ReadLog();
	remove("debug.txt");
	CHECK(Log.find("title: ppp")!=std::string::npos);
	CHECK(Log.size()<BMAX_PATH+20);
}

static void TestConsoleSize(void)
{
	bRefuseWindows=FALSE;
	hWndCon=CreateWindow("STATIC","",0,0,0,100,100,NULL,NULL,NULL,NULL);
	HWND hOut=CreateWindow("EDIT","",WS_CHILD|ES_MULTILINE,0,0,100,100,hWndCon,(HMENU)IDC_CONOUT,NULL,NULL);
	bConsole=TRUE;
	std::string Lines; //Wine is very slow with a single long line
	while(Lines.size()<29950)
		Lines+=std::string(48,'x')+"\r\n";
	SetWindowText(hOut,Lines.c_str());
	OutFile(std::string(100,'l').c_str());
	CHECK(GetWindowTextLength(hOut)>30000);
	OutFileEx2("%s","last");
	bConsole=FALSE;
	CHECK(GetWindowTextLength(hOut)<100);
	std::string Text(GetWindowTextLength(hOut)+1,'\0');
	GetWindowText(hOut,&Text[0],Text.size());
	CHECK(Text.find("last")!=std::string::npos);
	DestroyWindow(hWndCon);
	hWndCon=NULL;
	remove("debug.txt");
}

static void TestSearchHandles(void)
{
	DWORD Before,After;
	EnumAll();
	CHECK(GetProcessHandleCount(GetCurrentProcess(),&Before));
	for(int e=0;e<10;e++)
		EnumAll();
	CHECK(GetProcessHandleCount(GetCurrentProcess(),&After)&&(After==Before));
}

static void TestFullLists(void)
{
	char szName[BMAX_PATH];
	int n;
	for(n=0;n<70;n++)
	{
		if((n==1)||(n==63)||(n==64)||(n==69))
		{
			EnumAll();
			CHECK((NbMaps==min(n,64))&&(NbSkins==min(n,64))&&(NbConfigs==min(n,64)));
		}
		sprintf(szName,"n%d",n);
		MakeMap(szName,"");
		_mkdir((std::string("Skins\\")+szName).c_str());
		WriteFile((std::string("Configs\\")+szName+".txt").c_str(),"");
	}
	for(n=0;n<70;n++)
	{
		sprintf(szName,"n%d",n);
		RemoveMap(szName);
		_rmdir((std::string("Skins\\")+szName).c_str());
		remove((std::string("Configs\\")+szName+".txt").c_str());
	}
	EnumAll();
	CHECK((NbMaps==0)&&(NbSkins==0)&&(NbConfigs==0));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	SetWindowsHookEx(WH_CBT,RefuseWindows,NULL,GetCurrentThreadId());
	_mkdir("game_test.tmp");
	_chdir("game_test.tmp");
	_getcwd(szTestDir,MAX_PATH);
	InitFolders(FolderOf(std::string(szTestDir)+"\\"),"");

	RUN(TestFullScores);
	RUN(TestScorePanel);
	RUN(TestFinalScores);
	RUN(TestReturnHeld);
	RUN(TestTooManyBombs);
	RUN(TestNoBonusWeight);
	RUN(TestClock);
	RUN(TestRandAsWindows);
	RUN(TestSameMatchTwice);
	RUN(TestBoardsDiffer);
	RUN(TestMapWithoutFile);
	RUN(TestLongFolder);
	RUN(TestReadOnlyGame);
	RUN(TestLongNames);
	RUN(TestLongConfigName);
	RUN(TestLettersOfDialogs);
	RUN(TestForeignSkin);
	RUN(TestLanguage);
	RUN(TestChatKey);
	RUN(TestLocalPlayers);
	RUN(TestKeysInChat);
	RUN(TestHotkeys);
	RUN(TestKeysOfAll);
	RUN(TestTypedLetters);
	RUN(TestLeavesWindow);
	RUN(TestDirectPlayLetters);
	RUN(TestDedicatedVSync);
	RUN(TestCommandLine);
	RUN(TestNameOfNextSession);
	RUN(TestConfigOption);
	RUN(TestNewConfig);
	RUN(TestSavedConfig);
	RUN(TestInvalidConfig);
	RUN(TestOldConfig);
	RUN(TestDamagedAtStart);
	RUN(TestDamagedConfigChosen);
	RUN(TestPause);
	RUN(TestResetInPause);
	RUN(TestLastDirection);
	RUN(TestScoresAfterClose);
	RUN(TestScoresAfterDemo);
	RUN(TestScoreFileBytes);
	RUN(TestDamagedScores);
	RUN(TestScoresNotWritable);
	RUN(TestRandomMapWithoutMaps);
	RUN(TestManyMines);
	RUN(TestMineRange);
	RUN(TestBlastRedraw);
	RUN(TestPanelWithoutPlayers);
	RUN(TestMessagesMoveUp);
	RUN(TestLongLines);
	RUN(TestBadSkins);
	RUN(TestMapFiles);
	RUN(TestMapPreview);
	RUN(TestSoundsOfEvents);
	RUN(TestPlaceOfExplosion);
	RUN(TestNoSounds);
	RUN(TestSoundTurnedOff);
	RUN(TestConfirmedOptions);
	RUN(TestCancelledOptions);
	RUN(TestNoSessionChosen);
	RUN(TestLostSession);
	RUN(TestPressedKey);
	RUN(TestControlsDialog);
	RUN(TestDoubleClick);
	RUN(TestCancelConfigName);
	RUN(TestLogNotWritable);
	RUN(TestLongLogText);
	RUN(TestConsoleSize);
	RUN(TestSearchHandles);
	RUN(TestFullLists);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
