#include "general.h"
#include "bomber.h"
#include "core/bonus.h"
#include "core/keyboard.h"
#include "core/suddendeath.h"
#include "core/walk.h"
#include "multi.h"
#include "debug.h"
#include "check.h"
#include "fakedplay.h"
#include "core/text.h"
#include "heardsound.h"
#include "platform/sound.h"
#include "miniz.h"

extern LPDIRECTPLAY4A lpDP;
extern struct SETTINGS Settings;
extern struct ControlBomber BCtrl[MAX_PLAYERS];
extern struct TEXTMESSAGE txtMsg[TOT_TXTMSG];
extern BOOL bReset,bQuit;
extern BOOL bConnected,bSpectator,bDedicated,IsHost;
extern DPID MulticastGrp[MAX_PLAYERS];
extern DPID SpectatorID,MulticastID,OtherGrp;
extern BOOL bConsole;
extern char ChatText[BMAX_PATH];
extern int i;
extern BOOL Gar; //DirectPlay can guarantee delivery

BOOL FAR PASCAL EnumSessionsCallback(LPCDPSESSIONDESC2,LPDWORD,DWORD,LPVOID);

const DPID FIRST_DPID=100;
const DPID SPECTATOR_DPID=200;
const DPID UNKNOWN_DPID=999;
const int OLD_MSG_VOICE=100; //Older versions send it

static FakeDPlay DP;
static char szTestDir[MAX_PATH];

//Players 0..NbLocals-1 are on this computer, the others are remote
static void Join(int NbLocals,int NbRemotes)
{
	DP.Players.clear();
	NumPlayers=NbLocals+NbRemotes;
	for(int p=0;p<NumPlayers;p++)
	{
		InitBomber(p);
		Bombers[p].InGame=TRUE;
		BCtrl[p].dpid=FIRST_DPID+p;
		BCtrl[p].cl_id=p;
		BCtrl[p].Connected=B_PLAYING;
		BCtrl[p].Control=p<NbLocals?CTRL_KB:CTRL_NET;
		FakePlayer pl={FIRST_DPID+p,DWORD(p<NbLocals?DPPLAYER_LOCAL:0),"",""};
		DP.Players.push_back(pl);
	}
}

static void Setup(void)
{
	char szFolder[MAX_PATH];
	CHECK((_getcwd(szFolder,MAX_PATH)!=NULL)&&(strcmp(szFolder,szTestDir)==0)); //The game never changes it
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
			Blocs[x][y].Type=TILE_FLOOR;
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
	CHECK(IsPathAccepted("Skins\\con man\\été.WAV"));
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
	CHECK(!IsPathAccepted("Skins\\a\\com¹.bmp")); //A device of Windows, too
	CHECK(!IsPathAccepted("Skins\\a\\b.dll"));
	CHECK(!IsPathAccepted("Skins\\a\\\351t\351.bmp")); //Not UTF-8
	CHECK(!IsPathAccepted("Skins\\a\\\xc0\xae.bmp"));
}

