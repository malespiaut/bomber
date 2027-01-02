//What the player can type to join a game
#include "net/address.h"
#include "check.h"

static void Setup(void) {}

static void TestNumbers(void)
{
	const struct {const char* szText; uint32_t Ip; uint16_t Port;} GOOD[]={
		{"192.168.1.2",0xc0a80102,GAME_PORT},
		{"192.168.1.2:31999",0xc0a80102,31999},
		{"  127.0.0.1:1  ",0x7f000001,1},
		{"1.0.0.0:65535",0x01000000,65535},
		{"223.255.255.255",0xdfffffff,GAME_PORT},
		{"010.000.000.009",0x0a000009,GAME_PORT},
	};
	for(const auto& T: GOOD)
	{
		const auto Read=ReadAddress(T.szText);
		CHECK(Read&&Read->Name.empty()&&(Read->At.Ip==T.Ip)&&(Read->At.Port==T.Port));
	}
}

static void TestNames(void)
{
	for(const std::string& Name: {"localhost","my-pc.example.org","PC_2","1a","1.2.3.x"})
	{
		auto Read=ReadAddress(Name);
		CHECK(Read&&(Read->Name==Name)&&(Read->At.Port==GAME_PORT));
		Read=ReadAddress(" "+Name+":32001");
		CHECK(Read&&(Read->Name==Name)&&(Read->At.Port==32001));
	}
	CHECK(ReadAddress(std::string(253,'a')));
}

static void TestWrong(void)
{
	for(const std::string& Text: {"","   ",":","31999",":31999","1.2.3","1.2.3.4.5","1.2.3.256","1.2.3.","1..2.3",".1.2.3","1.2.3.4:","1.2.3.4:0","1.2.3.4:65536",
		"1.2.3.4:99999999999999999999","1.2.3.4:-1","1.2.3.4:+1","1.2.3.4:5:6","0.0.0.0","224.0.0.1","255.255.255.255","::1","fe80::1","a b","é.fr","a/b","-:x",".a","99999999999999.1.1.1"})
	{
		if(ReadAddress(Text))
		{
			printf("\"%s\"\n",Text.c_str());
			CHECK(!"refused");
		}
	}
	CHECK(!ReadAddress(std::string(254,'a')));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestNumbers);
	RUN(TestNames);
	RUN(TestWrong);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
