#include "core/keyboard.h"
#include "check.h"
#include <set>

static void Setup(void)
{
}

static void TestNames(void)
{
	CHECK(strcmp(KeyName(26),"W")==0);
	CHECK(strcmp(KeyName(PLACE_LEFT_ALT),"Left Alt")==0);
	CHECK((KeyName(0)[0]=='\0')&&(KeyName(255)[0]=='\0'));
	CHECK((FindKey("Keypad 8")==96)&&(FindKey("keypad 8")==96)&&(FindKey("w")==26)&&(FindKey("=")==46));
	CHECK((FindKey("")==0)&&(FindKey("Keypad")==0)&&(FindKey("Keypad 88")==0)&&(FindKey("69")==0));
}

//Each key has its own name and number
static void TestThereAndBack(void)
{
	std::set<uint8_t> Scans;
	int NbKeys=0;
	for(int p=1;p<256;p++)
	{
		if(KeyName(p)[0]=='\0')
		{
			CHECK(ScanOfPlace(p)==0);
			continue;
		}
		NbKeys++;
		CHECK(FindKey(KeyName(p))==p);
		CHECK(PlaceOfScan(ScanOfPlace(p))==p);
		Scans.insert(ScanOfPlace(p));
	}
	CHECK((NbKeys>=100)&&((int)Scans.size()==NbKeys)&&(Scans.count(0)==0));
	CHECK((PlaceOfScan(0)==0)&&(PlaceOfScan(0xff)==0));
}

//The numbers of dinput.h
static void TestDirectInput(void)
{
	const struct {uint8_t Number; const char* Name;} KNOWN[]={
		{0x12,"E"},{0x48,"Keypad 8"},{0xc8,"Up"},{0x1d,"Left Ctrl"},{0x9d,"Right Ctrl"},{0x2a,"Left Shift"},
		{0x38,"Left Alt"},{0xd3,"Delete"},{0x4e,"Keypad +"},{0x45,"Numlock"},{0xc5,"Pause"},{0x56,"NonUSBackslash"},
	};
	for(const auto& K: KNOWN)
	{
		CHECK(strcmp(KeyName(PlaceOfDirectInput(K.Number)),K.Name)==0);
	}
	CHECK((PlaceOfDirectInput(0)==0)&&(PlaceOfDirectInput(0xff)==0));
}

static void TestMessages(void)
{
	CHECK(PlaceOfMessage('E',0x120001)==FindKey("E"));
	CHECK(PlaceOfMessage(0x26,0x1480001)==FindKey("Up"));
	CHECK(PlaceOfMessage(0x26,0xc0480001)==FindKey("Keypad 8")); //Released, without Num Lock
	CHECK((PlaceOfMessage(0x13,0x450001)==PLACE_PAUSE)&&(PlaceOfMessage(0x90,0x1450001)==PLACE_NUMLOCK)&&(PlaceOfMessage(0x5d,0x15d0001)==PLACE_MENU));
	//As Wine sends them
	CHECK((PlaceOfMessage(0x13,0x1d0001)==PLACE_PAUSE)&&(PlaceOfMessage(0x90,0x450001)==PLACE_NUMLOCK)&&(PlaceOfMessage(0x5d,0x5f0001)==PLACE_MENU));
	CHECK(PlaceOfMessage(0xff,0x7f0001)==0);
}

static void TestGameKeys(void)
{
	for(const char* szName: {"1","4","Tab","Escape","F1","F8","F12","Pause","Application"})
	{
		CHECK(IsGameKey(FindKey(szName)));
	}
	for(const char* szName: {"","5","0","F9","F11","Return","Keypad 1","E","Left Alt"})
	{
		CHECK(!IsGameKey(FindKey(szName)));
	}
}

static void TestHeld(void)
{
	HeldKeys K;
	CHECK(!K.IsHeld(4));
	K.Press(4);
	K.Press(255);
	K.NextStep();
	CHECK(K.IsHeld(4)&&K.IsHeld(255)&&!K.IsHeld(5));
	K.Release(4);
	CHECK(!K.IsHeld(4)&&K.IsHeld(255));
	K.ReleaseAll();
	CHECK(!K.IsHeld(255));
}

static void TestShortPress(void)
{
	HeldKeys K;
	K.Press(4);
	K.Release(4);
	CHECK(K.IsHeld(4));
	K.NextStep();
	CHECK(!K.IsHeld(4));
	K.Press(4);
	K.ReleaseAll();
	CHECK(!K.IsHeld(4));
}

//SDL has places up to 511, and 0 for a key that it does not know
static void TestUnknownKeys(void)
{
	HeldKeys K;
	for(const int Place: {-1,0,256,511})
	{
		K.Press(Place);
		K.Release(Place);
	}
	for(int p=0;p<256;p++)
	{
		CHECK(!K.IsHeld(p));
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestNames);
	RUN(TestThereAndBack);
	RUN(TestDirectInput);
	RUN(TestMessages);
	RUN(TestGameKeys);
	RUN(TestHeld);
	RUN(TestShortPress);
	RUN(TestUnknownKeys);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