static void TestReceivedFilesStayInSkins(void)
{
	WriteAll("victim.bmp","old");
	Receive(Text(MSG_STARTFILE,Int(1),"Skins\\..\\victim.bmp"));
	CHECK(Exists("victim.bmp"));
	remove("victim.bmp");

	Receive(Text(MSG_CREATEDIR,"","evil"));
	CHECK(!Exists("evil"));
	Receive(Text(MSG_CREATEDIR,"","Skins\\..\\evil"));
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

//Of another player: from an old version, cut in a letter, or made to harm
static void TestLettersOfTexts(void)
{
	Receive(Text(MSG_CHAT,"","\xC9t\xE9"));
	CHECK(strstr(txtMsg[0].Text,": Été")!=NULL);
	Receive(Text(MSG_CHAT,"","Été 日"));
	CHECK(strstr(txtMsg[1].Text,": Été 日")!=NULL);
	for(int m=0;m<2;m++)
	{
		std::string Long(m,'x');
		while(Long.size()<300)
			Long+="é";
		Receive(Text(MSG_CHAT,"",Long));
		CHECK(IsUtf8(txtMsg[2+m].Text)&&(strlen(txtMsg[2+m].Text)>=BMAX_PATH-2));
	}
	Receive(Text(MSG_CHAT,"","\xff\xfe\xc3"));
	CHECK(IsUtf8(txtMsg[4].Text));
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

//Everything a message may change
struct GameState
{
	struct Bomber Bombers[MAX_PLAYERS];
	struct ControlBomber BCtrl[MAX_PLAYERS];
	struct Bomb Bombs[MAX_PLAYERS][MAX_BOMBS];
	struct Tile Blocs[BOARD_WIDTH][BOARD_HEIGHT];
	struct SETTINGS Settings;
};

static void CopyState(struct GameState* pState)
{
	memset(pState,0,sizeof(*pState));
	memcpy(pState->Bombers,Bombers,sizeof(Bombers));
	memcpy(pState->BCtrl,BCtrl,sizeof(BCtrl));
	memcpy(pState->Bombs,Bombs,sizeof(Bombs));
	memcpy(pState->Blocs,Blocs,sizeof(Blocs));
	memcpy(&pState->Settings,&Settings,sizeof(Settings));
}

static struct GameState Before,After;

static BOOL IsIgnored(DPID idFrom,const std::string& Data)
{
	CopyState(&Before);
	DP.Push(idFrom,BCtrl[0].dpid,Data);
	int M=ReceiveGameMessage(-1,-1);
	CopyState(&After);
	return (M==MSG_INVALID)&&(memcmp(&Before,&After,sizeof(Before))==0)&&!txtMsg[0].Valide;
}

static std::string Bytes(int n,int b0,int b1=0,int b2=0,int b3=0)
{
	char b[4]={(char)b0,(char)b1,(char)b2,(char)b3};
	return std::string(b,n);
}

static std::string NewBomb(int Index,int X,int Y,int TOut)
{
	struct Bomb b;
	memset(&b,0,sizeof(b));
	b.X=X;
	b.Y=Y;
	b.PictureMs=TOut;
	b.InUse=TRUE;
	return Bytes(3,MSG_NEWBOMB,Index)+std::string((char*)&b,sizeof(b));
}

static std::string Update(int X,int Y,int Etat,int Sens,int Sprite)
{
	struct BomberUpdate u;
	memset(&u,0,sizeof(u));
	u.X=X;
	u.Y=Y;
	u.EtatSens=(Etat<<4)|Sens;
	u.Spritedxdy=Sprite<<4;
	return std::string(1,MSG_UPDATE)+std::string((char*)&u,sizeof(u));
}

static void TestBadNumbers(void)
{
	DPID Peer=BCtrl[1].dpid;
	CHECK(IsIgnored(Peer,Bytes(4,MSG_EXPBOMB,2,0,0)));
	CHECK(IsIgnored(Peer,Bytes(4,MSG_EXPBOMB,-1,0,0)));
	CHECK(IsIgnored(Peer,Bytes(3,MSG_BN_TELEPORT,20,0)));
	CHECK(IsIgnored(Peer,Bytes(3,MSG_BN_TELEPORT,0,15)));
	CHECK(IsIgnored(Peer,Bytes(3,MSG_BN_TELEPORT,-1,0)));
	CHECK(IsIgnored(Peer,Bytes(3,MSG_ERASEBONUS,20,0)));
	CHECK(IsIgnored(Peer,Bytes(3,MSG_ERASEBONUS,0,-1)));
	CHECK(IsIgnored(Peer,Bytes(4,MSG_BLOC,100,100,TILE_WALL)));
	CHECK(IsIgnored(Peer,Bytes(2,MSG_GETFRAG,2)));
	CHECK(IsIgnored(Peer,Bytes(2,MSG_GETFRAG,0x80)));
	CHECK(IsIgnored(Peer,NewBomb(-56,1,1,500)));
	CHECK(IsIgnored(Peer,NewBomb(MAX_BOMBS,1,1,500)));
	CHECK(IsIgnored(Peer,NewBomb(0,20,1,500)));
	CHECK(IsIgnored(Peer,NewBomb(0,1,15,500)));
	CHECK(IsIgnored(Peer,NewBomb(0,1,1,0)));
	CHECK(IsIgnored(Peer,Update(640,100,B_PLAYING,LOOK_DOWN,0)));
	CHECK(IsIgnored(Peer,Update(100,480,B_PLAYING,LOOK_DOWN,0)));
	CHECK(IsIgnored(Peer,Update(100,100,B_DISABLED,LOOK_DOWN,0)));
	CHECK(IsIgnored(Peer,Update(100,100,B_PLAYING,0,0)));
	CHECK(IsIgnored(Peer,Update(100,100,B_PLAYING,6,0)));
	CHECK(IsIgnored(Peer,Update(100,100,B_PLAYING,LOOK_DOWN,5)));

	//The effects of these bonuses only go to a player of this computer
	DP.Push(Peer,Peer,Bytes(2,MSG_BN_CRT)+Int(0));
	CHECK(ReceiveGameMessage(-1,-1)==MSG_INVALID);
	DP.Push(Peer,UNKNOWN_DPID,Bytes(2,MSG_BN_REVERSE)+Int(0));
	CHECK(ReceiveGameMessage(-1,-1)==MSG_INVALID);
}

static void TestShortMessages(void)
{
	for(int M=1;M<=OLD_MSG_VOICE;M++)
		Receive(std::string(1,(char)M));
	memset(txtMsg,0,sizeof(txtMsg));
	CHECK(IsIgnored(BCtrl[1].dpid,std::string(1,MSG_GAMEOPTIONS)));
	CHECK(IsIgnored(BCtrl[1].dpid,std::string(1,MSG_ALLBLOCS)));
	CHECK(IsIgnored(BCtrl[1].dpid,NewBomb(0,1,1,500).substr(0,10)));
	CHECK(IsIgnored(BCtrl[1].dpid,Update(100,100,B_PLAYING,LOOK_DOWN,0).substr(0,6)));
}

//From a player who still has voice chat, whatever size it announces
static void TestOldVoice(void)
{
	const int Sizes[]={0,100,101,-1};
	for(int s=0;s<4;s++)
	{
		const std::string Voice=Bytes(1,OLD_MSG_VOICE)+Int(Sizes[s])+std::string(100,'v');
		CopyState(&Before);
		Receive(Voice);
		CopyState(&After);
		CHECK(memcmp(&Before,&After,sizeof(Before))==0);
	}
	CHECK(!txtMsg[0].Valide&&DP.Sent.empty());

	Receive(Text(MSG_CHAT,"","hello"));
	CHECK(txtMsg[0].Valide);
}

static void TestUnknownSender(void)
{
	CHECK(IsIgnored(UNKNOWN_DPID,Text(MSG_CHAT,"","hello")));
	CHECK(IsIgnored(UNKNOWN_DPID,NewBomb(0,1,1,500)));
	CHECK(IsIgnored(UNKNOWN_DPID,Update(100,100,B_PLAYING,LOOK_DOWN,0)));
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(2,MSG_GETFRAG,0)));
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(1,MSG_GETAK)));
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(1,MSG_SNDFORME)+Int(0)));
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(1,MSG_PINGREPLY)+Int(0)));
	IsHost=TRUE;
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(1,MSG_RESETREADY)));
	CHECK(IsIgnored(UNKNOWN_DPID,Bytes(1,MSG_OTHERGROUP)+Int(0)));
	IsHost=FALSE;

	//A dedicated server is not a player, but it sends these
	MulticastID=SPECTATOR_DPID;
	DP.Push(SPECTATOR_DPID,BCtrl[0].dpid,Bytes(1,MSG_PING)+Int(0));
	CHECK(ReceiveGameMessage(-1,-1)==MSG_PING);
	DP.Push(SPECTATOR_DPID,BCtrl[0].dpid,Bytes(3,MSG_ERASEBONUS,19,14));
	CHECK(ReceiveGameMessage(-1,-1)==MSG_ERASEBONUS);
	DP.Push(SPECTATOR_DPID,BCtrl[0].dpid,Bytes(2,MSG_BN_REVERSE)+Int(0));
	CHECK(ReceiveGameMessage(-1,-1)==MSG_BN_REVERSE);
}

static void TestGoodMessages(void)
{
	Receive(NewBomb(3,19,14,500));
	CHECK(Bombs[1][3].InUse);
	CHECK(Blocs[19][14].Blocked==1);
	Receive(NewBomb(3,18,14,500));
	CHECK(Bombs[1][0].InUse&&(Bombs[1][0].X==18));
	Receive(Bytes(4,MSG_EXPBOMB,1,19,14));
	CHECK(!Bombs[1][3].InUse);

	Receive(Update(624,464,B_PLAYING,LOOK_DEAD,4));
	CHECK((Bombers[1].X==624)&&(Bombers[1].Y==464));
	CHECK((Bombers[1].Look==LOOK_DEAD)&&(Bombers[1].Sprite==4));

	Receive(Bytes(3,MSG_BN_TELEPORT,19,14));
	CHECK((Bombers[0].X==19*32+16)&&(Bombers[0].Y==14*32+16));
	Receive(Bytes(2,MSG_BN_CRT)+Int(0));
	CHECK(Bombers[0].FuseType==BOMB_SHORT);
	Receive(Bytes(4,MSG_BLOC,19,14,TILE_WALL));
	CHECK(Blocs[19][14].Type==TILE_WALL);
	Receive(Bytes(2,MSG_GETFRAG,0));
	CHECK(Bombers[0].Kills==1);
}

static void TestNoRoomForBomb(void)
{
	for(int b=0;b<MAX_BOMBS;b++)
		Bombs[1][b].InUse=TRUE;
	CopyState(&Before);
	Receive(NewBomb(0,1,1,500));
	CopyState(&After);
	CHECK(memcmp(&Before,&After,sizeof(Before))==0);
}

static void TestBadOptions(void)
{
	struct GameOptions GO=Settings.GO;
	GO.StartPos[0]=GO.StartPos[1]=255;
	GO.SIMULBOMB=255;
	GO.TEAM1=NUM_TEAMS+1;
	Receive(std::string(1,MSG_GAMEOPTIONS)+std::string((char*)&GO,sizeof(GO)));
	CHECK((Settings.GO.StartPos[0]==19)&&(Settings.GO.StartPos[1]==14));
	CHECK((Settings.GO.SIMULBOMB==50)&&(Settings.GO.TEAM1==VOID_TEAM));

	struct RemotePlayerData RD;
	memset(&RD,0,sizeof(RD));
	RD.Team=NUM_TEAMS+1;
	DPMSG_SETPLAYERORGROUPDATA Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_SETPLAYERORGROUPDATA;
	Msg.dwPlayerType=DPPLAYERTYPE_PLAYER;
	Msg.dpId=BCtrl[1].dpid;
	Msg.lpData=&RD;
	Msg.dwDataSize=sizeof(RD);
	ReceiveSystem(&Msg,sizeof(Msg));
	CHECK(Bombers[1].Team==VOID_TEAM);
	RD.Team=NUM_TEAMS;
	ReceiveSystem(&Msg,sizeof(Msg));
	CHECK(Bombers[1].Team==NUM_TEAMS);
}

