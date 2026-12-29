#include <windows.h> //First: general.h leaves the hooks out
#include "general.h"
#include "bomber.h"
#include "clock.h"
#include "core/crates.h"
#include "core/scorefile.h"
#include "debug.h"
#include "loadfile.h"
#include "maps.h"
#include "font.h"
#include "ia.h"
#include "iia.h"
#include "skins.h"
#include "configs.h"
#include "check.h"
#include "fakeddraw.h"
#include "fakedplay.h"
#include "ddutil.h"
#include "ibomber.h"
#include "resource.h"
#include <dinput.h>
#include <fstream>
#include <iterator>
#include <string>

extern struct SETTINGS Settings;
extern struct Bomber Bombers[MAX_PLAYERS];
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern struct Bomb Bombs[MAX_PLAYERS][TOT_BOMB];
extern struct Blast Blasts[MAX_PLAYERS][TOT_BLAST];
extern int NumBombs[MAX_PLAYERS],NumBlasts[MAX_PLAYERS];
extern struct TEXTMESSAGE txtMsg[TOT_TXTMSG];
extern struct BomberScore Score[MAX_SCORES];
extern BOOL bConnected,bDedicated,bDemoMode,bPause;
extern int NumPlayers,NbSkins,NbMaps,NbConfigs;
extern BYTE Keyboard[256];
extern float dt;
extern HINSTANCE hInst;
extern HANDLE hFindMap,hFind,hFindConfig;
extern BOOL bConsole;
extern HWND hWndCon;
extern HBITMAP hBmpLogo;
extern LPDIRECTPLAY4A lpDP;
extern struct GameOptions TmpGO;
extern struct TextMessages TmpTM;
extern int i;
extern int DEFAULT_FONT,DEFAULT_SCORE_FONT;
extern char szCurMap[BMAX_PATH];
extern BOOL bChat;
extern int bUpdateRow[15],bUpdateCase[20][15];
extern DWORD RefreshRate;
extern BOOL bAleat[];
extern int LastXAleat[],LastYAleat[];
extern DWORD LastTickAleat[];
extern struct IACase Case[20][15];
extern BOOL F2lck[];
extern const char* szScoreFile;
extern DWORD LastIAMove;
extern int LastXDir[],LastYDir[];
extern DWORD GameStartTime;
extern char szCmdLine[],szSessionName[BMAX_NAME];
extern DWORD SleepTime;
extern BOOL bLockedSessionName;
extern char Buff[BMAX_PATH],szCurConfig[BMAX_PATH];
extern BOOL bScoreRedraw;
extern int XperScore,YperScore;
extern char szWorkingDirectory[MAX_PATH];
extern char szSkinsDir[MAX_PATH],szMapsDir[MAX_PATH],szConfigDir[MAX_PATH];
extern LPDIRECTDRAW7 lpDD;
extern LPDIRECTDRAWSURFACE7 lpDDSPrimary,lpDDSBack,lpDDSBuffer,lpDDSprites,lpDDSScore;

static char szTestDir[MAX_PATH];
static BOOL bRefuseWindows=TRUE;

//The folders of a game installed in szDir
static void SetFolders(const char* szDir)
{
	_chdir(szDir);
	_mkdir("Skins");
	_mkdir("Maps");
	_mkdir("Configs");
	sprintf(szWorkingDirectory,"%s\\",szDir);
	sprintf(szSkinsDir,"%s\\Skins\\",szDir);
	sprintf(szMapsDir,"%s\\Maps\\",szDir);
	sprintf(szConfigDir,"%s\\Configs\\",szDir);
	InitFileLoader(szWorkingDirectory,szWorkingDirectory);
}

//Message boxes fail at once instead of waiting for the user
static LRESULT CALLBACK RefuseWindows(int Code,WPARAM wParam,LPARAM lParam)
{
	if((Code==HCBT_CREATEWND)&&bRefuseWindows)
		return 1;
	return CallNextHookEx(NULL,Code,wParam,lParam);
}

//A local game of two players, far from each other on an empty map
static void Setup(void)
{
	_chdir(szTestDir);
	bRefuseWindows=TRUE;
	SetDefaultOptions(&Settings);
	Settings.ENABLESON=FALSE;
	szCurConfig[0]='\0';
	bConnected=bDedicated=bDemoMode=bPause=FALSE;
	lpDD=NULL;
	lpDDSPrimary=lpDDSBack=lpDDSBuffer=lpDDSprites=lpDDSScore=NULL;
	memset(Bombs,0,sizeof(Bombs));
	memset(Blasts,0,sizeof(Blasts));
	memset(NumBombs,0,sizeof(NumBombs));
	memset(NumBlasts,0,sizeof(NumBlasts));
	memset(Blocs,0,sizeof(Blocs));
	memset(Score,0,sizeof(Score));
	memset(txtMsg,0,sizeof(txtMsg));
	memset(Keyboard,0,sizeof(Keyboard));
	for(int x=0;x<20;x++)
		for(int y=0;y<15;y++)
			Blocs[x][y].Type=TILE_FLOOR;
	dt=0.01f;
	NumPlayers=2;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		InitBomber(p);
		Bombers[p].Etat=B_PLAYING;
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
	for(int s=0;s<MAX_SCORES;s++)
	{
		Score[s].bSet=TRUE;
		sprintf(Score[s].Nom,"left%d",s);
		Score[s].Frag=s==2?1:5+s;
	}
	Bombers[0].Frag=20;
}

static void TestFullScores(void)
{
	FillScores();
	AddPlayerToScores(0);
	CHECK((strcmp(Score[2].Nom,Bombers[0].Nom)==0)&&(Score[2].Frag==20));
	CHECK(strcmp(Score[7].Nom,"left7")==0);

	FillScores();
	Settings.GO.TEAMPLAY=TRUE;
	Bombers[0].Team=RED_TEAM;
	AddTeamToScores(RED_TEAM);
	CHECK((strcmp(Score[2].Nom,LSZ_REDTEAM)==0)&&(Score[2].Frag==20));
	CHECK(strcmp(Score[7].Nom,"left7")==0);
}

