#include "core/keys.h"
#include "core/player.h"
#include "check.h"

static struct Bomber P;
static struct Actions Held;

static void Setup(void)
{
	P={};
	Held={};
}

static void TestArrows(void)
{
	Held.Left=true;
	ReadKeys(P,Held,1000);
	CHECK(P.Does.Left&&!P.Does.Right&&!P.Does.Up&&!P.Does.Down);
	ReadKeys(P,Held,1010);
	CHECK(P.Does.Left);
	Held.Left=false;
	ReadKeys(P,Held,1020);
	CHECK(!P.Does.Left);
}

static void TestLastArrow(void)
{
	CHECK(P.LastAxis==Axis::None);
	Held.Right=true;
	ReadKeys(P,Held,1000);
	CHECK(P.LastAxis==Axis::Horizontal);
	Held.Down=true;
	ReadKeys(P,Held,1010);
	CHECK(P.LastAxis==Axis::Vertical);
	ReadKeys(P,Held,1020); //Only a key that goes down counts
	CHECK(P.LastAxis==Axis::Vertical);
	Held.Left=true;
	ReadKeys(P,Held,1030);
	CHECK(P.LastAxis==Axis::Horizontal);
	Held={};
	ReadKeys(P,Held,1040);
	CHECK(P.LastAxis==Axis::Horizontal);

	Held.Left=Held.Up=true;
	ReadKeys(P,Held,1050);
	CHECK(P.LastAxis==Axis::Vertical);
}

static void TestBombKeys(void)
{
	Held.Bomb=Held.Fake=true;
	ReadKeys(P,Held,1000);
	CHECK(P.Does.Bomb&&P.Does.Fake);
	ReadKeys(P,Held,1010);
	CHECK(!P.Does.Bomb&&!P.Does.Fake);
	ReadKeys(P,Held,1020);
	CHECK(P.Does.Bomb&&P.Does.Fake);
	ReadKeys(P,Held,1020+250);
	CHECK(!P.Does.Bomb&&!P.Does.Fake);

	ReadKeys(P,Held,2000);
	ReadKeys(P,Held,2000+251); //A long step
	CHECK(P.Does.Bomb&&P.Does.Fake);

	Held={};
	ReadKeys(P,Held,3000);
	CHECK(!P.Does.Bomb&&!P.Does.Fake);
}

static void TestDetonatorKey(void)
{
	Held.Detonator=true;
	ReadKeys(P,Held,1000);
	CHECK(P.Does.Detonator);
	for(int t=0;t<100;t++)
	{
		ReadKeys(P,Held,1010+10*t);
		CHECK(!P.Does.Detonator);
	}
	Held.Detonator=false;
	ReadKeys(P,Held,3000);
	Held.Detonator=true;
	ReadKeys(P,Held,3010);
	CHECK(P.Does.Detonator);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestArrows);
	RUN(TestLastArrow);
	RUN(TestBombKeys);
	RUN(TestDetonatorKey);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
