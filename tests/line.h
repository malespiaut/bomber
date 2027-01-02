//A bad line for network tests
#ifndef _LINE_H_
#define _LINE_H_
#include <cstdint>
#include <random>

struct Line
{
	int DelayMs=0; //Each way
	int JitterMs=0; //Comes on top, by chance: so a later packet can arrive first
	int LossPercent=0; //Each way
	bool IsCut=false; //Nothing passes
	int BytesPerMs=0; //Each way, what comes too fast waits. 0: no limit. Only in memory
};

inline bool IsLost(const Line& L,std::mt19937& Dice)
{
	return int(Dice()%100)<L.LossPercent;
}

inline uint32_t TripMs(const Line& L,std::mt19937& Dice)
{
	return L.DelayMs+(L.JitterMs>0?Dice()%(L.JitterMs+1):0);
}
#endif
