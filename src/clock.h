#ifndef _CLOCK_H_
#define _CLOCK_H_
struct ClockTime
{
	LONGLONG Count;
	LONGLONG Freq; //Counts per second, 0 when there is no clock
};

//The only source of time. Tests replace it
extern struct ClockTime (*ReadClock)(void);
#endif