static void SetLongNames(void)
{
	NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		memset(Bombers[p].Nom,'a'+p,BMAX_NAME-1);
		Bombers[p].Nom[BMAX_NAME-1]='\0';
	}
}

static void TestScorePanel(void)
{
	static FakeSurface Back,Panel;
	Back.Init(640,480,32,640*4);
	Panel.Init(640,480,32,640*4);
	lpDDSBack=&Back;
	lpDDSScore=&Panel;
	bScoreRedraw=TRUE;
	XperScore=YperScore=X_PER_SCORE;
	SetLongNames();
	Keyboard[DIK_TAB]=0x80;
	GereAffScore();
	CHECK(!bScoreRedraw);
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
	Bombers[0].NbBomb=2;
	MoveTo(0,1,1);
	PoseBomb(0,BB_STD);
	MoveTo(0,2,1);
	PoseBomb(0,BB_STD);
	CHECK((Bombs[0][0].X==1)&&(Bombs[0][1].X==2)&&(NumBombs[0]==2));

	//These bonuses are for another player
	MoveTo(0,5,5);
	for(int t=0;t<50;t++)
	{
		Blocs[5][5].Bonus=t%2?BN_LNG:BN_REVERSE;
		DeplaceBomber(0,0,0);
	}
	CHECK((Bombers[0].BType==BB_STD)&&(Bombers[0].Reverse==1));
	CHECK((Bombers[1].BType==BB_LNG)&&(Bombers[1].Reverse==-1));
	HoldReturn(FALSE);
}

static void TestTooManyBombs(void)
{
	static struct Bomb Before[MAX_PLAYERS][TOT_BOMB];
	for(int b=0;b<TOT_BOMB;b++)
		Bombs[0][b].Etat=B_PLAYING;
	memcpy(Before,Bombs,sizeof(Bombs));
	Bombers[0].NbBomb=1;
	MoveTo(0,1,1);
	PoseBomb(0,BB_STD);
	CHECK(memcmp(Before,Bombs,sizeof(Bombs))==0);
	CHECK((Bombers[0].NbBomb==1)&&!Blocs[1][1].Blocked);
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
	LastIAMove=0; //Left by the last match
	NumPlayers=MAX_PLAYERS;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		InitBomber(p);
		Bombers[p].CmdCtrl=p+4;
		Bombers[p].Etat=B_PLAYING;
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
	RefreshRate=100;
	const std::vector<DWORD> First=PlayMatch(7);
	CHECK(Bombers[0].Parties>1); //The bots fight, and new boards are part of it
	CHECK(PlayMatch(7)==First);
	CHECK(PlayMatch(8)!=First);
	ReadClock=RealClock;
	ResetGame();
}

//The board of the first match, for a game started at that time
static std::string FirstBoard(LONGLONG StartMs)
{
	NowMs=StartMs;
	CHECK(InitStartup("-CFG\"none\""));
	remove("Bomber.");
	remove("Bomber.dat");
	_rmdir("Skins");
	_rmdir("Maps");
	_rmdir("Configs");
	SetFolders(szTestDir);
	InitBlocs(Settings.GO.BLOC_COND);
	return std::string((char*)Blocs,sizeof(Blocs));
}

static void TestBoardsDiffer(void)
{
	static FakeDDraw Screen;
	struct ClockTime (*const RealClock)(void)=ReadClock;
	ReadClock=ReadTestClock;
	lpDD=&Screen;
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
	CHECK(EnumMaps(szMapsDir)==2);
	CHECK(DoesMapExist("bbb")&&DoesMapExist("ccc"));
	RemoveMap("bbb");
	RemoveMap("ccc");
	CHECK(EnumMaps(szMapsDir)==0);
	RemoveMap("aaa");
	RemoveMap("bbc");
	CHECK(EnumMaps(szMapsDir)==0);
}

static void TestLongFolder(void)
{
	const std::string Folder=std::string(szTestDir)+"\\"+std::string(200-strlen(szTestDir),'l');
	_mkdir(Folder.c_str());
	SetFolders(Folder.c_str());
	MakeMap("m","");
	_mkdir("Skins\\s");
	WriteFile("Skins\\s\\a.wav","");
	WriteFile("Configs\\c.cfg","");

	EnumAll();
	CHECK((NbSkins==1)&&(NbMaps==1)&&(NbConfigs==1));
	strcpy(Settings.szSelSkin,"s");
	InitFileSystem();
	CHECK(strcmp(Settings.szSelSkin,"s")==0);
	CHECK(LoadFile("a.wav"));

	Settings.MAPDELAY=42;
	SaveConfigFile("",&Settings);
	Settings.MAPDELAY=0;
	CHECK(LoadConfigFile("",&Settings)&&(Settings.MAPDELAY==42));

	_chdir(Folder.c_str());
	RemoveMap("m");
	remove("Skins\\s\\a.wav");
	_rmdir("Skins\\s");
	remove("Configs\\c.cfg");
	remove("Bomber.");
	remove("Bomber.dat");
	_rmdir("Skins");
	_rmdir("Maps");
	_rmdir("Configs");
	SetFolders(szTestDir);
	CHECK(_rmdir(Folder.c_str())==0);
}

