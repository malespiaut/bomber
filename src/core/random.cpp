#include "core/random.h"

int NextRandom(Random& R)
{
	R.State=R.State*214013+2531011;
	return (R.State>>16)&0x7fff;
}

int RandomBetween(Random& R,int Low,int High)
{
	return Low+NextRandom(R)%(1+High-Low);
}
