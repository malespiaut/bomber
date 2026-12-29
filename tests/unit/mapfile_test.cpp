#include "core/mapfile.h"
#include "core/game.h"
#include "check.h"

static struct MapPlan Plan;

static void Setup(void)
{
	Plan=DefaultMap();
}

static const std::string FLOOR_ROW(BOARD_WIDTH,' ');

//Rows of floor below the given ones
static std::string Complete(const std::string& Rows,int NbRows)
{
	std::string Text=Rows;
	for(int y=NbRows;y<BOARD_HEIGHT;y++)
		Text+=FLOOR_ROW+"\n";
	return Text;
}

static bool IsSame(const struct MapPlan& A,const struct MapPlan& B)
{
	return (memcmp(A.IsWall,B.IsWall,sizeof(A.IsWall))==0)&&(memcmp(A.Starts,B.Starts,sizeof(A.Starts))==0);
}

//Reads it over another map: nothing of that one may stay
static bool IsDamaged(const std::string& Text)
{
	memset(Plan.Starts,7,sizeof(Plan.Starts));
	Plan.IsWall[0][0]=true;
	return !ReadMap(Text,Plan)&&IsSame(Plan,DefaultMap());
}

static void TestDefaultMap(void)
{
	const uint8_t CORNERS[]={0,0,19,14,19,0,0,14};
	CHECK(memcmp(Plan.Starts,CORNERS,sizeof(CORNERS))==0);

	const std::string Row=" x x x x xx x x x x ";
	for(int x=0;x<BOARD_WIDTH;x++)
		for(int y=0;y<BOARD_HEIGHT;y++)
			CHECK(Plan.IsWall[x][y]==((y%2==1)&&(Row[x]=='x')));
}

static void TestWallsAndStarts(void)
{
	CHECK(ReadMap(Complete("x.X?                \n    2  1            \n",2),Plan));
	int NbWalls=0;
	for(int x=0;x<BOARD_WIDTH;x++)
		for(int y=0;y<BOARD_HEIGHT;y++)
			NbWalls+=Plan.IsWall[x][y];
	CHECK((NbWalls==2)&&Plan.IsWall[0][0]&&Plan.IsWall[2][0]);
	CHECK((Plan.Starts[0]==7)&&(Plan.Starts[1]==1));
	CHECK((Plan.Starts[2]==4)&&(Plan.Starts[3]==1));

	//The map does not place players 3 and 4
	CHECK((Plan.Starts[4]==19)&&(Plan.Starts[5]==0)&&(Plan.Starts[6]==0)&&(Plan.Starts[7]==14));
}

static void TestNoStarts(void)
{
	CHECK(ReadMap(Complete("",0),Plan));
	CHECK(memcmp(Plan.Starts,DefaultMap().Starts,sizeof(Plan.Starts))==0);

	//No fifth player
	CHECK(ReadMap(Complete("    0 5 9           \n",1),Plan));
	CHECK(memcmp(Plan.Starts,DefaultMap().Starts,sizeof(Plan.Starts))==0);
}

static void TestComments(void)
{
	const std::string Comment=";xxx 1 \xe9\xff\x1a\n";
	CHECK(ReadMap(Comment+Complete("x                   ;x\r\n"+Comment,1)+Comment,Plan));
	CHECK(Plan.IsWall[0][0]&&!Plan.IsWall[1][0]&&!Plan.IsWall[0][1]);

	CHECK(IsDamaged(";"));
	CHECK(IsDamaged(Complete("",1)+";no end of line"));
}

static void TestShortMaps(void)
{
	const std::string Whole=Complete("1",BOARD_HEIGHT)+std::string(BOARD_WIDTH*BOARD_HEIGHT-1,'x');
	CHECK(ReadMap(Whole,Plan));
	CHECK(Plan.IsWall[BOARD_WIDTH-1][BOARD_HEIGHT-1]);
	for(size_t Length=0;Length<Whole.size();Length++)
		CHECK(IsDamaged(Whole.substr(0,Length)));
	CHECK(IsDamaged(std::string(1000,'\n')));
}

static void TestLongMaps(void)
{
	CHECK(ReadMap(Complete("",0)+std::string(100000,'x')+"1"+std::string(10,'\0'),Plan));
	CHECK(IsSame(Plan,[]{struct MapPlan Empty=DefaultMap();memset(Empty.IsWall,0,sizeof(Empty.IsWall));return Empty;}()));
}

static void TestBinary(void)
{
	std::string All;
	for(int c=0;c<256;c++)
		All+=(char)c;
	CHECK(IsDamaged(All+All+All));

	for(int c=0;c<256;c++)
	{
		const bool IsText=((c>=' ')&&(c<0xff))||(c=='\t');
		const bool IsSkipped=(c=='\n')||(c=='\r')||(c==';');
		const std::string Text=std::string(1,(char)c)+Complete("",0);
		if(IsSkipped)
			continue;
		CHECK(IsText?ReadMap(Text,Plan):IsDamaged(Text));
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestDefaultMap);
	RUN(TestWallsAndStarts);
	RUN(TestNoStarts);
	RUN(TestComments);
	RUN(TestShortMaps);
	RUN(TestLongMaps);
	RUN(TestBinary);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