static void TestLongNames(void)
{
	const std::string Map(BMAX_PATH-14,'m'); //"Maps\\...\\BMap.txt" has one character too many
	const std::string Skin="Skins\\"+std::string(BMAX_PATH-10,'s');
	const std::string Config="Configs\\"+std::string(BMAX_PATH-4,'c')+".cfg";
	_mkdir((std::string("Maps\\")+Map).c_str());
	WriteFile((std::string("Maps\\")+Map+"\\BMap.txt").c_str(),"");
	_mkdir(Skin.c_str());
	WriteFile(Config.c_str(),"");
	MakeMap("ok","");
	_mkdir("Skins\\ok");
	WriteFile("Configs\\ok.cfg","");

	EnumAll();
	CHECK((NbMaps==1)&&DoesMapExist("ok"));
	CHECK((NbSkins==1)&&DoesSkinExist("ok"));
	CHECK((NbConfigs==1)&&DoesConfigExist("ok.cfg"));

	//The name of a map can also come from a settings file
	LoadMapFile(std::string(BMAX_PATH-1,'m').c_str());
	CHECK(strlen(txtMsg[0].Text)==BMAX_PATH-1);
	CHECK(strlen(Buff)<BMAX_PATH);

	RemoveMap(Map.c_str());
	RemoveMap("ok");
	_rmdir(Skin.c_str());
	_rmdir("Skins\\ok");
	remove(Config.c_str());
	remove("Configs\\ok.cfg");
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
	int Result=DialogBox(0,MAKEINTRESOURCE(IdDialog),NULL,pDlgProc);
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

static char szTitleText[2*BMAX_PATH];

static void ReadTitle(HWND hDlg)
{
	GetWindowText(hDlg,szTitleText,sizeof(szTitleText));
	Click(hDlg,IDCANCEL);
}

const int OLD_IDC_VOICE=1038;
static BOOL bVoiceOffered;

static void FindVoiceOption(HWND hDlg)
{
	bVoiceOffered=GetDlgItem(hDlg,OLD_IDC_VOICE)!=NULL;
	Click(hDlg,IDCANCEL);
}

static void TestNoVoiceOption(void)
{
	bVoiceOffered=TRUE;
	RunDialog(IDD_OPTIONS,(DLGPROC)DlgProcOptions,FindVoiceOption);
	CHECK(!bVoiceOffered);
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
	memset(szCurConfig,'c',BMAX_PATH-5);
	szCurConfig[BMAX_PATH-5]='\0';
	RunDialog(IDD_OPTIONS,(DLGPROC)DlgProcOptions,ReadTitle);
	CHECK(strlen(szTitleText)==BMAX_PATH-1);

	CHECK(RunDialog(IDD_CFGNAME,(DLGPROC)DlgProcCfgName,TypeLongName)==TRUE);
	CHECK(strlen(szCurConfig)==BMAX_PATH-5);
	EnumAll();
	CHECK(NbConfigs==1);
	SetCurrentDirectory(szConfigDir);
	CHECK(remove((std::string(szCurConfig)+".cfg").c_str())==0);
}

static void TestDedicatedVSync(void)
{
	bDedicated=Settings.VSYNC=TRUE;
	GereDT(TRUE);
	GereDT(FALSE);
	CHECK(dt>0);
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
	strcpy(szCmdLine,"-SNAME\"MINE\"");
	ReadSessionOptions();
	strcpy(szSessionName,"Chez Paul"); //As when this computer becomes the host of a joined session

	hInst=GetModuleHandle(NULL);
	bRefuseWindows=FALSE;
	NextStep(Cancel,20);
	InitGameSession();
	KillTimer(NULL,idStepTimer);
	bRefuseWindows=TRUE;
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
	remove("Bomber.");
	LoadStartConfig();
	CHECK(Settings.MAPDELAY==0);
	remove("Bomber.");
	remove("Bomber.dat");
}

static void TestNewConfig(void)
{
	CHECK(CreateNewConfigFile("new"));
	CHECK(LoadConfigFile("new",&Settings));
	CHECK(strcmp(Settings.szConfigName,"new")==0);
	_chdir(szConfigDir);
	CHECK(remove("new.cfg")==0);
}

//A file with a valid checksum, whatever it contains
static void WriteConfig(const char* szFile,struct SETTINGS Written)
{
	Written.cksum=127;
	Written.cksum=CheckSumSettings(&Written);
	WriteFile(szFile,std::string((char*)&Written,sizeof(Written)));
}

static void TestInvalidConfig(void)
{
	struct SETTINGS Loaded,Before;
	memset(&Loaded,'z',sizeof(Loaded));
	Before=Loaded;

	//A normal file does not change
	WriteConfig("Configs\\a.cfg",Settings);
	CHECK(LoadConfigFile("a",&Loaded));
	Settings.cksum=Loaded.cksum;
	CHECK(memcmp(&Loaded,&Settings,sizeof(Settings))==0);

	//Damaged or cut files are refused
	Loaded=Before;
	_chdir(szTestDir);
	WriteFile("Configs\\a.cfg",std::string(sizeof(struct SETTINGS),'x'));
	CHECK(!LoadConfigFile("a",&Loaded));
	CHECK(memcmp(&Loaded,&Before,sizeof(Before))==0);
	_chdir(szTestDir);
	WriteFile("Configs\\a.cfg","short");
	CHECK(!LoadConfigFile("a",&Loaded));
	CHECK(memcmp(&Loaded,&Before,sizeof(Before))==0);

	//Impossible values, with a good checksum
	_chdir(szTestDir);
	struct SETTINGS Wrong;
	memset(&Wrong,0xff,sizeof(Wrong));
	WriteConfig("Configs\\a.cfg",Wrong);
	CHECK(LoadConfigFile("a",&Loaded));
	CHECK((strlen(Loaded.szSelSkin)==BMAX_PATH-1)&&(strlen(Loaded.Nom[3])==BMAX_NAME-1)&&(strlen(Loaded.TM.F8TxtMsg)==BMAX_PATH-1));
	CHECK((Loaded.GO.SIMULBOMB==50)&&(Loaded.GO.NBBOMB==50)&&(Loaded.GO.NBMINE==8)&&(Loaded.GO.NBBLAST==20));
	CHECK((Loaded.GO.StartPos[6]==19)&&(Loaded.GO.StartPos[7]==14)&&(Loaded.GO.TEAM4==VOID_TEAM));
	CHECK((Loaded.FILE_BLOCK_SIZE==4096)&&(Loaded.SERVER_TYPE==ST_NORMAL)&&(Loaded.NET_TOUT==2));

	memset(&Wrong,0,sizeof(Wrong));
	_chdir(szTestDir);
	WriteConfig("Configs\\a.cfg",Wrong);
	CHECK(LoadConfigFile("a",&Loaded));
	CHECK((Loaded.GO.NBBLAST==1)&&(Loaded.FILE_BLOCK_SIZE==64));
	_chdir(szConfigDir);
	remove("a.cfg");
}

static std::string Padded(const char* sz,size_t Size)
{
	std::string s(sz);
	s.resize(Size,'\0');
	return s;
}

static std::string Int(int v)
{
	return std::string((char*)&v,sizeof(v));
}

//Byte by byte, without struct SETTINGS: a change of its layout must not go unnoticed.
//The layout of the versions that had voice chat, with a different value in most fields
static void WriteOldConfig(const char* szFile)
{
	std::string Data=Padded("config",128);
	Data+=Padded("name 1",32)+Padded("name 2",32)+Padded("name 3",32)+Padded("name 4",32);
	Data+=Int(11)+Int(12)+Int(13)+Int(14); //IsIA
	Data+=Padded("skin",128)+Padded("map",128);
	for(int n=101;n<=112;n++) //ALLOWSPECTATORS to ENUMEVERY
		Data+=Int(n);
	Data+=Int(32)+Int(1234)+Int(4); //Depth, TEVERY, NET_TOUT
	for(int o=201;o<=210;o++) //ENABLESON to PLAYERTCOLOR
		Data+=Int(o);
	Data+=Int(1); //VOICE
	Data+=Int(1)+Int(300)+Int(5)+Int(9000)+Int(700)+Int(8000); //SERVER_TYPE to Contrast
	for(int t=1;t<=8;t++)
		Data+=Padded((std::string("text ")+char('0'+t)).c_str(),128);
	for(int k=1;k<=14*4;k++) //Keys
		Data+=char(k);

	for(int b=1;b<=18;b++) //BonusRepart
		Data+=char(b);
	Data+=std::string("\1\2\3\4\5\6\7\10",8); //StartPos
	Data+=std::string("\11\12\13\14\5\6\7",7); //NBBOMB to AKPNT
	Data+=std::string(3,'\0');
	for(int g=301;g<=308;g++) //RETNUCL to TEAMPLAY
		Data+=Int(g);
	Data+=std::string("\1\2\0\1",4); //TEAM1 to TEAM4

	BYTE Sum=0;
	const std::string Summed=Data+std::string("\177\0\0\0",4);
	for(size_t s=0;s<Summed.size();s++)
		Sum=Sum^(BYTE(Summed[s])+1);
	WriteFile(szFile,Data+char(Sum)+std::string(3,'\0'));
}

static void TestOldConfig(void)
{
	WriteOldConfig("Configs\\a.cfg");
	struct SETTINGS s;
	CHECK(LoadConfigFile("a",&s));
	_chdir(szConfigDir);
	remove("a.cfg");

	CHECK(strcmp(s.szConfigName,"config")==0);
	CHECK((strcmp(s.Nom[0],"name 1")==0)&&(strcmp(s.Nom[1],"name 2")==0));
	CHECK((strcmp(s.Nom[2],"name 3")==0)&&(strcmp(s.Nom[3],"name 4")==0));
	CHECK((s.IsIA[0]==11)&&(s.IsIA[1]==12)&&(s.IsIA[2]==13)&&(s.IsIA[3]==14));
	CHECK((strcmp(s.szSelSkin,"skin")==0)&&(strcmp(s.szSelMap,"map")==0));

	CHECK((s.ALLOWSPECTATORS==101)&&(s.DBGMODE==102)&&(s.USEDPPROTO==103)&&(s.MIGRATEHOST==104));
	CHECK((s.USEDINPUT==105)&&(s.USEFLIP==106)&&(s.USETBUFFER==107)&&(s.DEBUG==108));
	CHECK((s.DUPSBUFF==109)&&(s.SPRVIDEO==110)&&(s.ASYNCENUM==111)&&(s.ENUMEVERY==112));
	CHECK((s.Depth==32)&&(s.TEVERY==1234)&&(s.NET_TOUT==4));
	CHECK((s.ENABLESON==201)&&(s.HISOUND==202)&&(s.VSYNC==203)&&(s.SHOWPING==204)&&(s.TELSVR==205));
	CHECK((s.TELCLNT==206)&&(s.LOADSKIN==207)&&(s.SAVESCORES==208)&&(s.BOMBTCOLOR==209)&&(s.PLAYERTCOLOR==210));
	CHECK((s.SERVER_TYPE==ST_MULTICAST)&&(s.FILE_BLOCK_SIZE==300)&&(s.MAPDELAY==5));
	CHECK((s.Volume==9000)&&(s.Brightness==700)&&(s.Contrast==8000));

	CHECK((strcmp(s.TM.F1TxtMsg,"text 1")==0)&&(strcmp(s.TM.F2TxtMsg,"text 2")==0));
	CHECK((strcmp(s.TM.F3TxtMsg,"text 3")==0)&&(strcmp(s.TM.F4TxtMsg,"text 4")==0));
	CHECK((strcmp(s.TM.F5TxtMsg,"text 5")==0)&&(strcmp(s.TM.F6TxtMsg,"text 6")==0));
	CHECK((strcmp(s.TM.F7TxtMsg,"text 7")==0)&&(strcmp(s.TM.F8TxtMsg,"text 8")==0));
	const BYTE* Keys[]={s.C.Key_UP,s.C.Key_DOWN,s.C.Key_LEFT,s.C.Key_RIGHT,s.C.Key_FIRE1,s.C.Key_FIRE2,s.C.Key_FIRE3,
		s.C.DIKey_UP,s.C.DIKey_DOWN,s.C.DIKey_LEFT,s.C.DIKey_RIGHT,s.C.DIKey_FIRE1,s.C.DIKey_FIRE2,s.C.DIKey_FIRE3};
	for(int k=0;k<14*4;k++)
		CHECK(Keys[k/4][k%4]==k+1);

	for(int b=0;b<18;b++)
		CHECK(s.GO.BonusRepart[b]==b+1);
	for(int p=0;p<8;p++)
		CHECK(s.GO.StartPos[p]==p+1);
	CHECK((s.GO.NBBOMB==9)&&(s.GO.NBBLAST==10)&&(s.GO.BLOC_COND==11)&&(s.GO.SIMULBOMB==12));
	CHECK((s.GO.NBMINE==5)&&(s.GO.MORTPNT==6)&&(s.GO.AKPNT==7));
	CHECK((s.GO.RETNUCL==301)&&(s.GO.DISPRETNUCL==302)&&(s.GO.CANREV==303)&&(s.GO.REV_TOUT==304));
	CHECK((s.GO.MCH_TOUT==305)&&(s.GO.SDDEATH_TOUT==306)&&(s.GO.BOTLEVEL==307)&&(s.GO.TEAMPLAY==308));
	CHECK((s.GO.TEAM1==RED_TEAM)&&(s.GO.TEAM2==BLUE_TEAM)&&(s.GO.TEAM3==VOID_TEAM)&&(s.GO.TEAM4==RED_TEAM));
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
	WriteFile("Configs\\a.cfg",std::string(sizeof(struct SETTINGS),'x'));
	strcpy(szCurConfig,"mine");
	const struct SETTINGS Before=Settings;
	bWarned=FALSE;
	CHECK(RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,SelectDamagedConfig)==0); //Still open for Cancel
	CHECK(bWarned);
	CHECK(memcmp(&Settings,&Before,sizeof(Before))==0);
	CHECK(strcmp(szCurConfig,"mine")==0);
	_chdir(szTestDir);
	WriteConfig("Configs\\a.cfg",Settings);
	RunDialog(IDD_CONFIGS,(DLGPROC)DlgProcConfigs,SelectSecondConfig);
	CHECK(strcmp(szCurConfig,"a")==0);
	_chdir(szConfigDir);
	remove("a.cfg");
}