//A computer joins the session with a new player
static void PlayerJoins(DPID dpid,const char* szName,void* lpData,DWORD dwDataSize)
{
	DPMSG_CREATEPLAYERORGROUP Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_CREATEPLAYERORGROUP;
	Msg.dwPlayerType=DPPLAYERTYPE_PLAYER;
	Msg.dpId=dpid;
	Msg.lpData=lpData;
	Msg.dwDataSize=dwDataSize;
	Msg.dpnName.lpszShortNameA=(char*)szName;
	ReceiveSystem(&Msg,sizeof(Msg));
}

static void TestJoiningPlayer(void)
{
	std::string LongName(100,'n');
	struct RemotePlayerData RD;
	memset(&RD,0,sizeof(RD));
	RD.Me=2;
	IsHost=TRUE;

	PlayerJoins(500,"no data",NULL,0);
	PlayerJoins(501,"short data",&RD,sizeof(RD)-1);
	CHECK(NumPlayers==2);
	CHECK((DP.Destroyed.size()==2)&&(DP.Destroyed[1]==501));

	Bombers[2].DX=77;
	PlayerJoins(502,LongName.c_str(),&RD,sizeof(RD));
	CHECK(NumPlayers==3);
	CHECK(strlen(Bombers[2].Name)==BMAX_NAME-1);
	CHECK(Bombers[2].DX==77);
	SetBomberName(2,(std::string(30,'n')+"é").c_str()); //Its second byte does not fit
	CHECK(Bombers[2].Name==std::string(30,'n'));
	PlayerJoins(503,NULL,&RD,sizeof(RD));
	CHECK(NumPlayers==4);
	CHECK(strlen(Bombers[3].Name)==0);

	DP.Destroyed.clear();
	PlayerJoins(504,"fifth",&RD,sizeof(RD));
	CHECK(NumPlayers==4);
	CHECK((DP.Destroyed.size()==1)&&(DP.Destroyed[0]==504));
}

static void AddRemote(DPID dpid,const char* szName,int Me)
{
	struct RemotePlayerData RD;
	memset(&RD,0,sizeof(RD));
	RD.Me=Me;
	RD.Frag=7;
	FakePlayer pl={dpid,0,szName,std::string((char*)&RD,sizeof(RD))};
	DP.Players.push_back(pl);
}

static void TestPlayersOfJoinedSession(void)
{
	DPSESSIONDESC2 Desc;
	memset(&Desc,0,sizeof(Desc));
	Desc.dwUser4=2;
	std::string LongName(100,'n');

	Join(0,0);
	AddRemote(500,LongName.c_str(),1);
	AddRemote(501,NULL,0);
	Bombers[1].DX=77;
	CHECK(LoadRemotePlayers(&Desc)==NULL);
	CHECK((BCtrl[1].dpid==500)&&(BCtrl[0].dpid==501)&&(Bombers[0].Kills==7));
	CHECK((strlen(Bombers[1].Name)==BMAX_NAME-1)&&(Bombers[1].DX==77));

	//Number 2 is the first of this computer's own players
	Join(0,0);
	AddRemote(500,"a",0);
	AddRemote(501,"b",2);
	CHECK(LoadRemotePlayers(&Desc)!=NULL);
	DP.Players.pop_back();
	AddRemote(501,"b",1000);
	CHECK(LoadRemotePlayers(&Desc)!=NULL);
	DP.Players.pop_back();
	AddRemote(501,"b",-1);
	CHECK(LoadRemotePlayers(&Desc)!=NULL);
	DP.Players[1].Data="x";
	CHECK(LoadRemotePlayers(&Desc)!=NULL);

	Join(0,0);
	for(int p=0;p<100;p++)
		AddRemote(500+p,"a",0);
	Desc.dwUser4=100;
	CHECK(LoadRemotePlayers(&Desc)!=NULL);
}

static std::string ReadAll(const char* szFile)
{
	std::string Data;
	char b[4096];
	size_t n;
	FILE* F=fopen(szFile,"rb");
	if(F==NULL)
		return "(no file)";
	while((n=fread(b,1,sizeof(b),F))>0)
		Data.append(b,n);
	fclose(F);
	return Data;
}

static std::string Pack(const std::string& Data)
{
	mz_ulong Size=mz_compressBound(Data.size());
	std::string Packed(Size,'\0');
	mz_compress((BYTE*)&Packed[0],&Size,(const BYTE*)Data.data(),Data.size());
	return Packed.substr(0,Size);
}

const char szReceived[]="Skins\\got\\a.bmp";

static void StartFile(int BlockSize)
{
	Receive(Text(MSG_STARTFILE,Int(BlockSize),szReceived));
}

static void EndFile(const std::string& Last,int PackedSize,int Size)
{
	Receive(std::string(1,MSG_ENDFILE)+Int(Last.size())+Int(PackedSize)+Int(Size)+Last);
}

//Sends Packed the way SendFile does
static void SendPacked(const std::string& Packed,int BlockSize,int Size)
{
	size_t p=0;
	StartFile(BlockSize);
	for(;p+BlockSize<=Packed.size();p+=BlockSize)
		Receive(std::string(1,MSG_FILEBLOCK)+Packed.substr(p,BlockSize));
	EndFile(Packed.substr(p),Packed.size(),Size);
}

static void TestReceivedFile(void)
{
	std::string Data;
	for(int c=0;c<20000;c++)
		Data+=(char)(c*c/7);
	std::string Packed=Pack(Data);
	_mkdir("Skins\\got");
	WriteAll(szReceived,"old");

	//Nothing replaces the file until all of the new one has arrived
	StartFile(256);
	Receive(std::string(1,MSG_FILEBLOCK)+Packed.substr(0,256));
	CHECK(ReadAll(szReceived)=="old");
	SendPacked(Packed.substr(0,Packed.size()-9),256,Data.size());
	CHECK(ReadAll(szReceived)=="old");
	SendPacked(Packed,256,Data.size()-1);
	CHECK(ReadAll(szReceived)=="old");
	SendPacked(Packed,256,Data.size()+1);
	CHECK(ReadAll(szReceived)=="old");

	//Sizes that are larger than what was sent
	StartFile(0x7fffffff);
	Receive(std::string(1,MSG_FILEBLOCK)+Packed.substr(0,256));
	Receive(std::string(1,MSG_ENDFILE)+Int(0x7fffffff)+Int(-1)+Int(-1));
	StartFile(256);
	EndFile("",-1,-1);
	CHECK(ReadAll(szReceived)=="old");

	SendPacked(Packed,256,Data.size());
	CHECK(ReadAll(szReceived)==Data);
	CHECK(remove(szReceived)==0);

	//The last message is empty. The file must be closed all the same
	SendPacked(Packed,Packed.size(),Data.size());
	CHECK(ReadAll(szReceived)==Data);
	CHECK(remove(szReceived)==0);

	SendPacked(Pack(""),256,0);
	CHECK(ReadAll(szReceived)=="");
	remove(szReceived);
	CHECK(_rmdir("Skins\\got")==0);
	CHECK(!Exists("Skins\\~recv.tmp"));

	//A complete file for a place outside of Skins
	WriteAll("victim.bmp","old");
	Packed=Pack("new");
	Receive(Text(MSG_STARTFILE,Int(256),"Skins\\..\\victim.bmp"));
	EndFile(Packed,Packed.size(),3);
	CHECK(ReadAll("victim.bmp")=="old");
	remove("victim.bmp");
}

