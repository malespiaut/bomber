#include <windows.h>
#include "clock.h"

static struct ClockTime ReadRealClock(void)
{
	struct ClockTime Time;
	LARGE_INTEGER Value;
	Time.Freq=QueryPerformanceFrequency(&Value)?Value.QuadPart:0;
	QueryPerformanceCounter(&Value);
	Time.Count=Value.QuadPart;
	return Time;
}

struct ClockTime (*ReadClock)(void)=ReadRealClock;
