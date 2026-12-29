#include "general.h"
#include "bomber.h"
#include "multi.h"
#include "debug.h"
#include "check.h"
#include "fakedplay.h"

extern LPDIRECTPLAY4A lpDP;
extern struct SETTINGS Settings;
extern struct Bomber Bombers[MAX_PLAYERS];
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern struct Bloc Blocs[20][15];
extern struct Bomb Bombs[MAX_PLAYERS][TOT_BOMB];
extern struct Blast Blasts[MAX_PLAYERS][TOT_BLAST];
extern struct TEXTMESSAGE txtMsg[TOT_TXTMSG];
extern BOOL bConnected,bSpectator,bDedicated,IsHost;
extern DPID SpectatorID,MulticastID,OtherGrp;
extern int NumPlayers;
extern char szWorkingDirectory[BMAX_PATH];
extern BOOL bConsole;

const DPID FIRST_DPID=100;
const DPID SPECTATOR_DPID=200;
const DPID UNKNOWN_DPID=999;

static FakeDPlay DP;
static char szTestDir[BMAX_PATH];

//Players 0..NbLocals-1 are on this computer, the others are remote
static void Join(int NbLocals,int NbRemotes)
{
	DP.Players.clear();
	NumPlayers=NbLocals+NbRemotes;
	for(int p=0;p<NumPlayers;p++)
	{
		InitBomber(p);
		Bombers[p].Etat=B_PLAYING;
		BCtrl[p].dpid=FIRST_DPID+p;
		BCtrl[p].cl_id=p;
		BCtrl[p].Connected=B_PLAYING;
		BCtrl[p].Control=p<NbLocals?CTRL_KB:CTRL_NET;
		FakePlayer pl={FIRST_DPID+p,p<NbLocals?DPPLAYER_LOCAL:0,"",""};
		DP.Players.push_back(pl);
	}
}

static void Setup(void)
{
	_chdir(szTestDir);
	SetDefaultOptions(&Settings);
	Settings.ENABLESON=FALSE;
	DP.Clear();
	lpDP=&DP;
	bConnected=TRUE;
	bSpectator=bDedicated=IsHost=FALSE;
	SpectatorID=MulticastID=OtherGrp=0;
	memset(Bombs,0,sizeof(Bombs));
	memset(Blasts,0,sizeof(Blasts));
	memset(Blocs,0,sizeof(Blocs));
	memset(txtMsg,0,sizeof(txtMsg));
	for(int x=0;x<20;x++)
		for(int y=0;y<15;y++)
			Blocs[x][y].Type=SOL;
	Join(1,1);
}

//Same layout as the integers the game writes in its messages
static std::string Int(int v)
{
	return std::string((char*)&v,sizeof(v));
}

static std::string Text(char Msg,const std::string& Header,const std::string& s)
{
	return std::string(1,Msg)+Header+s+std::string(1,'\0');
}

//Player 1, remote, sends a message to player 0, local
static int Receive(const std::string& Data)
{
	DP.Push(BCtrl[1].dpid,BCtrl[0].dpid,Data);
	return ReceiveGameMessage(-1,-1);
}

//This computer relays the messages of the other players
static void HostMulticast(void)
{
	IsHost=TRUE;
	MulticastID=BCtrl[0].dpid;
}

//What a client sends to the relay, for one player or for all of them
static std::string Relayed(DPID idTo,const std::string& Data)
{
	return std::string(1,MSG_DOMULTICAST)+Int(Data.size())+Int(idTo)+Data;
}

//DirectPlay itself tells player 0 about something
static int ReceiveSystem(const void* lpMsg,DWORD dwSize)
{
	DP.Push(DPID_SYSMSG,BCtrl[0].dpid,std::string((const char*)lpMsg,dwSize));
	return ReceiveGameMessage(0,-1);
}

static BOOL Exists(const char* szFile)
{
	return GetFileAttributes(szFile)!=INVALID_FILE_ATTRIBUTES;
}

static void WriteAll(const char* szFile,const std::string& Data)
{
	FILE* F=fopen(szFile,"wb");
	fwrite(Data.data(),1,Data.size(),F);
	fclose(F);
}

//The answer shows whether the game looked for the file: none of them exists
static BOOL IsPathAccepted(const char* szPath)
{
	DP.Sent.clear();
	Receive(Text(MSG_FILENAME,Int(1),szPath));
	CHECK(DP.Sent.size()==1);
	return DP.CountSent(MSG_FILEREQUEST)==1;
}