//Windows can not convert them. None may end the game
static const char* const BROKEN_NAMES[]={"\xe9","\xc3","\xed\xa0\x80","\xff\xfe"};

static void TestBrokenFolders(void)
{
	for(const char* szName: BROKEN_NAMES)
	{
		Receive(Text(MSG_CREATEDIR,"",std::string("Skins\\")+szName));
		Receive(Text(MSG_LOADSKIN,"",szName));
	}
	CHECK(ListFolders("Skins/").empty()&&(Settings.szSelSkin[0]=='\0'));
}

static void TestBrokenFileNames(void)
{
	for(const std::string Name: BROKEN_NAMES)
	{
		CHECK(!IsPathAccepted(("Skins\\a\\"+Name+".bmp").c_str()));
		CHECK(!IsPathAccepted(("Skins\\"+Name+"\\b.bmp").c_str()));
	}
}

static void TestBrokenFiles(void)
{
	const std::string Packed=Pack("new");
	for(const std::string Name: BROKEN_NAMES)
	{
		Receive(Text(MSG_STARTFILE,Int(256),"Skins\\a\\"+Name+".bmp"));
		EndFile(Packed,Packed.size(),3);
	}
	CHECK(ListFiles("Skins/").empty());
}

//The line that the session list shows
static std::string SessionLine(const char* szName,DWORD dwNumber)
{
	HWND hDlg=CreateWindow("STATIC","",0,0,0,1,1,NULL,NULL,NULL,NULL);
	CreateWindow("LISTBOX","",WS_CHILD,0,0,1,1,hDlg,(HMENU)IDC_SESSIONLIST,NULL,NULL);
	DPSESSIONDESC2 Desc;
	memset(&Desc,0,sizeof(Desc));
	Desc.lpszSessionNameA=(char*)szName;
	Desc.dwUser2=dwNumber;
	Desc.dwUser3=BS_MULTICAST;
	Desc.dwUser4=dwNumber;
	Desc.dwMaxPlayers=dwNumber;
	EnumSessionsCallback(&Desc,NULL,0,hDlg);

	char szLine[4096]="";
	SendDlgItemMessage(hDlg,IDC_SESSIONLIST,LB_GETTEXT,0,(LPARAM)szLine);
	DestroyWindow(hDlg);
	return szLine;
}

static void TestSessionNames(void)
{
	CHECK(SessionLine("Chez Paul",2)=="Chez Paul (Multicast): 2 joueurs (2 max) et -2 spectateurs Version 0.0.0.2");
	std::string Line=SessionLine(std::string(1000,'n').c_str(),0xffffffff);
	CHECK(Line.find(std::string(BMAX_NAME-1,'n')+" (Multicast): -1 joueurs")==0);
	CHECK(SessionLine("\xC9t\xE9",2).find("\xC9t\xE9 (Multicast)")==0); //Both as Windows writes them
	CHECK(SessionLine(NULL,2).find(" (Multicast): 2 joueurs")==0);
}

//Sends Size bytes that do not compress to player 1, and returns the size of the largest message
static size_t LargestMessage(int Size,DWORD BlockSize)
{
	std::string Data;
	for(int c=0;c<Size;c++)
		Data+=(char)(rand()>>4);
	WriteAll("Skins\\big.bmp",Data);
	IsHost=TRUE;
	Settings.FILE_BLOCK_SIZE=BlockSize;
	DP.Sent.clear();
	SendFile(1,"Skins\\big.bmp");
	remove("Skins\\big.bmp");

	size_t Largest=0;
	for(size_t s=0;s<DP.Sent.size();s++)
		Largest=max(Largest,DP.Sent[s].Data.size());
	CHECK(DP.CountSent(MSG_ENDFILE)==1);
	return Largest;
}

static void TestBlockSize(void)
{
	CHECK(LargestMessage(3000,1024)==1+1024);
	CHECK(LargestMessage(40000,32768)==1+4096);
	CHECK(LargestMessage(200,0)==1+64);
}

static void TestRoomInSession(void)
{
	CHECK(HasRoom(3,1));
	CHECK(HasRoom(1,3));
	CHECK(!HasRoom(4,1));
	CHECK(!HasRoom(2,3));
	CHECK(!HasRoom(0xffffffff,1));
	//Spectators bring no player
	CHECK(HasRoom(4,0));
	CHECK(!HasRoom(5,0));
}

static void TestPlayerCountAfterReset(void)
{
	Join(1,0);
	IsHost=TRUE;
	DP.Desc.dwUser4=3;
	ResetMulti();
	CHECK(DP.Desc.dwUser4==1);
}

static void TestHugeMessage(void)
{
	DP.Push(BCtrl[1].dpid,BCtrl[0].dpid,std::string(DP_BUFSIZE,'x'));
	Receive(Text(MSG_CHAT,"","hello"));
	CHECK(txtMsg[0].Valide);
	CHECK(DP.Queue.empty());

	//A system message is never lost: the player data that it carries has no size limit
	DPMSG_DESTROYPLAYERORGROUP Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_DESTROYPLAYERORGROUP;
	Msg.dwPlayerType=DPPLAYERTYPE_PLAYER;
	Msg.dpId=BCtrl[1].dpid;
	DP.Push(DPID_SYSMSG,BCtrl[0].dpid,std::string((char*)&Msg,sizeof(Msg))+std::string(DP_BUFSIZE,'x'));
	ReceiveGameMessage(0,-1);
	CHECK(NumPlayers==1);
}

static void TestRelayGuarantee(void)
{
	HostMulticast();
	Gar=TRUE;
	Receive(Relayed(DPID_ALLPLAYERS,Update(100,100,B_PLAYING,LOOK_DOWN,0)));
	CHECK((DP.Sent.back().dwFlags&DPSEND_GUARANTEED)==0);
	Receive(Relayed(DPID_ALLPLAYERS,NewBomb(0,1,1,500)));
	CHECK(DP.Sent.back().dwFlags&DPSEND_GUARANTEED);

	//To another player only
	Receive(Relayed(FIRST_DPID+3,Bytes(1,MSG_SNDFORME)+Int(0)));
	CHECK((DP.Sent.back().dwFlags&DPSEND_GUARANTEED)==0);
	Receive(Relayed(FIRST_DPID+3,Bytes(3,MSG_BN_TELEPORT,1,1)));
	CHECK(DP.Sent.back().dwFlags&DPSEND_GUARANTEED);
	CHECK(DP.Sent.size()==4);
	Gar=FALSE;
}

static void RunDedicated(void)
{
	IsHost=bDedicated=TRUE;
	SpectatorID=MulticastID=SPECTATOR_DPID;
}

static void TestDedicatedCountdown(void)
{
	Join(0,2);
	RunDedicated();
	Settings.GO.SDDEATH_TOUT=1000;
	TheGame.StartedAt=TickCount();
	TheGame.IsSudden=false;
	StepGame();
	CHECK(TheGame.SecondsLeft!=0);
}