static void TestResetInPause(void)
{
	SetPause();
	Sleep(100);
	ResetGame();
	ResetPause();
	CHECK(TickCount()-GameStartTime<50);
}

static void TestLastDirection(void)
{
	MoveTo(1,5,5);
	Bombers[1].CmdCtrl=0;
	LastXDir[0]=V;
	LastYDir[0]=0;
	LastXDir[1]=0;
	LastYDir[1]=V;
	DeplaceBomber(1,V,V);
	LastXDir[0]=LastYDir[1]=0;
	CHECK((Bombers[1].X>5*32+16)&&(Bombers[1].Y==5*32+16));
}

static void TestScoresAfterDemo(void)
{
	remove(szScoreFile);
	InitDemoSession();
	FillScores();
	ShowScores();
	CHECK(GetFileLength(szScoreFile)==0);

	bDemoMode=FALSE;
	FillScores();
	ShowScores();
	CHECK(GetFileLength(szScoreFile)==4+MAX_SCORES*sizeof(struct ScoreRecord));
	remove(szScoreFile);
}

static void AddScore(int s,const char* szName,DWORD Frag,DWORD AK,DWORD Parties)
{
	Score[s].bSet=TRUE;
	strcpy(Score[s].Nom,szName);
	Score[s].Frag=Frag;
	Score[s].AK=AK;
	Score[s].Parties=Parties;
}

