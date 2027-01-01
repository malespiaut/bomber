#include "core/settings.h"
#include "check.h"
#include <fstream>
#include <iterator>
#include <string>

static const std::string HEADER="format = 1\n";

static void Setup(void)
{
}

static void TestDefaultRules(void)
{
	const uint8_t WEIGHTS[]={150,0,0,50,45,14,20,10,20,20,25,8,15,0,10,20,15,0};
	const uint8_t STARTS[]={0,0,19,14,19,0,0,14};
	struct GameOptions GO;
	memset(&GO,0xff,sizeof(GO));
	SetDefaultGameOptions(&GO);
	CHECK(memcmp(GO.BonusRepart,WEIGHTS,sizeof(WEIGHTS))==0);
	CHECK(memcmp(GO.StartPos,STARTS,sizeof(STARTS))==0);
	const struct GameOptions Before=GO;
	LimitGameOptions(&GO);
	CHECK(memcmp(&GO,&Before,sizeof(GO))==0);

	const struct GameRules Rules=RulesOf(GO);
	CHECK(memcmp(Rules.Starts,STARTS,sizeof(STARTS))==0);
	CHECK((Rules.StartBombs==1)&&(Rules.StartReach==1)&&(Rules.StartMines==0)&&(Rules.MostBombs==10));
	CHECK(Rules.NuclearTakesRemote&&!Rules.NuclearRemovesRemote&&!Rules.NormalFuseEndsReversed);
	CHECK((Rules.ReversedMs==15000)&&(Rules.FuseMs==25000)&&(Rules.SuddenDeathMs==0)&&!Rules.IsTeamPlay);
	CHECK((Rules.KillPoints==3)&&(Rules.SuicidePoints==1)&&(Rules.BotLevel==3)&&Rules.EndsRounds);
	CHECK(!Rules.IsRemote[0]&&!Rules.IsRemote[3]);
}

static void TestChosenRules(void)
{
	struct GameOptions GO;
	SetDefaultGameOptions(&GO);
	GO.StartPos[7]=9;
	GO.NBBOMB=2;
	GO.NBBLAST=3;
	GO.NBMINE=4;
	GO.SIMULBOMB=5;
	GO.RETNUCL=0;
	GO.DISPRETNUCL=GO.CANREV=GO.TEAMPLAY=1;
	GO.REV_TOUT=6;
	GO.MCH_TOUT=7;
	GO.SDDEATH_TOUT=8;
	GO.MORTPNT=9;
	GO.AKPNT=10;
	GO.BOTLEVEL=1;
	const struct GameRules Rules=RulesOf(GO);
	CHECK((Rules.StartBombs==2)&&(Rules.StartReach==3)&&(Rules.StartMines==4)&&(Rules.MostBombs==5));
	CHECK(!Rules.NuclearTakesRemote&&Rules.NuclearRemovesRemote&&Rules.NormalFuseEndsReversed);
	CHECK((Rules.ReversedMs==6)&&(Rules.FuseMs==7)&&(Rules.SuddenDeathMs==8)&&Rules.IsTeamPlay);
	CHECK((Rules.KillPoints==9)&&(Rules.SuicidePoints==10)&&(Rules.BotLevel==1)&&(Rules.Starts[7]==9));
}

static void TestRulesTooHigh(void)
{
	struct GameOptions GO;
	memset(&GO,0xff,sizeof(GO));
	LimitGameOptions(&GO);
	CHECK((GO.MORTPNT==32)&&(GO.AKPNT==32));
	CHECK((GO.SIMULBOMB==50)&&(GO.NBBOMB==50)&&(GO.NBMINE==8)&&(GO.NBBLAST==20));
	CHECK((GO.BLOC_COND==100)&&(GO.SDDEATH_TOUT==1000000)&&(GO.BOTLEVEL==3));
	CHECK((GO.TEAM1==VOID_TEAM)&&(GO.TEAM2==VOID_TEAM)&&(GO.TEAM3==VOID_TEAM)&&(GO.TEAM4==VOID_TEAM));
	for(int p=0;p<MAX_PLAYERS;p++)
		CHECK((GO.StartPos[2*p]==19)&&(GO.StartPos[2*p+1]==14));
}

static void TestRulesTooLow(void)
{
	struct GameOptions GO={};
	LimitGameOptions(&GO);
	CHECK((GO.NBBLAST==1)&&(GO.NBBOMB==0)&&(GO.NBMINE==0)&&(GO.BLOC_COND==0));
}

