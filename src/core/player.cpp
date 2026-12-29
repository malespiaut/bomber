#include "core/game.h"
#include <cmath>

int TileOf(float Position)
{
	return (int)lrintf(Position)/TILE_PIXELS;
}

bool IsSameTeam(const Bomber& A,const Bomber& B)
{
	return (A.Team!=VOID_TEAM)&&(A.Team==B.Team);
}