static std::string ReadWholeFile(const char* szFile)
{
	std::ifstream F(szFile,std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(F),std::istreambuf_iterator<char>());
}

//Two sessions give the file that the game wrote in December 2026
static void TestScoreFileBytes(void)
{
	remove(szScoreFile);
	AddScore(0,"Player 1",300,20,100);
	AddScore(1,"\xC9milie",0x01020304,0x05060708,0x090a0b0c);
	AddScore(2,"a name of thirty-one characters",2,1,3);
	ShowScores();
	AddScore(0,"Player 1",7,5,1);
	AddScore(1,"",0,0,1);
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
	Bombs[Num][b].Etat=B_PLAYING;
	Bombs[Num][b].NSpr=BB_MINESPR+1;
	Bombs[Num][b].BSpr=BB_MINESPR;
	Bombs[Num][b].Sens=4;
	Bombs[Num][b].X=x;
	Bombs[Num][b].Y=y;
	Blocs[x][y].Blocked|=BLOCKED_BY_BOMB;
	UpdateBombCount();
}

static void TestManyMines(void)
{
	MoveTo(1,5,5);
	LayMine(0,20,7,5);
	ProcheMine(1);
	CHECK(Bombs[0][20].Etat==B_DISABLED);
}

static void TestMineRange(void)
{
	const int DX[]={1,-1,0,0};
	const int DY[]={0,0,1,-1};
	Blocs[8][7].Blocked=BLOCKED_BY_BOMB; //The mine itself
	for(int d=0;d<4;d++)
	{
		CHECK(DirectDist(8,7,8,7)==0);
		for(int r=1;r<=6;r++)
			CHECK(DirectDist(8+r*DX[d],7+r*DY[d],8,7)==r);
		//Something between the two
		for(int o=1;o<4;o++)
		{
			Blocs[8+o*DX[d]][7+o*DY[d]].Type=TILE_WALL;
			CHECK(DirectDist(8+4*DX[d],7+4*DY[d],8,7)==MAX_DIST);
			Blocs[8+o*DX[d]][7+o*DY[d]].Type=TILE_FLOOR;
		}
	}
}

static void LayBomb(int Num,int b,int x,int y,int Spr,int Blast)
{
	Bombs[Num][b].Etat=B_PLAYING;
	Bombs[Num][b].BSpr=Bombs[Num][b].NSpr=Spr;
	Bombs[Num][b].X=x;
	Bombs[Num][b].Y=y;
	Bombs[Num][b].Blast=Blast;
	Bombs[Num][b].LastGTC=0;
	Blocs[x][y].Blocked|=BLOCKED_BY_BOMB;
	UpdateBombCount();
}