static void TestTypedChat(void)
{
	//Room for the longest name, ": " and the final NUL
	const size_t MaxTyped=BMAX_PATH-BMAX_NAME-3;
	ChatText[0]='\0';
	for(int c=0;c<200;c++)
		AddChatChar("x");
	CHECK(strlen(ChatText)==MaxTyped);
	DeleteChatChar();
	AddChatChar("é"); //Two bytes: no room
	CHECK(strlen(ChatText)==MaxTyped-1);
	DeleteChatChar();
	AddChatChar("é");
	CHECK(strlen(ChatText)==MaxTyped);
	DeleteChatChar();
	CHECK(ChatText==std::string(MaxTyped-2,'x'));
	ChatText[0]='\0';

	//The F1-F8 messages of a configuration file can be longer
	std::string Long(BMAX_PATH-1,'x');
	ChatMessage(0,-1,(char*)Long.c_str(),TRUE);
	CHECK(txtMsg[0].Valide&&(strlen(txtMsg[0].Text)==BMAX_PATH-1));
	CHECK(strchr(txtMsg[0].Text,'x')==txtMsg[0].Text+strlen(Bombers[0].Name)+2);
	ChatMessage(FROM_FIRSTLOCALPLAYER,-1,(char*)Long.c_str(),TRUE);
	CHECK(txtMsg[1].Valide&&(strlen(txtMsg[1].Text)==BMAX_PATH-1));
}

static void PressKey(int Place)
{
	HandleWindowEvent({WindowEventType::KeyPressed,"",Place});
}

static void TestHotkeys(void)
{
	PressKey(PLACE_F1);
	PressKey(PLACE_F8);
	CHECK(strstr(txtMsg[0].Text,Settings.TM.F1TxtMsg)!=NULL);
	CHECK(strstr(txtMsg[1].Text,Settings.TM.F8TxtMsg)!=NULL);
	DP.Sent.clear();
	PressKey(PLACE_F12);
	CHECK(DP.CountSent(MSG_PING)>0);

	//While a player types, only Escape does something
	bQuit=bReset=FALSE;
	HandleWindowEvent({WindowEventType::NumberKey,"",1});
	DP.Sent.clear();
	PressKey(PLACE_F1);
	PressKey(PLACE_F12);
	CHECK(DP.Sent.empty()&&!txtMsg[2].Valide);
	PressKey(PLACE_ESCAPE);
	CHECK(bQuit&&(DP.CountSent(MSG_QUIT)>0));
	bQuit=FALSE;
	HandleWindowEvent({WindowEventType::EnterKey,""});

	//Only the host starts a new round
	IsHost=FALSE;
	PressKey(PLACE_MENU);
	CHECK(!bReset);
	IsHost=TRUE;
	PressKey(PLACE_MENU);
	CHECK(bReset);
	bReset=IsHost=FALSE;
}

static DWORD CRC(const std::string& Data)
{
	WriteAll("crc.bmp",Data);
	FILE* F=fopen("crc.bmp","rb");
	DWORD Value=FileCRC(F);
	fclose(F);
	remove("crc.bmp");
	return Value;
}

static void TestFileCRC(void)
{
	std::string Data(501,'a');
	Data[0]='b';
	DWORD Value=CRC(Data);

	//Two computers must agree, whatever the game did before
	i=7;
	CHECK(CRC(Data)==Value);
	i=0;
	Data[400]='c';
	CHECK(CRC(Data)!=Value);
	CHECK(CRC("")!=0); //0 means "no file"
}

//A Sudden Death wall falls on the player
static void Crush(int Num)
{
	DP.Sent.clear();
	memset(txtMsg,0,sizeof(txtMsg));
	DropWall(TheGame,(int)Bombers[Num].X/32,(int)Bombers[Num].Y/32,GetRules());
	HandleEvents();
}

static void TestCrushedPlayer(void)
{
	Crush(0);
	CHECK(Bombers[0].Look==LOOK_DEAD);
	CHECK((DP.CountSent(MSG_GETAK)==1)&&(DP.CountSent(MSG_SNDFORME)==1));

	//The computer of this player tells the others
	Crush(1);
	CHECK(DP.Sent.empty()&&!txtMsg[0].Valide&&(Bombers[1].Suicides==0));
	Receive(Bytes(1,MSG_GETAK));
	CHECK(txtMsg[0].Valide&&!txtMsg[1].Valide);

	Join(0,2);
	RunDedicated();
	Crush(0);
	CHECK(DP.Sent.empty());
}

static void TestTeleportSecondPlayer(void)
{
	Join(2,1);
	DP.Push(BCtrl[2].dpid,BCtrl[1].dpid,Bytes(3,MSG_BN_TELEPORT,4,5));
	ReceiveGameMessage(1,-1);
	CHECK((Bombers[1].X==4*32+16)&&(Bombers[1].Y==5*32+16));

	//The same through the relay
	MulticastID=SPECTATOR_DPID;
	for(int p=0;p<2;p++)
	{
		DP.Push(MulticastID,BCtrl[p].dpid,std::string(1,MSG_MULTICASTMSG)+Int(BCtrl[2].dpid)+Bytes(3,MSG_BN_TELEPORT,6+p,7));
		ReceiveGameMessage(p,-1);
		CHECK((Bombers[p].X==(6+p)*32+16)&&(Bombers[p].Y==7*32+16));
	}
}

//Types of the messages, in order
static std::string SentTypes(void)
{
	std::string Types;
	for(size_t s=0;s<DP.Sent.size();s++)
		Types+=DP.Sent[s].Data[0];
	DP.Sent.clear();
	return Types;
}

static std::string TakenBonus(BYTE Bonus)
{
	Bombers[0].X=Bombers[0].Y=5*32+16;
	Blocs[5][5].Bonus=Bonus;
	DP.Sent.clear();
	WalkPlayer(TheGame,0,0,0,GetRules());
	HandleEvents();
	CHECK(DP.Sent.back().Data==Bytes(3,MSG_ERASEBONUS,5,5));
	return SentTypes();
}

static void TestMessagesOfRules(void)
{
	CHECK(TakenBonus(BONUS_LONGER_BLAST)==Bytes(2,MSG_SNDFORME,MSG_ERASEBONUS));
	CHECK(TakenBonus(BONUS_LONG_FUSE)==Bytes(3,MSG_BN_LNG,MSG_SNDFORME,MSG_ERASEBONUS));
	CHECK(TakenBonus(BONUS_SHORT_FUSE)==Bytes(3,MSG_BN_CRT,MSG_SNDFORME,MSG_ERASEBONUS));
	CHECK(TakenBonus(BONUS_REVERSED_KEYS)==Bytes(3,MSG_BN_REVERSE,MSG_SNDFORME,MSG_ERASEBONUS));
	CHECK(TakenBonus(BONUS_BLOW_UP_ALL)==Bytes(3,MSG_BN_ALLEXPL,MSG_SNDFORME,MSG_ERASEBONUS));
	CHECK(TakenBonus(BONUS_NUCLEAR)==Bytes(3,MSG_BN_NUCL,MSG_SNDFORME,MSG_ERASEBONUS));

	//The other player moves on his own computer
	Bombers[1].X=Bombers[1].Y=16;
	int NbSent=0;
	for(int t=0;t<50;t++)
		NbSent+=TakenBonus(BONUS_TELEPORT)==Bytes(3,MSG_BN_TELEPORT,MSG_SNDFORME,MSG_ERASEBONUS);
	CHECK((NbSent>0)&&(NbSent<50)&&(Bombers[1].X==16)&&(Bombers[1].Y==16));

	PlaceBomb(TheGame,0,BOMB_REMOTE);
	HandleEvents();
	CHECK(SentTypes()==Bytes(1,MSG_NEWBOMB));
}

