#ifndef _CORE_RANDOM_H_
#define _CORE_RANDOM_H_
#include <cstdint>

//The only source of chance: the generator of the Windows C library, so that a
//seed gives the same match on every system
struct Random
{
	uint32_t State=1; //Set it to the seed
};

int NextRandom(Random& R); //0 to 32767
int RandomBetween(Random& R,int Low,int High); //Both included
#endif