static void TestBombCluster(void)
{
	const int SIDE=7;
	for(int b=0;b<SIDE*SIDE;b++)
		LayBomb(0,b,5+b%SIDE,5+b/SIDE,b==0?BB_RETSPR:BB_STDSPR,3);
	GenereCase(0);
	const DWORD Start=TickCount();
	FaitExploser(0,0);
	CHECK(TickCount()-Start<100);
	for(int c=0;c<SIDE*SIDE;c++)
		CHECK(Case[5+c%SIDE][5+c/SIDE].Blast&&Case[5+c%SIDE][5+c/SIDE].Bombe);
	CHECK(Case[2][5].Blast&&!Case[1][5].Blast&&Case[14][11].Blast&&!Case[15][11].Blast);
}

//The second bomb is of another player, and a wall stops it below
static void TestBombChain(void)
{
	LayBomb(0,0,5,5,BB_RETSPR,2);
	LayBomb(1,0,7,5,BB_STDSPR,1);
	Blocs[7][6].Type=TILE_WALL;
	GenereCase(0);
	FaitExploser(0,0);
	int NbBlasts=0;
	for(int x=0;x<20;x++)
		for(int y=0;y<15;y++)
			NbBlasts+=Case[x][y].Blast!=0;
	CHECK(NbBlasts==8+4); //7,6 is counted: the wall itself is hit
	CHECK((Case[8][5].BlastOwner==1)&&(Case[3][5].BlastOwner==0));
}

static void TestBotTargets(void)
{
	MoveTo(0,15,12);
	MoveTo(1,5,5);
	Bombers[0].Blast=3;
	Blocs[4][5].Type=TILE_WALL;
	for(int Team=0;Team<2;Team++)
	{
		Settings.GO.TEAMPLAY=Team;
		Bombers[0].Team=Team?RED_TEAM:VOID_TEAM;
		Bombers[1].Team=Team?BLUE_TEAM:VOID_TEAM;
		GenereCase(0);
		CHECK(Case[5][5].PoseBombe&&Case[6][5].PoseBombe&&Case[8][5].PoseBombe);
		CHECK(!Case[9][5].PoseBombe&&!Case[3][5].PoseBombe);
		CHECK(Case[5][2].PoseBombe&&!Case[5][1].PoseBombe);
		CHECK(Case[5][8].PoseBombe&&!Case[5][9].PoseBombe);
	}

	//Not for a player of its own team
	Bombers[1].Team=RED_TEAM;
	GenereCase(0);
	CHECK(!Case[6][5].PoseBombe);
}

static void TestBotSparesItself(void)
{
	MoveTo(0,5,5);
	MoveTo(1,7,5);
	LayBomb(0,0,6,5,BB_RETSPR,2);
	Settings.GO.TEAMPLAY=TRUE;
	Bombers[0].Team=RED_TEAM;
	Bombers[1].Team=BLUE_TEAM;
	GenereCase(0);
	CHECK(PeutFaireExploser(0)); //3 points for the enemy, 1 lost
	Bombers[1].Team=RED_TEAM;
	GenereCase(0);
	CHECK(!PeutFaireExploser(0));
}

static void TestRandomMove(void)
{
	int NbOther=0;
	MoveTo(0,5,5);
	EraseData(5,5);
	for(int t=0;t<50;t++)
	{
		bAleat[0]=FALSE;
		LastXAleat[0]=1;
		LastYAleat[0]=0;
		LastTickAleat[0]=TickCount();
		BougeAleat(0,5,5,4);
		NbOther+=(LastXAleat[0]!=1);
	}
	CHECK(NbOther>0);

	//The direction is kept once the bot wanders
	LastXAleat[0]=1;
	LastYAleat[0]=0;
	LastTickAleat[0]=TickCount();
	BougeAleat(0,5,5,4);
	CHECK((LastXAleat[0]==1)&&(LastYAleat[0]==0));
	ResetIA();
}

static void WriteBitmap(const char* szFile,int Side=1)
{
	BITMAPFILEHEADER File;
	BITMAPINFOHEADER Info;
	memset(&File,0,sizeof(File));
	memset(&Info,0,sizeof(Info));
	File.bfType='B'|('M'<<8);
	File.bfOffBits=sizeof(File)+sizeof(Info);
	const std::string Bits((Side*3+3)/4*4*Side,'\0');
	File.bfSize=File.bfOffBits+Bits.size();
	Info.biSize=sizeof(Info);
	Info.biWidth=Info.biHeight=Side;
	Info.biPlanes=1;
	Info.biBitCount=24;
	WriteFile(szFile,std::string((char*)&File,sizeof(File))+std::string((char*)&Info,sizeof(Info))+Bits);
}

static size_t GetFreeAddresses(void)
{
	size_t Free=0;
	MEMORY_BASIC_INFORMATION Info;
	for(char* ptr=0;VirtualQuery(ptr,&Info,sizeof(Info))!=0;ptr+=Info.RegionSize)
		if(Info.State==MEM_FREE)
			Free+=Info.RegionSize;
	return Free;
}

static void TestBitmapFreed(void)
{
	static FakeSurface Sprites;
	Sprites.Init(16,16,32,16*4);
	WriteBitmap("test.bmp",1000); //3 MB
	CHECK(DDReLoadBitmap(&Sprites,".\\test.bmp")==DD_OK);
	const size_t Before=GetFreeAddresses();
	for(int b=0;b<20;b++)
		CHECK(DDReLoadBitmap(&Sprites,".\\test.bmp")==DD_OK);
	CHECK(GetFreeAddresses()+10000000>Before);
	remove("test.bmp");
}

static FakeDDraw DDraw;

static void InitFakeDDraw(void)
{
	Settings.DBGMODE=Settings.USEFLIP=FALSE;
	DDraw.Surface.Init(640,480,32,640*4);
	DDraw.Caps.clear();
	DDraw.dwRefreshRate=75;
	lpDD=&DDraw;
	InitDDraw();
}

static void TestRefreshRate(void)
{
	InitFakeDDraw();
	CHECK(RefreshRate==75);
}

static void TestSpriteMemory(void)
{
	const int SPRITES=2; //After the screen and its back buffer
	Settings.SPRVIDEO=FALSE;
	InitFakeDDraw();
	CHECK(DDraw.Caps[SPRITES]==(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_SYSTEMMEMORY));
	Settings.SPRVIDEO=TRUE;
	InitFakeDDraw();
	CHECK(DDraw.Caps[SPRITES]==DDSCAPS_OFFSCREENPLAIN);
}