static void ReceiveNuclear(int MaxBombs)
{
	Settings.GO.SIMULBOMB=MaxBombs;
	Bombers[0].MaxBombs=3;
	Bombers[0].BombsLeft=1; //Two are on the map
	Bombers[0].HasRemote=1;
	Blocs[1][1].Type=TILE_CRATE;
	Blocs[2][2].Bonus=BONUS_REMOTE_BOMBS;
	Receive(Bytes(1,MSG_BN_NUCL));
	CHECK((Bombers[0].MaxBombs==MaxBombs)&&(Bombers[0].BombsLeft==MaxBombs-2));
	CHECK(Bombers[0].Reach==20);
	CHECK(Blocs[1][1].Type==TILE_FLOOR);
}

static void TestNuclearOptions(void)
{
	Settings.GO.RETNUCL=FALSE;
	Settings.GO.DISPRETNUCL=TRUE;
	ReceiveNuclear(5);
	CHECK(Bombers[0].HasRemote==1);
	CHECK(Blocs[2][2].Bonus==0);

	Settings.GO.RETNUCL=TRUE;
	Settings.GO.DISPRETNUCL=FALSE;
	ReceiveNuclear(20);
	CHECK(Bombers[0].HasRemote==0);
	CHECK(Blocs[2][2].Bonus==BONUS_REMOTE_BOMBS);
}

static void TestOwnSettings(void)
{
	Settings.GO.SIMULBOMB=7;
	strcpy(Settings.szSelSkin,"mine");
	SaveOwnSettings();

	struct GameOptions GO=Settings.GO;
	GO.SIMULBOMB=9;
	Receive(std::string(1,MSG_GAMEOPTIONS)+std::string((char*)&GO,sizeof(GO)));
	strcpy(Settings.szSelSkin,"host's");
	RestoreOwnSettings();
	CHECK(Settings.GO.SIMULBOMB==7);
	CHECK(strcmp(Settings.szSelSkin,"mine")==0);

	//Later changes by the player are kept
	Settings.GO.SIMULBOMB=8;
	RestoreOwnSettings();
	CHECK(Settings.GO.SIMULBOMB==8);
}

static void PushSystem(const void* lpMsg,DWORD dwSize)
{
	DP.Push(DPID_SYSMSG,BCtrl[0].dpid,std::string((const char*)lpMsg,dwSize));
}

static void PushRemote(int Num,int Msg)
{
	DP.Push(BCtrl[Num].dpid,bSpectator?SpectatorID:BCtrl[0].dpid,std::string(1,(char)Msg)+std::string(20*15,(char)TILE_FLOOR));
}

//DirectPlay makes this computer the new host
static void PushHostMigration(void)
{
	DPMSG_HOST Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_HOST;
	PushSystem(&Msg,sizeof(Msg));
}

static void TestHostCrashesDuringReset(void)
{
	PushHostMigration();
	ResetAll();
	CHECK(IsHost);
	CHECK(bReset); //The new host starts the reset again

	Join(1,1);
	IsHost=FALSE;
	PushRemote(1,MSG_ALLBLOCS);
	PushHostMigration();
	ResetAll();
	CHECK(IsHost&&bReset);

	//A spectator never becomes the host
	Join(0,2);
	bSpectator=TRUE;
	SpectatorID=SPECTATOR_DPID;
	IsHost=FALSE;
	PushRemote(1,MSG_ALLBLOCS);
	PushRemote(1,MSG_SYNC);
	ResetAll();
	CHECK(!bReset);
	bSpectator=FALSE;
}

static void TestResetStartsAgain(void)
{
	//The new host does not know what the clients already received
	PushRemote(1,MSG_RESET);
	PushRemote(1,MSG_ALLBLOCS);
	PushRemote(1,MSG_RESET);
	PushRemote(1,MSG_ALLBLOCS);
	PushRemote(1,MSG_SYNC);
	ResetMulti();
	CHECK(DP.Queue.empty());
	CHECK(DP.CountSent(MSG_RESETREPLY)==5);
	CHECK(DP.CountSent(MSG_PLAY)==1);
}

static void AnswerReset(const FakeMsg& m)
{
	if(m.Data[0]==MSG_ALLBLOCS)
		PushRemote(1,MSG_RESETREPLY);
	if(m.Data[0]==MSG_SYNC)
		PushRemote(1,MSG_PLAY);
}

static void TestInactivePlayerInReset(void)
{
	//Etat comes from the network, a player can still be connected without playing
	IsHost=TRUE;
	Bombers[1].InGame=FALSE;
	PushRemote(1,MSG_RESETREPLY);
	DP.OnSend=AnswerReset;
	ResetMulti();
	CHECK(DP.Queue.empty());
}

static void PushDeparture(int Num)
{
	DPMSG_DESTROYPLAYERORGROUP Msg;
	memset(&Msg,0,sizeof(Msg));
	Msg.dwType=DPSYS_DESTROYPLAYERORGROUP;
	Msg.dwPlayerType=DPPLAYERTYPE_PLAYER;
	Msg.dpId=BCtrl[Num].dpid;
	PushSystem(&Msg,sizeof(Msg));
}

static size_t LeftAfterReplies;

//Players 1 and 2 here are 2 and 3 of the start: 1 has left
static void AnswerResetByTwo(const FakeMsg& m)
{
	if(m.Data[0]==MSG_GAMEOPTIONS)
		LeftAfterReplies=DP.Queue.size();
	if((m.Data[0]==MSG_ALLBLOCS)||(m.Data[0]==MSG_SYNC))
		for(int p=1;p<=2;p++)
			PushRemote(p,m.Data[0]==MSG_SYNC?MSG_PLAY:MSG_RESETREPLY);
}

static void TestPlayerLeavesDuringReset(void)
{
	Join(1,3);
	IsHost=TRUE;
	PushRemote(1,MSG_RESETREPLY);
	PushDeparture(1);
	PushRemote(2,MSG_RESETREPLY);
	PushRemote(3,MSG_RESETREPLY);
	DP.OnSend=AnswerResetByTwo;
	ResetMulti();
	CHECK(NumPlayers==3);
	CHECK(LeftAfterReplies==0);
	CHECK(DP.Queue.empty());
}

//The number of a bot changes when a player before him leaves
static void TestBotRemembersAfterDeparture(void)
{
	Join(1,3);
	TheGame.Bots[1]={};
	TheGame.Bots[2]={};
	TheGame.Bots[2].Pressed.Right=true;
	TheGame.Bots[2].PressAt=1234;
	TheGame.Bots[3]={};
	TheGame.Bots[3].WanderDX=-1;
	PushDeparture(1);
	ReceiveGameMessage(0,-1);
	CHECK(NumPlayers==3);
	CHECK(TheGame.Bots[1].Pressed.Right&&(TheGame.Bots[1].PressAt==1234));
	CHECK(!TheGame.Bots[2].Pressed.Right&&(TheGame.Bots[2].WanderDX==-1));
}

