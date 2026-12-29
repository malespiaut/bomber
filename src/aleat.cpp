#include <windows.h>

int randInt( int low, int high )
{
	int range = 1+ high - low;
	int num = rand() % range;
	return( num + low );
}
