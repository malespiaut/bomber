//Who may send what, and when
#include "net/gate.h"
#include <fstream>
#include "check.h"
#include "smallestmessages.h"

static void Setup(void) {}

static const int NUM_STAGES=int(Stage::Playing)+1;

//A letter for each stage in which a message may come: C connected, G greeted, W welcomed, R ruled, P playing
static std::string StagesOf(const Message& M,Side From)
{
	std::string Stages;
	for(int s=0;s<NUM_STAGES;s++)
	{
		if(MayCome(M,From,Stage(s)))
		{
			Stages+="CGWRP"[s];
		}
	}
	return Stages;
}

static void TestStages(void)
{
	const struct {const char* FromClient; const char* FromHost;} EXPECTED[]={
		{"C",""}, //HELLO
		{"","G"}, //REFUSED
		{"G",""}, //JOIN
		{"","G"}, //WELCOME
		{"","WRP"}, //RULES
		{"","RP"}, //CHANGES
		{"","GWRP"}, //PLACES
		{"P",""}, //MOVES
		{"P",""}, //CHAT
		{"","WRP"}, //SAID
		{"","WRP"}, //HEIRS
		{"","WRP"}, //LEAVING
		{"","RP"}, //SKIN
		{"P",""}, //GET
		{"","RP"}, //BLOCK
	};
	const std::vector<Message> All=SmallestMessages();
	CHECK(All.size()==std::size(EXPECTED));
	for(size_t m=0;m<All.size();m++)
	{
		CHECK(All[m].index()==m);
		CHECK(StagesOf(All[m],Side::Client)==EXPECTED[m].FromClient);
		CHECK(StagesOf(All[m],Side::Host)==EXPECTED[m].FromHost);
	}
}

//The document names the sender first
static void TestDocument(void)
{
	std::ifstream F("../../docs/protocol.md");
	std::string Line;
	const std::vector<Message> All=SmallestMessages();
	size_t NumFound=0;
	while(std::getline(F,Line))
	{
		int Number=0;
		char Name[32]="",From[32]="";
		if((sscanf(Line.c_str(),"| %d | `%31[^`]` | %31[a-z],",&Number,Name,From)==3)&&(Number>=1)&&(size_t(Number)<=All.size()))
		{
			NumFound++;
			CHECK(StagesOf(All[Number-1],strcmp(From,"host")==0?Side::Client:Side::Host).empty());
		}
	}
	CHECK(NumFound==All.size());
}

static void TestOwnPlayers(void)
{
	MovesMessage Moves={1,1,{}};
	CHECK(IsForOwn(Moves,2,1)&&!IsForOwn(Moves,2,2)&&!IsForOwn(Moves,2,0));
	ChatMessage Chat={1,ChatTo::All,NOBODY_THERE,0,"a"};
	CHECK(IsForOwn(Chat,2,0)&&!IsForOwn(Chat,1,1));
	Chat.From=3;
	CHECK(!IsForOwn(Chat,3,3));
	CHECK(IsForOwn(GetBlockMessage{},0,0));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestStages);
	RUN(TestDocument);
	RUN(TestOwnPlayers);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