//Player 2 asks for the file. Player 1 leaves after the first block
static void AskFileThenLeave(const FakeMsg& m)
{
	static BOOL bLeft;
	if(m.Data[0]==MSG_FILENAME)
	{
		bLeft=FALSE;
		PushRemote(NumPlayers==4?2:1,MSG_FILEREQUEST);
	}
	if((m.Data[0]==MSG_FILEBLOCK)&&!bLeft)
	{
		bLeft=TRUE;
		PushDeparture(1);
	}
}

static void TestPlayerLeavesDuringTransfer(void)
{
	Join(1,3);
	IsHost=TRUE;
	Settings.FILE_BLOCK_SIZE=64;
	std::string Data;
	for(int c=0;c<200;c++)
		Data+=(char)(rand()>>4);
	_mkdir("Skins\\s");
	WriteAll("Skins\\s\\a.bmp",Data);

	DP.OnSend=AskFileThenLeave;
	SendDir(2,"Skins\\s");
	CHECK(NumPlayers==3);
	int NbBlocks=0;
	for(size_t s=0;s<DP.Sent.size();s++)
		if((DP.Sent[s].Data[0]==MSG_FILEBLOCK)||(DP.Sent[s].Data[0]==MSG_ENDFILE))
		{
			CHECK(DP.Sent[s].idTo==FIRST_DPID+2);
			NbBlocks++;
		}
	CHECK(NbBlocks>=4);

	//The recipient itself leaves
	DP.Sent.clear();
	Join(1,1);
	PushDeparture(1);
	SendDir(1,"Skins\\s");
	CHECK((NumPlayers==1)&&(DP.CountSent(MSG_STARTFILE)==0));
	remove("Skins\\s\\a.bmp");
	CHECK(_rmdir("Skins\\s")==0);
}

static void TestFakeRelay(void)
{
	Join(1,2);
	//Player 1 pretends to pass on a chat from player 2
	std::string Forged=std::string(1,MSG_MULTICASTMSG)+Int(BCtrl[2].dpid)+Text(MSG_CHAT,"","hello");
	std::string Offer=std::string(1,MSG_MULTICASTID)+Int(BCtrl[1].dpid);
	Receive(Forged);
	CHECK(!txtMsg[0].Valide);
	Receive(Offer);
	CHECK(MulticastID==0);

	DP.Desc.dwUser3=BS_PLAYING|BS_MULTICAST;
	Receive(Offer);
	CHECK(MulticastID==BCtrl[1].dpid);
	Receive(Forged);
	CHECK(txtMsg[0].Valide);

	DP.Push(BCtrl[2].dpid,BCtrl[0].dpid,std::string(1,MSG_MULTICASTID)+Int(BCtrl[2].dpid));
	ReceiveGameMessage(-1,-1);
	CHECK(MulticastID==BCtrl[1].dpid);
	Receive(Offer); //Sent again each time someone joins
	CHECK(MulticastID==BCtrl[1].dpid);
}

static void AcceptFiles(const FakeMsg& m)
{
	if(m.Data[0]==MSG_FILENAME)
		PushRemote(1,MSG_FILEOK);
}

static void TestLongSkinNames(void)
{
	_mkdir("Skins\\s");
	WriteAll("Skins\\s\\a.bmp","a");
	std::string Long="Skins\\s\\"+std::string(130,'l');
	WriteAll(Long.c_str(),"a");

	DP.OnSend=AcceptFiles;
	SendDir(1,"Skins\\s");
	CHECK(DP.CountSent(MSG_FILENAME)==1); //The other one does not fit in the paths of the game

	std::string LongDir="Skins\\"+std::string(BMAX_PATH-7,'d');
	DP.Sent.clear();
	SendDir(1,LongDir.c_str());
	CHECK(DP.Sent.empty());

	remove(Long.c_str());
	remove("Skins\\s\\a.bmp");
	CHECK(_rmdir("Skins\\s")==0);
}

const int SOUND_LENGTH=2000;

static void OpenTestSounds(const char* szFile,int Level)
{
	SaveWave(szFile,Flat(SOUND_LENGTH,Level));
	UseFileAsCard();
	Settings.ENABLESON=TRUE;
	Settings.Volume=10000;
	InitSounds();
	remove(szFile);
}

static struct Frame HeardLevel(void)
{
	Listen(SOUND_LENGTH);
	CloseSounds();
	const std::vector<struct Frame> Heard=ReadHeard();
	return Heard.empty()?Frame():Heard[Heard.size()/2];
}

static void TestBeepOption(void)
{
	//The host turns Sudden Death on after this computer loaded the sounds
	Settings.GO.SDDEATH_TOUT=0;
	OpenTestSounds("beep.wav",500);
	Receive(Bytes(1,MSG_SDDEATH));
	const struct Frame F=HeardLevel();
	CHECK(IsAbout(F.Left,500)&&IsAbout(F.Right,500));
}

//Where the player is on this computer
static void TestReceivedSound(void)
{
	OpenTestSounds("teleport.wav",10000);
	Bombers[1].X=480;
	Receive(Bytes(1,MSG_SNDFORME)+Int(-1));
	Receive(Bytes(1,MSG_SNDFORME)+Int(1000000));
	Receive(Bytes(1,MSG_SNDFORME)+Int(SoundNumber(Sound::Teleport,1)));
	const struct Frame F=HeardLevel();
	CHECK(IsAbout(F.Left,4870)&&IsAbout(F.Right,10000)); //6.25 dB
}

static void TestDedicatedIsSilent(void)
{
	remove(HEARD);
	bDedicated=TRUE;
	OpenTestSounds("beep.wav",500);
	CHECK(!Exists(HEARD));

	bDedicated=FALSE;
	OpenTestSounds("beep.wav",500);
	CHECK(Exists(HEARD));
	CloseSounds();
}

static BOOL IsSkinLoaded(void)
{
	Folders.Skin.clear();
	Receive(Text(MSG_LOADSKIN,"","got"));
	return !Folders.Skin.empty();
}

static void TestUpdatedSkin(void)
{
	_mkdir("Skins\\got");
	CHECK(IsSkinLoaded());
	CHECK(!IsSkinLoaded());

	//The host changed its skin, and sends it again under the same name
	SendPacked(Pack("new"),256,3);
	CHECK(IsSkinLoaded());
	CHECK(!IsSkinLoaded());

	CHECK(ReadAll(szReceived)=="new");
	remove(szReceived);
	CHECK(_rmdir("Skins\\got")==0);
}

static void TestRelayToHostPlayers(void)
{
	Join(2,2);
	HostMulticast();
	for(int p=0;p<2;p++)
	{
		DP.Push(BCtrl[2].dpid,MulticastID,Relayed(BCtrl[p].dpid,Bytes(3,MSG_BN_TELEPORT,4+p,5)));
		ReceiveGameMessage(-1,-1);
		CHECK(Bombers[p].X==(4+p)*32+16);
	}
	CHECK(DP.Sent.empty()); //The relay does not write to itself

	DP.Push(BCtrl[2].dpid,MulticastID,Relayed(BCtrl[3].dpid,Bytes(3,MSG_BN_TELEPORT,4,5)));
	ReceiveGameMessage(-1,-1);
	CHECK((DP.Sent.size()==1)&&(DP.Sent[0].idTo==BCtrl[3].dpid));
}

//How long the controls of player 0 stay reversed
static int ReversedTime(void)
{
	Receive(Bytes(2,MSG_BN_REVERSE,0)+Int(0));
	return (int)(Bombers[0].ReversedAt+Settings.GO.REV_TOUT-TickCount());
}