static void TestSpriteBits(void)
{
	const int SIDE=512,PITCH=SIDE*4+32;
	static FakeSurface Sprites;
	WriteBitmap("Sprites.bmp");
	lpDDSPrimary=&DDraw.Surface;
	lpDDSprites=&Sprites;
	Settings.DBGMODE=TRUE;
	Settings.Depth=32;

	Sprites.Init(SIDE,SIDE,32,PITCH);
	DDraw.Surface.Init(640,480,32,640*4);
	LoadSprites();
	const BYTE* pLastLine=&Sprites.Bits[(SIDE-1)*PITCH];
	CHECK((Sprites.Bits[3]==0)&&(Sprites.Bits[2]==0xff));
	CHECK((pLastLine[SIDE*4-1]==0)&&(pLastLine[SIDE*4+3]==0xff));

	//A window on a 16-bit screen
	Sprites.Init(SIDE,SIDE,16,SIDE*2);
	DDraw.Surface.Init(640,480,16,640*2);
	LoadSprites();
	CHECK(Sprites.Bits==std::vector<BYTE>(SIDE*SIDE*2,0xff));

	Sprites.Init(SIDE,SIDE,32,PITCH);
	Sprites.hrLock=DDERR_SURFACELOST;
	LoadSprites();
	CHECK(Sprites.Bits[3]==0xff);
	remove("Sprites.bmp");
}

static void TestBlastRedraw(void)
{
	Blasts[1][0].Etat=B_PLAYING;
	Blasts[1][0].Type=TILE_CRATE;
	Blasts[1][0].X=7;
	Blasts[1][0].Y=8;
	Blasts[1][0].TOut=1;
	Blasts[1][0].LastGTC=TickCount()-10000;
	UpdateBlastCount();
	memset(bUpdateCase,0,sizeof(bUpdateCase));
	GereBlasts();
	CHECK(Blasts[1][0].Etat==B_DISABLED);
	CHECK((bUpdateCase[7][8]!=0)&&(bUpdateCase[1][0]==0));
}

static void TestMessagesMoveUp(void)
{
	DDraw.Surface.Init(640,480,32,640*4);
	lpDDSBack=&DDraw.Surface;
	for(int m=0;m<4;m++)
		AddMessage("text",m==0?10:100000,0);
	AffMessage();
	Sleep(50);
	memset(bUpdateRow,0,sizeof(bUpdateRow));
	AffMessage();
	CHECK(!txtMsg[0].Valide&&txtMsg[3].Valide);
	CHECK((bUpdateRow[0]!=0)&&(bUpdateRow[1]!=0));
}

static void TestChatOnLostScreen(void)
{
	DDraw.Surface.Init(640,480,32,640*4);
	DDraw.Surface.hrGetDC=DDERR_SURFACELOST;
	lpDDSBack=&DDraw.Surface;
	bChat=TRUE;
	ShowChatText();
	CHECK(DDraw.Surface.NbReleasedDC==0);
	DDraw.Surface.hrGetDC=DD_OK;
	ShowChatText();
	CHECK(DDraw.Surface.NbReleasedDC==1);
	bChat=FALSE;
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
	_chdir(szTestDir);
	MakeMap("m",Floor+"\n.1");
	LoadMapFile("m");
	CHECK(Blocs[1][1].Type==TILE_WALL);
	CHECK((Settings.GO.StartPos[0]==0)&&(Settings.GO.StartPos[1]==0));
	CHECK((strstr(txtMsg[0].Text,"m\\BMap.txt")!=NULL)&&!txtMsg[1].Valide); //Told once

	HDC hDC=CreateCompatibleDC(NULL);
	Settings.GO.StartPos[0]=5;
	DrawMapPreview(hDC,"m");
	CHECK(Settings.GO.StartPos[0]==0);
	DeleteDC(hDC);

	_chdir(szTestDir);
	RemoveMap("m");
}

static LONG GetFontWeight(HDC hDC)
{
	TEXTMETRIC tm;
	GetTextMetrics(hDC,&tm);
	return tm.tmWeight;
}

static void TestFonts(void)
{
	InitFakeDDraw(); //Full screen
	CHECK((DEFAULT_FONT>=0)&&(DEFAULT_SCORE_FONT>=0));
	HDC hDC=CreateCompatibleDC(NULL);
	HGDIOBJ hSystemFont=GetCurrentObject(hDC,OBJ_FONT);
	for(int t=0;t<3;t++)
	{
		AttachFont(hDC,DEFAULT_FONT);
		CHECK(GetFontWeight(hDC)>=FW_BOLD);
		AttachFont(hDC,DEFAULT_SCORE_FONT);
		CHECK(GetFontWeight(hDC)>=FW_BOLD);
	}
	HGDIOBJ hFont=GetCurrentObject(hDC,OBJ_FONT);
	SelectObject(hDC,hSystemFont);
	CHECK(GetObjectType(hFont)==OBJ_FONT);
	DeleteFont(DEFAULT_SCORE_FONT);
	DeleteFont(DEFAULT_FONT);
	CHECK(GetObjectType(hFont)!=OBJ_FONT);
	DeleteDC(hDC);
}

static void TestSoundsInLoop(void)
{
	const char* Files[]={"Bomber.wav","Beep.wav","Explosion.wav","Bonus.wav","Vache.wav","Mort.wav","Suicide.wav","Teleport.wav"};
	int f;
	InitFileSystem();
	for(f=0;f<8;f++)
		WriteFile(Files[f],"");
	for(int Dup=0;Dup<2;Dup++)
	{
		Settings.DUPSBUFF=Dup;
		i=0;
		InitDSound();
		CHECK(i==0);
	}
	for(f=0;f<8;f++)
		remove(Files[f]);
}

static void CreateThenCancel(HWND hDlg)
{
	CreateNewConfigFile("other");
	strcpy(szCurConfig,"other"); //As the dialog for the name does
	Click(hDlg,IDCANCEL);
}

