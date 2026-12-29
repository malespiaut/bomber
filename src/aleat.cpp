#include "aleat.h"

static unsigned int State=1;

void SeedRand(unsigned int Seed)
{
	State=Seed;
	return;
}

int Rand(void)
{
	State=State*214013+2531011;
	return (State>>16)&0x7fff;
}

int randInt( int low, int high )
{
	int range = 1+ high - low;
	int num = Rand() % range;
	return( num + low );
}