static void TestReceivedPaths(void)
{
	CHECK(IsPathAccepted("Skins\\a\\b.bmp"));
	CHECK(IsPathAccepted("Skins\\con man\\\351t\351.WAV"));
	CHECK(IsPathAccepted("Skins\\a\\read_me.txt"));

	CHECK(!IsPathAccepted(""));
	CHECK(!IsPathAccepted("b.bmp"));
	CHECK(!IsPathAccepted("Skins\\b.bmp"));
	CHECK(!IsPathAccepted("..\\Skins\\a\\b.bmp"));
	CHECK(!IsPathAccepted("C:\\a\\b.bmp"));
	CHECK(!IsPathAccepted("\\\\host\\share\\b.bmp"));
	CHECK(!IsPathAccepted("Skins\\..\\b.bmp"));
	CHECK(!IsPathAccepted("Skins\\. \\b.bmp"));
	CHECK(!IsPathAccepted("Skins\\a\\..\\..\\b.bmp"));
	CHECK(!IsPathAccepted("Skins\\a/../../b.bmp"));
	CHECK(!IsPathAccepted("Skins\\a\\b.bmp:s.bmp"));
	CHECK(!IsPathAccepted("Skins\\a\\b.bmp "));
	CHECK(!IsPathAccepted("Skins\\a\\con.bmp"));
	CHECK(!IsPathAccepted("Skins\\a\\Lpt1 .bmp"));
	CHECK(!IsPathAccepted("Skins\\a\\b.dll"));
}

static void TestReceivedFilesStayInSkins(void)
{
	WriteAll("victim.bmp","old");
	Receive(Text(MSG_STARTFILE,Int(1),"Skins\\..\\victim.bmp"));
	CHECK(Exists("victim.bmp"));
	remove("victim.bmp");

	Receive(Text(MSG_CREATEDIR,"","evil"));
	CHECK(!Exists("evil"));
	Receive(Text(MSG_CREATEDIR,"","Skins\\new"));
	CHECK(Exists("Skins\\new"));
	_rmdir("evil");
	_rmdir("Skins\\new");

	Settings.TELCLNT=FALSE;
	Receive(Text(MSG_CREATEDIR,"","Skins\\new"));
	CHECK(!Exists("Skins\\new"));
	_rmdir("Skins\\new");
}

static void TestLongTexts(void)
{
	std::string Long(1000,'x');
	Receive(Text(MSG_CHAT,"",Long));
	CHECK(txtMsg[0].Valide);
	CHECK(strlen(txtMsg[0].Text)==BMAX_PATH-1);
	CHECK(!txtMsg[1].Valide);

	DPCHAT Chat;
	memset(&Chat,0,sizeof(Chat));
	Chat.dwSize=sizeof(Chat);
	Chat.lpszMessageA=(char*)Long.c_str();
	DPMSG_CHAT Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_CHAT;
	Msg.idFromPlayer=BCtrl[1].dpid;
	Msg.lpChat=&Chat;
	ReceiveSystem(&Msg,sizeof(Msg));
	CHECK(txtMsg[1].Valide);
	CHECK(strlen(txtMsg[1].Text)==BMAX_PATH-1);

	Chat.lpszMessageA=NULL;
	ReceiveSystem(&Msg,sizeof(Msg));
	Msg.lpChat=NULL;
	ReceiveSystem(&Msg,sizeof(Msg));
	CHECK(!txtMsg[2].Valide);

	bConsole=TRUE;
	OutFileEx2("%s",Long.c_str());
	bConsole=FALSE;
	remove("debug.txt");
}

static void TestRelaySizes(void)
{
	HostMulticast();
	std::string Chat=Text(MSG_CHAT,"","hello");
	Receive(Relayed(DPID_ALLPLAYERS,Chat));
	CHECK(DP.CountSent(MSG_MULTICASTMSG)==1);
	CHECK((DP.Sent.size()==1)&&(DP.Sent[0].Data==std::string(1,MSG_MULTICASTMSG)+Int(BCtrl[1].dpid)+Chat));
	CHECK(txtMsg[0].Valide);

	DP.Sent.clear();
	std::string Header=std::string(1,MSG_DOMULTICAST)+Int(0x1000);
	Receive(Header+Int(DPID_ALLPLAYERS)+Chat);
	Receive(Header+Int(FIRST_DPID+3)+Chat);
	Receive(Header);
	Receive(Relayed(DPID_ALLPLAYERS,Header+Int(FIRST_DPID+3)+Chat));
	Receive(Relayed(DPID_ALLPLAYERS,""));
	for(size_t s=0;s<DP.Sent.size();s++)
		CHECK(DP.Sent[s].Data.size()<0x100);
	CHECK(!txtMsg[1].Valide);

	DP.Push(UNKNOWN_DPID,BCtrl[0].dpid,Relayed(DPID_ALLPLAYERS,std::string(1,MSG_PLAY)));
	ReceiveGameMessage(-1,-1);
}

int main(void)
{
	InitChecks();
	_mkdir("net_test.tmp");
	_chdir("net_test.tmp");
	_mkdir("Skins");
	_getcwd(szTestDir,BMAX_PATH);
	sprintf(szWorkingDirectory,"%s\\",szTestDir);

	RUN(TestReceivedPaths);
	RUN(TestReceivedFilesStayInSkins);

	RUN(TestLongTexts);
	RUN(TestRelaySizes);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