static void OpenManager(HWND hDlg)
{
	TmpGO.NBMINE=5; //As the rules dialog does
	strcpy(TmpTM.F1TxtMsg,"new");
	NextStep(CreateThenCancel,20);
	Click(hDlg,IDB_CFGMGR);
	CHECK((TmpGO.NBMINE==5)&&(strcmp(TmpTM.F1TxtMsg,"new")==0));
	CHECK(strcmp(szCurConfig,"mine")==0);
	Click(hDlg,IDCANCEL);
}

static void ChooseThenCancelOptions(HWND hDlg)
{
	TmpGO.NBMINE=7; //The manager saves it in "mine"
	NextStep(SelectSecondConfig,20);
	Click(hDlg,IDB_CFGMGR);
	CHECK(strcmp(szCurConfig,"mine")!=0);
	Click(hDlg,IDCANCEL);
}

static void OpenOptions(HWND hDlg)
{
	NextStep(ChooseThenCancelOptions,20);
	Click(hDlg,IDB_OPTIONS);
	Click(hDlg,IDCANCEL);
}

static void TestCancelledOptions(void)
{
	strcpy(szCurConfig,"mine");
	SaveConfigFile("mine",&Settings);
	RunDialog(IDD_OPTIONS,(DLGPROC)DlgProcOptions,OpenManager);

	_chdir(szConfigDir);
	remove("other.cfg");
	CreateNewConfigFile("a");
	const int NbMine=Settings.GO.NBMINE;
	CHECK(NbMine!=7);
	RunDialog(IDD_START,(DLGPROC)DlgProcStart,OpenOptions);
	CHECK(strcmp(szCurConfig,"mine")==0);
	struct SETTINGS Loaded;
	CHECK(LoadConfigFile("mine",&Loaded)&&(Loaded.GO.NBMINE==NbMine));

	_chdir(szConfigDir);
	remove("a.cfg");
	remove("mine.cfg");
	_chdir(szWorkingDirectory);
	remove("Bomber.");
	remove("Bomber.dat");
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

static void PressA(HWND)
{
	BYTE Keys[256];
	memset(Keys,0,sizeof(Keys));
	Keys['A']=0x80;
	SetKeyboardState(Keys);
	NextStep(GiveUp,2000);
}

static void PressMouse(HWND)
{
	BYTE Keys[256];
	memset(Keys,0,sizeof(Keys));
	Keys[VK_LBUTTON]=0x80;
	SetKeyboardState(Keys);
	NextStep(PressA,500);
}

static void TestMouseIsNoKey(void)
{
	const int Result=RunDialog(IDD_PRESSKEY,(DLGPROC)DlgProcPressKey,PressMouse);
	BYTE Keys[256];
	memset(Keys,0,sizeof(Keys));
	SetKeyboardState(Keys);
	CHECK(((Result>>8)&0xff)=='A');
}

static void StartDemo(HWND hDlg)
{
	CHECK(GetObjectType(hBmpLogo)==OBJ_BITMAP);
	CHECK((HBITMAP)SendDlgItemMessage(hDlg,IDC_LOGO,STM_GETIMAGE,IMAGE_BITMAP,0)==hBmpLogo);
	SendMessage(hDlg,WM_TIMER,1,0);
}

static void TestLogoFreed(void)
{
	hInst=GetModuleHandle(NULL);
	CHECK(RunDialog(IDD_START,(DLGPROC)DlgProcStart,StartDemo)==2);
	CHECK(GetObjectType(hBmpLogo)==0);
	CHECK(RunDialog(IDD_START,(DLGPROC)DlgProcStart,Cancel)==-1);
	CHECK(GetObjectType(hBmpLogo)==0);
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

	_chdir(szConfigDir);
	remove("a.cfg");
	_chdir(szTestDir);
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
	EnumAll();
	CHECK((hFindMap==0)&&(hFind==0)&&(hFindConfig==0));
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
			_chdir(szTestDir);
		}
		sprintf(szName,"n%d",n);
		MakeMap(szName,"");
		_mkdir((std::string("Skins\\")+szName).c_str());
		WriteFile((std::string("Configs\\")+szName+".cfg").c_str(),"");
	}
	_chdir(szTestDir);
	for(n=0;n<70;n++)
	{
		sprintf(szName,"n%d",n);
		RemoveMap(szName);
		_rmdir((std::string("Skins\\")+szName).c_str());
		remove((std::string("Configs\\")+szName+".cfg").c_str());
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
	SetFolders(szTestDir);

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
	RUN(TestLongNames);
	RUN(TestNoVoiceOption);
	RUN(TestLongConfigName);
	RUN(TestDedicatedVSync);
	RUN(TestCommandLine);
	RUN(TestNameOfNextSession);
	RUN(TestConfigOption);
	RUN(TestNewConfig);
	RUN(TestInvalidConfig);
	RUN(TestOldConfig);
	RUN(TestDamagedConfigChosen);
	RUN(TestResetInPause);
	RUN(TestLastDirection);
	RUN(TestScoresAfterDemo);
	RUN(TestScoreFileBytes);
	RUN(TestDamagedScores);
	RUN(TestScoresNotWritable);
	RUN(TestRandomMapWithoutMaps);
	RUN(TestManyMines);
	RUN(TestMineRange);
	RUN(TestBombCluster);
	RUN(TestBombChain);
	RUN(TestBotTargets);
	RUN(TestBotSparesItself);
	RUN(TestRandomMove);
	RUN(TestBitmapFreed);
	RUN(TestRefreshRate);
	RUN(TestSpriteMemory);
	RUN(TestSpriteBits);
	RUN(TestBlastRedraw);
	RUN(TestMessagesMoveUp);
	RUN(TestChatOnLostScreen);
	RUN(TestMapFiles);
	RUN(TestFonts);
	RUN(TestSoundsInLoop);
	RUN(TestCancelledOptions);
	RUN(TestNoSessionChosen);
	RUN(TestLostSession);
	RUN(TestMouseIsNoKey);
	RUN(TestLogoFreed);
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
