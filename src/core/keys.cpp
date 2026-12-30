#include "core/keys.h"
#include "core/player.h"

static const uint32_t REPEAT_MS=250;

//Between two repeats, every second step does nothing
static bool Repeat(bool IsHeld,bool WasDone,uint32_t& DoneAt,uint32_t Now)
{
	if(!IsHeld||(WasDone&&(Now-DoneAt<=REPEAT_MS)))
	{
		return false;
	}
	DoneAt=Now;
	return true;
}

void ReadKeys(Bomber& P,const Actions& Held,uint32_t Now)
{
	const Actions Before=P.Does;
	P.Does=Held;

	//Up and down count more when two keys go down at once
	if((Held.Left&&!Before.Left)||(Held.Right&&!Before.Right))
	{
		P.LastAxis=Axis::Horizontal;
	}
	if((Held.Up&&!Before.Up)||(Held.Down&&!Before.Down))
	{
		P.LastAxis=Axis::Vertical;
	}

	P.Does.Bomb=Repeat(Held.Bomb,Before.Bomb,P.BombKeyAt,Now);
	P.Does.Fake=Repeat(Held.Fake,Before.Fake,P.FakeKeyAt,Now);
	P.Does.Detonator=Held.Detonator&&!P.IsDetonatorHeld;
	P.IsDetonatorHeld=Held.Detonator;
}