static void TestRulesInRange(void)
{
	struct GameOptions GO={};
	GO.NBBLAST=20;
	GO.SIMULBOMB=7;
	GO.NBBOMB=8; //More than a player can have at once
	GO.TEAM4=BLUE_TEAM;
	LimitGameOptions(&GO);
	CHECK((GO.NBBLAST==20)&&(GO.SIMULBOMB==7)&&(GO.NBBOMB==7)&&(GO.TEAM4==BLUE_TEAM));
}

static void TestSettingsLimited(void)
{
	struct SETTINGS S={};
	S.SERVER_TYPE=ST_NORMAL+1;
	S.NET_TOUT=5;
	S.FILE_BLOCK_SIZE=MAX_FILE_BLOCK+1;
	S.GO.NBMINE=9;
	LimitSettings(&S);
	CHECK((S.SERVER_TYPE==ST_NORMAL)&&(S.NET_TOUT==2)&&(S.FILE_BLOCK_SIZE==MAX_FILE_BLOCK)&&(S.GO.NBMINE==8));

	S=SETTINGS();
	LimitSettings(&S);
	CHECK((S.FILE_BLOCK_SIZE==MIN_FILE_BLOCK)&&(S.TEVERY==500)&&(S.Volume==8500));

	S.Volume=1000000;
	S.TEVERY=S.MAPDELAY=1000000;
	LimitSettings(&S);
	CHECK((S.Volume==10000)&&(S.TEVERY==99999)&&(S.MAPDELAY==99));
	S.Volume=-1;
	LimitSettings(&S);
	CHECK(S.Volume==8500);
}

//Another value in nearly every field, within the limits
static struct SETTINGS MakeSettings(void)
{
	struct SETTINGS S;
	memset(&S,0,sizeof(S)); //Also the bytes between the fields, for memcmp
	strcpy(S.szLanguage,"en");
	strcpy(S.szConfigName,"mine");
	strcpy(S.szSelSkin,"beach");
	strcpy(S.szSelMap,"circus");
	S.MAPDELAY=5;
	S.Volume=9100;
	S.TEVERY=1234;
	S.NET_TOUT=4;
	S.SERVER_TYPE=ST_MULTICAST;
	S.FILE_BLOCK_SIZE=300;
	S.SAVESCORES=S.VSYNC=S.PLAYERTCOLOR=S.ALLOWSPECTATORS=S.SHOWPING=S.TELCLNT=1;
	S.HISOUND=S.ASYNCENUM=1;

	char* const MESSAGES[]={S.TM.F1TxtMsg,S.TM.F2TxtMsg,S.TM.F3TxtMsg,S.TM.F4TxtMsg,
		S.TM.F5TxtMsg,S.TM.F6TxtMsg,S.TM.F7TxtMsg,S.TM.F8TxtMsg};
	for(int m=0;m<8;m++)
		strcpy(MESSAGES[m],("text "+std::to_string(m+1)).c_str());
	strcpy(S.Nom[0],"\xC3\x89milie = #1");
	strcpy(S.Nom[1],"  spaces  ");
	strcpy(S.Nom[2],"a name of thirty-one characters");
	S.IsIA[2]=1;

	const int A_KEY=4; //Then the other letters, 1 and 2
	for(int k=0;k<MAX_PLAYERS*NUM_ACTIONS;k++)
		S.C.Keys[k/NUM_ACTIONS][k%NUM_ACTIONS]=A_KEY+k;

	for(int b=0;b<=NUM_BONUS;b++)
		if((b!=1)&&(b!=2)&&(b!=13)&&(b!=17)) //No such bonus
			S.GO.BonusRepart[b]=100+b;
	S.GO.NBBOMB=9;
	S.GO.NBBLAST=10;
	S.GO.BLOC_COND=11;
	S.GO.SIMULBOMB=12;
	S.GO.NBMINE=8;
	S.GO.MORTPNT=6;
	S.GO.AKPNT=7;
	S.GO.RETNUCL=S.GO.TEAMPLAY=1;
	S.GO.REV_TOUT=4000000000;
	S.GO.MCH_TOUT=305;
	S.GO.SDDEATH_TOUT=306;
	S.GO.BOTLEVEL=2;
	S.GO.TEAM1=S.GO.TEAM4=RED_TEAM;
	S.GO.TEAM2=BLUE_TEAM;
	return S;
}