static void TestReversedBot(void)
{
	Settings.GO.REV_TOUT=15000;
	Bombers[0].Keys=0;
	CHECK(ReversedTime()>14000);
	Bombers[0].Keys=4; //Played by the computer
	int Time=ReversedTime();
	CHECK((Time>1000)&&(Time<=2000));
}

static void TestNameAfterHostMigration(void)
{
	DP.SessionName="Chez Paul";
	PushHostMigration();
	ReceiveGameMessage(-1,-1);
	CHECK(IsHost&&(DP.SessionName=="Chez Paul"));

	std::string Long(500,'n');
	IsHost=FALSE;
	DP.SessionName=Long;
	PushHostMigration();
	ReceiveGameMessage(-1,-1);
	CHECK(DP.SessionName==Long.substr(0,BMAX_NAME-1));
}

//The start of the game measures the connection again
static void TestGroupsKeptAtStart(void)
{
	OtherGrp=77;
	MulticastGrp[1]=88;
	InitMulti();
	CHECK(OtherGrp==77);
	CHECK(MulticastGrp[1]==88);
	OtherGrp=MulticastGrp[1]=0;
}

//What SendFile writes, the other computer can read
static void TestFileRoundTrip(void)
{
	std::string Data;
	for(int c=0;c<9000;c++)
		Data+=(char)((c%3)?(rand()>>4):'a');
	_mkdir("Skins\\got");
	WriteAll(szReceived,Data);
	IsHost=TRUE;
	Settings.FILE_BLOCK_SIZE=1024;
	SendFile(1,szReceived);
	CHECK(remove(szReceived)==0);

	std::vector<FakeMsg> Sent=DP.Sent;
	IsHost=FALSE;
	for(size_t s=0;s<Sent.size();s++)
		Receive(Sent[s].Data);
	CHECK(ReadAll(szReceived)==Data);
	remove(szReceived);
	CHECK(_rmdir("Skins\\got")==0);
}

static void TestUnreadableSkinFile(void)
{
	_mkdir("Skins\\s");
	WriteAll("Skins\\s\\a.bmp","a");
	WriteAll("Skins\\s\\b.bmp","b");
	HANDLE hLock=CreateFile("Skins\\s\\b.bmp",GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
	DP.OnSend=AcceptFiles;
	SendDir(1,"Skins\\s");
	CloseHandle(hLock);

	int NbFound=0;
	for(size_t s=0;s<DP.Sent.size();s++)
	{
		const std::string& Data=DP.Sent[s].Data;
		if((Data[0]!=MSG_FILENAME)||(Data.find("b.bmp")==std::string::npos))
			continue;
		NbFound++;
		CHECK(Data.substr(1,4)==Int(0));
	}
	CHECK(NbFound==1);
	remove("Skins\\s\\a.bmp");
	remove("Skins\\s\\b.bmp");
	CHECK(_rmdir("Skins\\s")==0);
}

static void TestUnknownBonus(void)
{
	struct BlocUpdate Unknown;
	Unknown.TypeBType=((NUM_BONUS+1)<<2)|TILE_FLOOR;
	std::string One((char*)&Unknown,sizeof(Unknown)),All;
	for(int b=0;b<20*15;b++)
		All+=One;

	Blocs[3][4].Bonus=BONUS_NUCLEAR;
	Receive(Bytes(3,MSG_BLOC,3,4)+One);
	CHECK((Blocs[3][4].Type==TILE_FLOOR)&&(Blocs[3][4].Bonus==0));
	Blocs[3][4].Bonus=BONUS_NUCLEAR;
	Receive(Bytes(1,MSG_ALLBLOCS)+All);
	CHECK((Blocs[3][4].Bonus==0)&&(Blocs[19][14].Bonus==0));

	Unknown.TypeBType=(BONUS_REVERSED_KEYS<<2)|TILE_CRATE;
	Receive(Bytes(3,MSG_BLOC,3,4)+std::string((char*)&Unknown,sizeof(Unknown)));
	CHECK((Blocs[3][4].Type==TILE_CRATE)&&(Blocs[3][4].Bonus==BONUS_REVERSED_KEYS));
}



//Escape of a host asks once when nobody can replace him, and never else
static void TestHostLeaves(void)
{
	const auto PressesToQuit=[](void)
	{
		bQuit=FALSE;
		int NbPresses=0;
		while(!bQuit&&(NbPresses<5))
		{
			PressKey(PLACE_ESCAPE);
			NbPresses++;
		}
		bQuit=FALSE;
		return NbPresses;
	};
	CHECK(PressesToQuit()==1); //Not the host
	IsHost=TRUE;
	DP.Desc.dwFlags=DPSESSION_MIGRATEHOST;
	CHECK(PressesToQuit()==1);
	DP.Desc.dwFlags=0;
	Join(2,0);
	CHECK(PressesToQuit()==1); //Alone
	Join(1,1);
	CHECK((PressesToQuit()==2)&&txtMsg[0].Valide);
	Sleep(2600);
	CHECK(PressesToQuit()==2); //The message is gone: it asks again
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	_mkdir("net_test.tmp");
	_chdir("net_test.tmp");
	_getcwd(szTestDir,MAX_PATH);
	InitFolders(FolderOf(std::string(szTestDir)+"\\"),"");

	RUN(TestReceivedPaths);
	RUN(TestReceivedFilesStayInSkins);

	RUN(TestLettersOfTexts);
	RUN(TestLongTexts);
	RUN(TestRelaySizes);
	RUN(TestBadNumbers);
	RUN(TestShortMessages);
	RUN(TestOldVoice);
	RUN(TestUnknownSender);
	RUN(TestGoodMessages);
	RUN(TestNoRoomForBomb);
	RUN(TestBadOptions);
	RUN(TestJoiningPlayer);
	RUN(TestPlayersOfJoinedSession);
	RUN(TestReceivedFile);
	RUN(TestBrokenFolders);
	RUN(TestBrokenFileNames);
	RUN(TestBrokenFiles);
	RUN(TestSessionNames);
	RUN(TestBlockSize);
	RUN(TestRoomInSession);
	RUN(TestPlayerCountAfterReset);
	RUN(TestHugeMessage);
	RUN(TestRelayGuarantee);
	RUN(TestDedicatedCountdown);
	RUN(TestTypedChat);
	RUN(TestHotkeys);
	RUN(TestFileCRC);
	RUN(TestTeleportSecondPlayer);
	RUN(TestMessagesOfRules);
	RUN(TestNuclearOptions);
	RUN(TestOwnSettings);
	RUN(TestHostCrashesDuringReset);
	RUN(TestResetStartsAgain);
	RUN(TestInactivePlayerInReset);
	RUN(TestPlayerLeavesDuringReset);
	RUN(TestBotRemembersAfterDeparture);
	RUN(TestPlayerLeavesDuringTransfer);
	RUN(TestFakeRelay);
	RUN(TestLongSkinNames);
	RUN(TestBeepOption);
	RUN(TestReceivedSound);
	RUN(TestDedicatedIsSilent);
	RUN(TestUpdatedSkin);
	RUN(TestRelayToHostPlayers);
	RUN(TestReversedBot);
	RUN(TestNameAfterHostMigration);
	RUN(TestGroupsKeptAtStart);
	RUN(TestFileRoundTrip);
	RUN(TestUnreadableSkinFile);
	RUN(TestUnknownBonus);
	RUN(TestCrushedPlayer);
	RUN(TestHostLeaves);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
