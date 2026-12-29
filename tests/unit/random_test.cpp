#include "core/random.h"
#include "check.h"

static void Setup(void)
{
}

//What rand() of Windows gives. game_test compares the two over a longer time
static void TestAsWindows(void)
{
	const int FIRST[]={41,18467,6334,26500,19169,15724,11478,29358,26962,24464};
	Random R;
	for(int Expected: FIRST)
		CHECK(NextRandom(R)==Expected);

	R.State=0xffffffff;
	CHECK(NextRandom(R)==35);
}

static void TestBetween(void)
{
	Random R;
	int Count[3]={};
	for(int d=0;d<3000;d++)
	{
		const int n=RandomBetween(R,-1,1);
		CHECK((n>=-1)&&(n<=1));
		if((n>=-1)&&(n<=1))
			Count[n+1]++;
	}
	CHECK((Count[0]>900)&&(Count[1]>900)&&(Count[2]>900));
	CHECK(RandomBetween(R,5,5)==5);
}

static void TestApart(void)
{
	Random A,B;
	NextRandom(A);
	CHECK(NextRandom(B)==41);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestAsWindows);
	RUN(TestBetween);
	RUN(TestApart);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