static bool IsSame(const struct SETTINGS& A,const struct SETTINGS& B)
{
	return memcmp(&A,&B,sizeof(A))==0;
}

static void TestSavedAndLoaded(void)
{
	const struct SETTINGS Saved=MakeSettings();
	struct SETTINGS Loaded;
	memset(&Loaded,0,sizeof(Loaded));
	CHECK(SettingsFromText(SettingsToText(Saved),Loaded));
	CHECK(IsSame(Loaded,Saved));

	//The other value of each choice
	struct SETTINGS Opposite=Saved;
	for(int32_t* pFlag: {&Opposite.ALLOWSPECTATORS,&Opposite.DBGMODE,&Opposite.USEDPPROTO,&Opposite.MIGRATEHOST,
		&Opposite.ASYNCENUM,&Opposite.ENUMEVERY,&Opposite.ENABLESON,&Opposite.HISOUND,&Opposite.VSYNC,
		&Opposite.SHOWPING,&Opposite.TELSVR,&Opposite.TELCLNT,&Opposite.LOADSKIN,&Opposite.SAVESCORES,
		&Opposite.BOMBTCOLOR,&Opposite.PLAYERTCOLOR,&Opposite.IsIA[0],&Opposite.IsIA[1],&Opposite.IsIA[2],
		&Opposite.IsIA[3],&Opposite.GO.RETNUCL,&Opposite.GO.DISPRETNUCL,&Opposite.GO.CANREV,&Opposite.GO.TEAMPLAY})
		*pFlag=!*pFlag;
	CHECK(SettingsFromText(SettingsToText(Opposite),Loaded));
	CHECK(IsSame(Loaded,Opposite));
}

//The names in the file must not change, or players lose their settings
static void TestKnownFile(void)
{
	std::ifstream F("settings.txt",std::ios::binary);
	const std::string Text((std::istreambuf_iterator<char>(F)),std::istreambuf_iterator<char>());
	CHECK(!Text.empty());
	CHECK(SettingsToText(MakeSettings())==Text);
}

static void TestWrongLines(void)
{
	struct SETTINGS S=MakeSettings();
	CHECK(SettingsFromText(HEADER+"unknown = 3\nno sign\n= 4\n\n#volume = 9999\n"
		"mines at start = many\nreach at start = 5 cells\nbombs at start =\nsound = perhaps\n"
		"map = oldmap\nsend skins = yes",S));
	struct SETTINGS Expected=MakeSettings();
	strcpy(Expected.szSelMap,"oldmap");
	Expected.TELSVR=1;
	CHECK(IsSame(S,Expected));
}

static void TestOutOfRange(void)
{
	struct SETTINGS S=MakeSettings();
	CHECK(SettingsFromText(HEADER+"mines at start = 300\nreach at start = -1\nvolume = -99999999999999999999\n"
		"time of reversed keys = 5000000000\nplayer 1 team = 9\nlevel of computer players = 4\n"
		"player 1 name = "+std::string(100,'n')+"\nskin = "+std::string(300,'s')+"\nmap = circus\n",S));
	CHECK((S.GO.NBMINE==8)&&(S.GO.NBBLAST==1)&&(S.Volume==8500));
	CHECK((S.GO.REV_TOUT==0xffffffff)&&(S.GO.TEAM1==VOID_TEAM)&&(S.GO.BOTLEVEL==3));
	CHECK(SettingsFromText(HEADER+"player 2 name = "+std::string(30,'n')+"é\n",S)&&(S.Nom[1]==std::string(30,'n')));
	CHECK((strlen(S.Nom[0])==BMAX_NAME-1)&&(strlen(S.szSelSkin)==BMAX_PATH-1)&&(strcmp(S.szSelMap,"circus")==0));
}

//As another editor writes it
static void TestEditedByHand(void)
{
	struct SETTINGS S=MakeSettings();
	CHECK(SettingsFromText("\xEF\xBB\xBF# Settings\r\n"
		"format=1\r\n  volume\t=  9900 \r\nplayer 1 name=Zo\xC3\xA9\r\nplayer 2 name = Paul\r\nsound= yes \r\nskin =\r\n",S));
	CHECK((S.Volume==9900)&&(S.ENABLESON==1)&&(S.szSelSkin[0]=='\0'));
	CHECK((strcmp(S.Nom[0],"Zo\xC3\xA9")==0)&&(strcmp(S.Nom[1],"Paul")==0));
}

