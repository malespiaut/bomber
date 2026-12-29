#ifndef _ALEAT_H_
#define _ALEAT_H_
//The only source of chance: the generator of the Windows C library, so that a
//seed gives the same match on every system
void SeedRand(unsigned int Seed);
int Rand(void); //0 to 32767
int randInt(int,int);
#endif
