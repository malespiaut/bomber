#include "core/settings.h"
#include "check.h"

static void Setup(void)
{
}

static void TestRulesTooHigh(void)
{
	struct GameOptions GO;
	memset(&GO,0xff,sizeof(GO));
	LimitGameOptions(&GO);
	CHECK((GO.MORTPNT==32)&&(GO.AKPNT==32));
	CHECK((GO.SIMULBOMB==50)&&(GO.NBBOMB==50)&&(GO.NBMINE==8)&&(GO.NBBLAST==20));
	CHECK((GO.BLOC_COND==100)&&(GO.SDDEATH_TOUT==1000000));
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

	S.FILE_BLOCK_SIZE=0;
	LimitSettings(&S);
	CHECK(S.FILE_BLOCK_SIZE==MIN_FILE_BLOCK);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestRulesTooHigh);
	RUN(TestRulesTooLow);
	RUN(TestRulesInRange);
	RUN(TestSettingsLimited);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
