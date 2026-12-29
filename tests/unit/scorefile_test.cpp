#include "core/scorefile.h"
#include "check.h"

static const int SIGN_SIZE=4;
static const int CHECKSUM_AT=44;

//What game_test.cpp put into scores.dat, in the order of the file
static const SavedScore SAVED[]={
	{"Player 1",307,25,101},
	{"a name of thirty-one characters",2,1,3},
	{"\xC9milie",0x01020304,0x05060708,0x090a0b0c},
	{"",0,0,1},
};
static const int NB_SAVED=sizeof(SAVED)/sizeof(SAVED[0]);

static ScoreRecord Records[NB_SAVED]; //As the Windows game wrote them in 2026

static void Setup(void)
{
	memset(Records,0,sizeof(Records));
	FILE* F=fopen("scores.dat","rb");
	CHECK(F!=NULL);
	if(F==NULL)
		return;
	CHECK(fseek(F,SIGN_SIZE,SEEK_SET)==0);
	CHECK(fread(Records,sizeof(ScoreRecord),NB_SAVED,F)==NB_SAVED);
	CHECK(fgetc(F)==EOF);
	fclose(F);
}

static void TestReadsFile(void)
{
	for(int s=0;s<NB_SAVED;s++)
	{
		SavedScore Read={};
		CHECK(DecodeScore(Records[s],Read));
		CHECK(memcmp(Read.Name,SAVED[s].Name,sizeof(Read.Name))==0);
		CHECK((Read.Kills==SAVED[s].Kills)&&(Read.Suicides==SAVED[s].Suicides)&&(Read.Rounds==SAVED[s].Rounds));
	}
}

static void TestWritesSameBytes(void)
{
	for(int s=0;s<NB_SAVED;s++)
	{
		const ScoreRecord Written=EncodeScore(SAVED[s]);
		CHECK(memcmp(Written.Bytes,Records[s].Bytes,CHECKSUM_AT+1)==0);
		for(size_t b=CHECKSUM_AT+1;b<sizeof(Written.Bytes);b++)
			CHECK(Written.Bytes[b]==0);
	}
}

static void TestDamaged(void)
{
	for(int b=0;b<=CHECKSUM_AT;b++)
	{
		SavedScore Read={"before",1,2,3};
		ScoreRecord Damaged=Records[0];
		Damaged.Bytes[b]^=1;
		CHECK(!DecodeScore(Damaged,Read));
		CHECK((strcmp(Read.Name,"before")==0)&&(Read.Kills==1));
	}
}

//A good checksum, but a name that would never stop
static void TestNameWithoutEnd(void)
{
	SavedScore Wrong={};
	memset(Wrong.Name,'n',sizeof(Wrong.Name));
	SavedScore Read;
	CHECK(!DecodeScore(EncodeScore(Wrong),Read));
	Wrong.Name[31]=0;
	CHECK(DecodeScore(EncodeScore(Wrong),Read));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestReadsFile);
	RUN(TestWritesSameBytes);
	RUN(TestDamaged);
	RUN(TestNameWithoutEnd);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