//A name is not a number, and a wrong one changes nothing
static void TestKeys(void)
{
	struct SETTINGS S=MakeSettings();
	CHECK(SettingsFromText(HEADER+"player 1 key up =  keypad 8 \nplayer 1 key down = Tab key\nplayer 1 key left =\n"
		"player 1 key right = 8\nplayer 1 key bomb = =\nplayer 4 key fake bomb = Left Alt\n",S));
	struct SETTINGS Expected=MakeSettings();
	Expected.C.Keys[0][0]=96;
	Expected.C.Keys[0][3]=37;
	Expected.C.Keys[0][4]=46;
	Expected.C.Keys[3][6]=226;
	CHECK(IsSame(S,Expected));
}

//As in the manual
static void TestDefaultKeys(void)
{
	const int KEYPAD_0=98,KEYPAD_PLUS=87,SPACE=44,LEFT_CTRL=224,LEFT_SHIFT=225,LEFT_ALT=226;
	const int RIGHT=79,LEFT=80,DOWN=81,UP=82,HOME=74,DELETE_KEY=76,END=77;
	const auto Letter=[](char Name) {return 4+Name-'A';};
	const auto Keypad=[](int Digit) {return 88+Digit;};
	//Up, down, left, right, bomb, detonator, fake bomb
	const int EXPECTED[MAX_PLAYERS][NUM_ACTIONS]={
		{Letter('E'),Letter('D'),Letter('S'),Letter('F'),LEFT_CTRL,LEFT_SHIFT,LEFT_ALT},
		{Keypad(8),Keypad(5),Keypad(4),Keypad(6),KEYPAD_0,Keypad(7),KEYPAD_PLUS},
		{Letter('I'),Letter('K'),Letter('J'),Letter('L'),SPACE,Letter('B'),Letter('N')},
		{UP,DOWN,LEFT,RIGHT,END,DELETE_KEY,HOME},
	};
	struct Controls C;
	SetDefaultControls(&C);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int a=0;a<NUM_ACTIONS;a++)
		{
			CHECK(C.Keys[p][a]==EXPECTED[p][a]);
		}
	}
}

//Files had the numbers of Windows and of DirectInput. The same places as before
static void TestKeysOfOldFile(void)
{
	struct SETTINGS S=MakeSettings();
	CHECK(SettingsFromText(HEADER+"player 1 key up = 8\nplayer 1 key down = 40\nplayer 1 key bomb = 9\n"
		"directinput = yes\nplayer 1 directinput up = 17\nplayer 1 directinput down = 208\n"
		"player 1 directinput bomb = 255\nplayer 1 directinput left = many\n",S));
	struct SETTINGS Expected=MakeSettings();
	Expected.C.Keys[0][0]=26; //W
	Expected.C.Keys[0][1]=81; //Down
	CHECK(IsSame(S,Expected));
}

static void TestDamaged(void)
{
	const struct SETTINGS Before=MakeSettings();
	struct SETTINGS S=Before;
	const std::string DAMAGED[]={
		"",
		"volume = 9900\n",
		"format = 2\nvolume = 9900\n",
		HEADER+"volume = 9900\n"+std::string(1,'\0'),
		HEADER+"volume = 9900\nplayer 1 name = \xC9milie\n", //Not UTF-8
		std::string(3000,'x'),
		std::string((const char*)&Before,sizeof(Before)), //As old versions saved them
	};
	for(const std::string& Text: DAMAGED)
	{
		CHECK(!SettingsFromText(Text,S));
		CHECK(IsSame(S,Before));
	}
}

static void TestEndOfLineInText(void)
{
	struct SETTINGS S=MakeSettings();
	strcpy(S.TM.F1TxtMsg,"a\r\nvolume = 10000");
	CHECK(SettingsFromText(SettingsToText(S),S));
	CHECK((S.Volume==9100)&&(strcmp(S.TM.F1TxtMsg,"a  volume = 10000")==0));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestDefaultRules);
	RUN(TestChosenRules);
	RUN(TestRulesTooHigh);
	RUN(TestRulesTooLow);
	RUN(TestRulesInRange);
	RUN(TestSettingsLimited);
	RUN(TestSavedAndLoaded);
	RUN(TestKnownFile);
	RUN(TestWrongLines);
	RUN(TestOutOfRange);
	RUN(TestEditedByHand);
	RUN(TestKeys);
	RUN(TestDefaultKeys);
	RUN(TestKeysOfOldFile);
	RUN(TestDamaged);
	RUN(TestEndOfLineInText);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
