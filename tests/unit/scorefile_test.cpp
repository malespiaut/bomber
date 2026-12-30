#include "core/scorefile.h"
#include "core/text.h"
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

static std::string File; //The same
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
	File="BSCR"+std::string((const char*)Records,sizeof(Records));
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

static bool IsSame(const SavedScore& A,const SavedScore& B)
{
	return (strcmp(A.Name,B.Name)==0)&&(A.Kills==B.Kills)&&(A.Suicides==B.Suicides)&&(A.Rounds==B.Rounds);
}

static SavedScore InUtf8(SavedScore Score)
{
	strcpy(Score.Name,ToUtf8(Score.Name).c_str());
	return Score;
}

//It has more bytes in UTF-8 than there is room for
static void TestLongOldName(void)
{
	SavedScore Old={"",1,2,3};
	memset(Old.Name,0xe9,sizeof(Old.Name)-1);
	const ScoreRecord Record=EncodeScore(Old);
	std::vector<SavedScore> Scores;
	CHECK(ReadScores("BSCR"+std::string((const char*)Record.Bytes,sizeof(Record)),Scores)&&(Scores.size()==1));
	CHECK(strcmp(Scores[0].Name,"ééééééééééééééé")==0);
}

static void TestLoadedAndSaved(void)
{
	std::vector<SavedScore> Scores;
	CHECK(ReadScores(File,Scores)&&(Scores.size()==NB_SAVED));
	for(int s=0;s<NB_SAVED;s++)
		CHECK(IsSame(Scores[s],InUtf8(SAVED[s])));

	std::string Saved=File;
	CHECK(AddScores(Saved,{})&&(Saved==File));
	std::string New;
	std::vector<SavedScore> Again;
	CHECK(AddScores(New,Scores)&&(New.size()==File.size())&&ReadScores(New,Again)&&(Again.size()==NB_SAVED));
	for(int s=0;s<NB_SAVED;s++)
		CHECK(IsSame(Again[s],InUtf8(SAVED[s])));
}

static void TestAddsUp(void)
{
	std::string Data=File;
	CHECK(AddScores(Data,{{"New",1,2,3},{"Émilie",1,1,1}}));
	std::vector<SavedScore> Scores;
	CHECK(ReadScores(Data,Scores)&&(Scores.size()==NB_SAVED+1));
	CHECK(IsSame(Scores[2],{"Émilie",0x01020305,0x05060709,0x090a0b0d}));
	CHECK(IsSame(Scores[NB_SAVED],{"New",1,2,3}));

	//The other records keep all their bytes, also the unused ones
	const size_t Third=4+2*sizeof(ScoreRecord);
	CHECK(Data.compare(0,Third,File,0,Third)==0);
	CHECK(Data.compare(Third+sizeof(ScoreRecord),sizeof(ScoreRecord),File,Third+sizeof(ScoreRecord),sizeof(ScoreRecord))==0);
}

static void TestDamagedFile(void)
{
	std::string Data="not scores";
	std::vector<SavedScore> Scores={SAVED[0]};
	CHECK(!ReadScores(Data,Scores)&&!ReadScores("",Scores)&&(Scores.size()==1));
	CHECK(!AddScores(Data,Scores)&&(Data=="not scores"));
	Data=File;
	Data[4+3*sizeof(ScoreRecord)]^=1;
	const std::string Before=Data;
	CHECK(!AddScores(Data,Scores)&&(Data==Before));
}

static void TestCutFile(void)
{
	std::string Data=File.substr(0,File.size()-1);
	std::vector<SavedScore> Scores;
	CHECK(AddScores(Data,{{"New",1,2,3}})&&ReadScores(Data,Scores)&&(Scores.size()==NB_SAVED));
	CHECK(IsSame(Scores[NB_SAVED-1],{"New",1,2,3}));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestReadsFile);
	RUN(TestWritesSameBytes);
	RUN(TestDamaged);
	RUN(TestNameWithoutEnd);
	RUN(TestLongOldName);
	RUN(TestLoadedAndSaved);
	RUN(TestAddsUp);
	RUN(TestDamagedFile);
	RUN(TestCutFile);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
