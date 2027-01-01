#include "net/messages.h"
#include <functional>
#include <random>
#include "core/bomb.h"
#include "check.h"

static void Setup(void) {}

static const std::string LETTERS="\xC3\xA9\xE2\x82\xAC\xF0\x9F\x92\xA3"; //Of two, three and four bytes

//Text with zeros inside
template<size_t Size> static std::string Raw(const char (&Text)[Size])
{
	return std::string(Text,Size-1);
}

static GameOptions Limits(void)
{
	GameOptions GO={};
	memset(GO.BonusRepart,255,sizeof(GO.BonusRepart));
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		GO.StartPos[2*p]=19;
		GO.StartPos[2*p+1]=14;
	}
	GO.NBBOMB=GO.SIMULBOMB=50;
	GO.NBBLAST=20;
	GO.BLOC_COND=100;
	GO.NBMINE=8;
	GO.MORTPNT=GO.AKPNT=32;
	GO.RETNUCL=GO.DISPRETNUCL=GO.CANREV=GO.TEAMPLAY=1;
	GO.REV_TOUT=GO.MCH_TOUT=UINT32_MAX;
	GO.SDDEATH_TOUT=1000000;
	GO.BOTLEVEL=3;
	return GO;
}

static GameOptions Smallest(void)
{
	GameOptions GO={};
	GO.NBBLAST=1;
	return GO;
}

static GameOptions SomeOptions(void)
{
	GameOptions GO={};
	for(int b=0;b<=NUM_BONUS;b++)
	{
		GO.BonusRepart[b]=0x41+b;
	}
	for(int c=0;c<2*MAX_PLAYERS;c++)
	{
		GO.StartPos[c]=1+c;
	}
	GO.NBBOMB=2;
	GO.NBBLAST=3;
	GO.BLOC_COND=80;
	GO.SIMULBOMB=9;
	GO.NBMINE=4;
	GO.MORTPNT=5;
	GO.AKPNT=6;
	GO.DISPRETNUCL=GO.TEAMPLAY=1;
	GO.REV_TOUT=0x01020304;
	GO.MCH_TOUT=0x05060708;
	GO.SDDEATH_TOUT=0x0a0b0c;
	GO.BOTLEVEL=2;
	return GO;
}

//Each message with the bytes that the document asks for
struct Known
{
	Message What;
	std::string Bytes;
};

static std::vector<Known> KnownMessages(void)
{
	const Walk LeftDown={LOOK_LEFT,-1,1};
	return {
		{HelloMessage{0x0102},Raw("\x01" "BOMB" "\x02\x01")},
		{RefusedMessage{RefuseReason::Full,0x0102},Raw("\x02" "\x02" "\x02\x01")},
		{JoinMessage{JoinKind::Play,{{"Zo\xC3\xA9",2,false},{"Bot",0,true}}},
			Raw("\x03" "\x00\x02" "\x04Zo\xC3\xA9\x02\x00" "\x03" "Bot\x00\x01")},
		{WelcomeMessage{7,9,true,"My game"},Raw("\x04" "\x07\x09\x01" "\x07My game")},
		{RulesMessage{SomeOptions(),"circus"},
			Raw("\x05" "ABCDEFGHIJKLMNOPQR" "\x01\x02\x03\x04\x05\x06\x07\x08" "\x02\x03\x50\x09\x04\x05\x06" "\x0a"
				"\x04\x03\x02\x01" "\x08\x07\x06\x05" "\x0c\x0b\x0a\x00" "\x02" "\x06" "circus")},
		{ChangesMessage{0x01020304,0x05060708,false,
				{{MatchEventType::Killed,2,{0,0},1},{MatchEventType::BombExploded,3,{19,14},NOBODY_THERE}},
				{
					TileRecord{{18,13},{TILE_FLOOR,17,15,3}},
					BombRecord{3,95,{1,2},PICTURE_NORMAL,0x11121314,4,5,1},
					BombGoneRecord{1,2},
					BlastRecord{2,255,{3,4},TILE_CRATE,0x21222324},
					BlastGoneRecord{3,250},
					PlayerRecord{1,0xfe,true,false,true,false,true,false,"Al",1,{0x0110,0x0120},8,9,7,6,5,BOMB_SHORT,
						0x31323334,0x41424344,0x5152,0x6162,0x71727374},
					PlayerLeftRecord{2},
					MatchRecord{1,2,3,true,4,5,1,6},
					LeftScoreRecord{7,0,"Bo",1,2,3},
					LeftScoreRecord{6,2,"",4,5,6},
				}},
			Raw("\x06" "\x04\x03\x02\x01" "\x08\x07\x06\x05" "\x00"
				"\x02\x00" "\x07\x02\x00\x00\x01" "\x01\x03\x13\x0e\xff"
				"\x0a\x00"
				"\x01\x12\x0d\x03\x11\x0f\x03"
				"\x02\x03\x5f\x01\x02\x05\x14\x13\x12\x11\x04\x05\x01"
				"\x03\x01\x02"
				"\x04\x02\xff\x03\x04\x02\x24\x23\x22\x21"
				"\x05\x03\xfa"
				"\x06\x01\xfe\x15\x02" "Al" "\x01\x10\x01\x20\x01\x08\x09\x07\x06\x05\x04"
				"\x34\x33\x32\x31" "\x44\x43\x42\x41" "\x52\x51\x62\x61" "\x74\x73\x72\x71"
				"\x07\x02"
				"\x08\x01\x00\x00\x00\x02\x00\x00\x00\x03\x00\x00\x00\x01\x04\x00\x00\x00\x05\x01\x06"
				"\x09\x07\x00\x02" "Bo" "\x01\x00\x00\x00\x02\x00\x00\x00\x03\x00\x00\x00"
				"\x09\x06\x02\x00" "\x04\x00\x00\x00\x05\x00\x00\x00\x06\x00\x00\x00")},
		{PlacesMessage{0x01020304,0x05060708,9,0x0a0b0c0d,{{{16,17},LeftDown,0x0102},{{624,464},{LOOK_DOWN,1,-1},0}}},
			Raw("\x07" "\x04\x03\x02\x01" "\x08\x07\x06\x05" "\x09" "\x0d\x0c\x0b\x0a"
				"\x02" "\x10\x00\x11\x00\x91\x02\x01" "\x70\x02\xd0\x01\x64\x00\x00")},
		{MovesMessage{0x01020304,2,{
				{0xfffffffe,{{{16,16},1,LeftDown,Deed::None},{{32,48},2,{LOOK_UP,0,-1},Deed::FakeBomb}}},
				{1,{{{18,16},3,LeftDown,Deed::Mine},{{34,48},4,{LOOK_RIGHT,0,0},Deed::Bomb}}}}},
			Raw("\x08" "\x04\x03\x02\x01" "\x02\x02"
				"\xfe\xff\xff\xff" "\x10\x00\x10\x00\x01\x91\x00" "\x20\x00\x30\x00\x02\x43\x04"
				"\x01\x00\x00\x00" "\x12\x00\x10\x00\x03\x91\x03" "\x22\x00\x30\x00\x04\x02\x01")},
		{ChatMessage{1,ChatTo::Player,3,4,"Hi"},Raw("\x09" "\x01\x02\x03\x04" "\x02Hi")},
		{SaidMessage{NOBODY_THERE,ChatTo::Team,"Yo"},Raw("\x0a" "\xff\x01" "\x02Yo")},
		{HeirsMessage{{{2,0xC0A80102,31998,true},{3,0,1,false}}},
			Raw("\x0b" "\x02" "\x02\x02\x01\xa8\xc0\xfe\x7c\x01" "\x03\x00\x00\x00\x00\x01\x00\x00")},
		{LeavingMessage{LeaveReason::TooManyMessages},Raw("\x0c" "\x02")},
		{SkinMessage{"winter",{{"sprites.bmp",0x01020304>>1},{"b.WAV",5}}},
			Raw("\x0d" "\x06winter" "\x02" "\x0bsprites.bmp\x82\x01\x81\x00" "\x05" "b.WAV\x05\x00\x00\x00")},
		{GetBlockMessage{15,0x0102},Raw("\x0e" "\x0f\x02\x01\x00\x00")},
		{BlockMessage{2,0x0103,std::string("a\0\xff",3)},Raw("\x0f" "\x02\x03\x01\x00\x00" "\x03\x00" "a\x00\xff")},
	};
}

static std::vector<Message> SmallestMessages(void)
{
	return {HelloMessage{0},RefusedMessage{RefuseReason(0),0},JoinMessage{JoinKind::Watch,{}},WelcomeMessage{1,1,false,""},
		RulesMessage{Smallest(),""},ChangesMessage{1,0,false,{},{}},PlacesMessage{0,0,0,0,{}},MovesMessage{1,0,{}},
		ChatMessage{0,ChatTo::All,NOBODY_THERE,0,"a"},SaidMessage{0,ChatTo::All,"a"},HeirsMessage{},
		LeavingMessage{LeaveReason::HostLeaves},SkinMessage{},GetBlockMessage{0,0},BlockMessage{0,0,"a"}};
}

static std::string Full(size_t Size)
{
	return LETTERS+std::string(Size-LETTERS.size(),'x');
}

static std::vector<SkinFile> ManyFiles(int Count,uint32_t Size)
{
	std::vector<SkinFile> Files;
	for(int f=0;f<Count;f++)
	{
		Files.push_back({std::string(1,char('a'+f))+Full(58)+".bmp",Size});
	}
	return Files;
}

//All that one step can change at once
static ChangesMessage WholeMatch(void)
{
	const Cell Last={BOARD_WIDTH-1,BOARD_HEIGHT-1};
	ChangesMessage M={UINT32_MAX,UINT32_MAX,true,{},{}};
	M.Events.resize(MAX_MATCH_EVENTS,{MatchEventType::SuddenDeath,3,Last,3});
	M.Records.resize(BOARD_WIDTH*BOARD_HEIGHT,TileRecord{Last,{TILE_FLOOR,NUM_BONUS,15,3}});
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		M.Records.push_back(PlayerRecord{uint8_t(p),255,true,true,true,true,true,true,Full(31),2,{624,464},255,96,96,20,96,BOMB_SHORT,
			UINT32_MAX,UINT32_MAX,UINT16_MAX,UINT16_MAX,UINT32_MAX});
		for(int b=0;b<MAX_BOMBS;b++)
		{
			M.Records.push_back(BombRecord{uint8_t(p),uint8_t(b),Last,PICTURE_MINE,UINT32_MAX,20,20,2});
		}
		for(int b=0;b<MAX_BLASTS;b++)
		{
			M.Records.push_back(BlastRecord{uint8_t(p),uint8_t(b),Last,TILE_FLOOR,UINT32_MAX});
		}
	}
	for(int s=0;s<8;s++)
	{
		M.Records.push_back(LeftScoreRecord{uint8_t(s),0,Full(31),UINT32_MAX,UINT32_MAX,UINT32_MAX});
	}
	M.Records.push_back(MatchRecord{UINT32_MAX,UINT32_MAX,UINT32_MAX,true,UINT32_MAX,10,5,255});
	return M;
}

static std::vector<Message> LargestMessages(void)
{
	const Walk RightDown={LOOK_DOWN,1,1};
	const Sample LastOne={UINT32_MAX,std::vector<OwnPlace>(4,{{624,464},255,RightDown,Deed::FakeBomb})};
	return {HelloMessage{UINT16_MAX},RefusedMessage{RefuseReason(255),UINT16_MAX},
		JoinMessage{JoinKind::Play,std::vector<NewPlayer>(4,{Full(31),2,true})},WelcomeMessage{255,255,true,Full(31)},
		RulesMessage{Limits(),Full(127)},WholeMatch(),
		PlacesMessage{UINT32_MAX,UINT32_MAX,255,UINT32_MAX,std::vector<PlayerPlace>(4,{{624,464},RightDown,UINT16_MAX})},
		MovesMessage{UINT32_MAX,4,std::vector<Sample>(MAX_SAMPLES,LastOne)},
		ChatMessage{3,ChatTo::Player,3,255,Full(127)},SaidMessage{NOBODY_THERE,ChatTo::Player,Full(127)},
		HeirsMessage{std::vector<Heir>(15,{255,0xdfffffff,UINT16_MAX,true})},LeavingMessage{LeaveReason::TooManyMessages},
		SkinMessage{Full(127),ManyFiles(16,MAX_SKIN_TOTAL/16)},GetBlockMessage{15,13981},BlockMessage{15,13981,std::string(SKIN_BLOCK,'\xff')}};
}

//What was read must write the same bytes again. So nothing that means nothing gets in, and no value is changed on the way
static bool IsAccepted(const std::string& Data)
{
	const std::optional<Message> Read=ReadMessage(Data);
	CHECK(!Read||(WriteMessage(*Read)==Data));
	return Read.has_value();
}

static bool IsAccepted(const Message& M)
{
	return IsAccepted(WriteMessage(M));
}

static void TestBytes(void)
{
	const std::vector<Known> All=KnownMessages();
	CHECK(All.size()==std::variant_size_v<Message>);
	for(size_t m=0;m<All.size();m++)
	{
		CHECK(All[m].What.index()==m);
		CHECK(WriteMessage(All[m].What)==All[m].Bytes);
		const std::optional<Message> Read=ReadMessage(All[m].Bytes);
		CHECK(Read&&(Read->index()==m)&&(WriteMessage(*Read)==All[m].Bytes));
	}
}

static void TestReadFields(void)
{
	const std::vector<Known> All=KnownMessages();
	const auto Hello=ReadMessage(All[0].Bytes);
	CHECK(Hello&&(std::get<HelloMessage>(*Hello).Version==0x0102));
	const auto Places=ReadMessage(All[6].Bytes);
	CHECK(Places.has_value());
	if(Places)
	{
		const PlayerPlace& P=std::get<PlacesMessage>(*Places).Players[0];
		CHECK((P.At.X==16)&&(P.At.Y==17)&&(P.Goes.Look==LOOK_LEFT)&&(P.Goes.X==-1)&&(P.Goes.Y==1)&&(P.DelayMs==0x0102));
	}
	const auto Rules=ReadMessage(All[4].Bytes);
	const GameOptions GO=SomeOptions();
	CHECK(Rules&&(memcmp(&std::get<RulesMessage>(*Rules).Options,&GO,sizeof(GO))==0));
}

static void TestSmallestAndLargest(void)
{
	const std::vector<Message> Small=SmallestMessages(),Large=LargestMessages();
	CHECK((Small.size()==std::variant_size_v<Message>)&&(Large.size()==Small.size()));
	for(size_t m=0;m<Small.size();m++)
	{
		CHECK((Small[m].index()==m)&&(Large[m].index()==m));
		CHECK(IsAccepted(Small[m]));
		CHECK(IsAccepted(Large[m]));
	}
	CHECK(WriteMessage(Large[7]).size()==1031); //MOVES, which must fit in one packet
	CHECK(WriteMessage(Large[14]).size()<1300);
}

static void TestCut(void)
{
	std::vector<std::string> All;
	for(const Known& K: KnownMessages())
	{
		All.push_back(K.Bytes);
	}
	for(const Message& M: SmallestMessages())
	{
		All.push_back(WriteMessage(M));
	}
	for(const std::string& Data: All)
	{
		for(size_t Size=0;Size<Data.size();Size++)
		{
			CHECK(!IsAccepted(Data.substr(0,Size)));
		}
		CHECK(!IsAccepted(Data+'\0'));
		CHECK(!IsAccepted(Data+'\1'));
	}
}

static void TestTooLong(void)
{
	ChangesMessage M={1,0,false,{},{}};
	M.Records.resize((MAX_MESSAGE-WriteMessage(M).size())/2,PlayerLeftRecord{0});
	CHECK((WriteMessage(M).size()==MAX_MESSAGE)&&IsAccepted(M));
	M.Records.push_back(PlayerLeftRecord{0});
	CHECK(!IsAccepted(M));
	CHECK(!IsAccepted(std::string(100000,'\6')));

	//A large count without the items
	CHECK(!IsAccepted(Raw("\x06\1\0\0\0\0\0\0\0\0\0\0\xff\xff")));
}

static void TestEachByte(void)
{
	CHECK(!IsAccepted(Raw("\x00")));
	for(const Known& K: KnownMessages())
	{
		for(size_t b=0;b<K.Bytes.size();b++)
		{
			std::string Data=K.Bytes;
			for(int Byte=0;Byte<256;Byte++)
			{
				Data[b]=char(Byte);
				IsAccepted(Data);
			}
		}
	}
}

static const int NUM_RANDOM=100000;

static void TestRandom(void)
{
	std::mt19937 Dice(37);
	for(int i=0;i<NUM_RANDOM;i++)
	{
		std::string Data(Dice()%80,'\0');
		for(char& Byte: Data)
		{
			Byte=char(Dice()%4==0?Dice():Dice()%8); //Small numbers are right more often
		}
		if(!Data.empty())
		{
			Data[0]=char(Dice()%20);
		}
		IsAccepted(Data);
	}
}

static void TestRandomChanges(void)
{
	std::mt19937 Dice(38);
	const std::vector<Known> All=KnownMessages();
	int NbAccepted=0;
	for(int i=0;i<NUM_RANDOM;i++)
	{
		std::string Data=All[Dice()%All.size()].Bytes;
		for(int Left=1+Dice()%3;Left>0;Left--)
		{
			const size_t At=Dice()%Data.size();
			switch(Dice()%4)
			{
			case 0: Data.insert(At,1,char(Dice())); break;
			case 1: Data.erase(At,1+Dice()%4); break;
			default: Data[At]=char(Dice()); break;
			}
			if(Data.empty())
			{
				break;
			}
		}
		NbAccepted+=IsAccepted(Data);
	}
	CHECK((NbAccepted>NUM_RANDOM/100)&&(NbAccepted<NUM_RANDOM/2));
}

//Make: a message with this value in the field
template<class F> static void CheckRange(int Line,uint32_t Min,uint32_t Max,F Make)
{
	std::vector<uint32_t> Values={Min,Max};
	if(Min>0)
	{
		Values.push_back(Min-1);
	}
	if((Max!=UINT8_MAX)&&(Max!=UINT16_MAX)&&(Max!=UINT32_MAX)) //Else the field can not hold more
	{
		Values.push_back(Max+1);
	}
	for(const uint32_t Value: Values)
	{
		const bool IsRight=(Value>=Min)&&(Value<=Max);
		if(IsAccepted(Message(Make(Value)))!=IsRight)
		{
			printf("line %d: value %u\n",Line,(unsigned)Value);
			CHECK(!"range");
		}
	}
}

//In one field of a good message
#define RANGE(Good,Field,Min,Max) CheckRange(__LINE__,Min,Max,[&](uint32_t Value) {auto M=Good;M.Field=decltype(M.Field)(Value);return M;})

//One item in a list
#define ITEM_RANGE(List,Good,Field,Min,Max) CheckRange(__LINE__,Min,Max,[&](uint32_t Value) {auto I=Good;I.Field=decltype(I.Field)(Value);return List(I);})

static void CheckText(size_t Min,size_t Max,const std::function<Message(const std::string&)>& Make)
{
	CHECK(IsAccepted(Make(""))==(Min==0));
	CHECK(IsAccepted(Make("a")));
	CHECK(IsAccepted(Make(Full(Max))));
	CHECK(!IsAccepted(Make(Full(Max+1))));
	CHECK(IsAccepted(Make("\xC2\xA0"))); //The first one after the control characters
	for(const char* szBad: {"a\nb","\x1f","a\x7f","\xC2\x80","\xC2\x9F","\xff","\xE2\x82","\xC0\x80"})
	{
		CHECK(!IsAccepted(Make(szBad)));
	}
	CHECK(!IsAccepted(Make(std::string("a\0b",3))));
}

static ChangesMessage With(const Record& R) {return {1,0,true,{},{R}};}
static ChangesMessage WithEvent(const MatchEvent& E) {return {1,0,true,{E},{}};}
static PlacesMessage WithPlace(const PlayerPlace& P) {return {0,0,0,0,{P}};}
static MovesMessage WithMove(const OwnPlace& P) {return {1,1,{{0,{P}}}};}

static void TestJoinRanges(void)
{
	const NewPlayer Player={"a",0,false};
	CHECK(!IsAccepted(JoinMessage{JoinKind::Play,{}}));
	CHECK(!IsAccepted(JoinMessage{JoinKind::Play,std::vector<NewPlayer>(5,Player)}));
	CHECK(!IsAccepted(JoinMessage{JoinKind::Watch,{Player}}));
	CHECK(!IsAccepted(JoinMessage{JoinKind::ComeBack,{Player}}));
	CHECK(IsAccepted(JoinMessage{JoinKind::ComeBack,{}}));
	CHECK(!IsAccepted(JoinMessage{JoinKind(3),{}}));
	CheckText(1,31,[](const std::string& Text) {return JoinMessage{JoinKind::Play,{{Text,0,false}}};});
	CheckRange(__LINE__,0,2,[](uint32_t Value) {return JoinMessage{JoinKind::Play,{{"a",uint8_t(Value),false}}};});

	const WelcomeMessage Welcome={1,1,false,""};
	RANGE(Welcome,Id,1,255);
	RANGE(Welcome,HostId,1,255);
	CheckText(0,31,[](const std::string& Text) {return WelcomeMessage{1,1,false,Text};});
	CHECK(!IsAccepted(Raw("\x01" "BOMC" "\1\0")));
}

static void TestRulesRanges(void)
{
#define OPTION(Field,Min,Max) CheckRange(__LINE__,Min,Max,[&](uint32_t Value) {RulesMessage M={Limits(),""};M.Options.Field=decltype(M.Options.Field)(Value);return M;})
	OPTION(StartPos[0],0,19);
	OPTION(StartPos[7],0,14);
	OPTION(NBBOMB,0,50);
	OPTION(NBBLAST,1,20);
	OPTION(BLOC_COND,0,100);
	OPTION(SIMULBOMB,50,50); //Not less than the bombs at the start
	OPTION(NBMINE,0,8);
	OPTION(MORTPNT,0,32);
	OPTION(AKPNT,0,32);
	OPTION(SDDEATH_TOUT,0,1000000);
	OPTION(BOTLEVEL,0,3);
#undef OPTION
	for(const char* szBad: {"..","a/b","a\\b","c:","con","a.","\n"})
	{
		CHECK(!IsAccepted(RulesMessage{Limits(),szBad}));
	}
	CHECK(!IsAccepted(RulesMessage{Limits(),Full(128)}));
}

static void TestChangesRanges(void)
{
	const ChangesMessage Empty={1,0,false,{},{}};
	RANGE(Empty,Number,1,UINT32_MAX);
	CHECK(!IsAccepted(ChangesMessage{1,0,false,std::vector<MatchEvent>(MAX_MATCH_EVENTS+1,{MatchEventType::Beep,0,{0,0},0}),{}}));

	const MatchEvent Event={MatchEventType::Bonus,0,{0,0},0};
	ITEM_RANGE(WithEvent,Event,Type,1,9);
	ITEM_RANGE(WithEvent,Event,Player,0,3);
	ITEM_RANGE(WithEvent,Event,Player,255,255);
	ITEM_RANGE(WithEvent,Event,At.X,0,19);
	ITEM_RANGE(WithEvent,Event,At.Y,0,14);
	ITEM_RANGE(WithEvent,Event,Other,0,3);

	const TileRecord Floor={{0,0},{TILE_FLOOR,0,0,0}};
	ITEM_RANGE(With,Floor,At.X,0,19);
	ITEM_RANGE(With,Floor,At.Y,0,14);
	ITEM_RANGE(With,Floor,Now.Type,1,3);
	ITEM_RANGE(With,Floor,Now.Bonus,0,17);
	ITEM_RANGE(With,Floor,Now.FloorPicture,0,15);
	ITEM_RANGE(With,Floor,Now.Blocked,0,3);

	const BombRecord Lit={0,0,{0,0},0,0,0,0,0};
	ITEM_RANGE(With,Lit,Owner,0,3);
	ITEM_RANGE(With,Lit,Slot,0,95);
	ITEM_RANGE(With,Lit,At.X,0,19);
	ITEM_RANGE(With,Lit,At.Y,0,14);
	for(const uint32_t Picture: {5,9}) //Alone: its neighbours are wrong
	{
		CheckRange(__LINE__,Picture,Picture,[&](uint32_t Value) {BombRecord B=Lit;B.FirstPicture=Value;return With(B);});
	}
	ITEM_RANGE(With,Lit,FirstPicture,0,0);
	ITEM_RANGE(With,Lit,FirstPicture,12,13);
	ITEM_RANGE(With,Lit,Reach,0,20);
	ITEM_RANGE(With,Lit,TriggerReach,0,20);
	ITEM_RANGE(With,Lit,MustExplode,0,2);

	const BombGoneRecord Gone={0,0};
	ITEM_RANGE(With,Gone,Owner,0,3);
	ITEM_RANGE(With,Gone,Slot,0,95);

	const BlastRecord Fire={0,0,{0,0},TILE_FLOOR,0};
	ITEM_RANGE(With,Fire,Owner,0,3);
	ITEM_RANGE(With,Fire,At.X,0,19);
	ITEM_RANGE(With,Fire,At.Y,0,14);
	ITEM_RANGE(With,Fire,Type,2,3);
	const BlastGoneRecord Out={0,0};
	ITEM_RANGE(With,Out,Owner,0,3);

	const PlayerLeftRecord Left={0};
	ITEM_RANGE(With,Left,Number,0,3);
	CHECK(!IsAccepted(Raw("\x06\1\0\0\0\0\0\0\0\0\0\0\1\0\x0a\0"))); //There is no record 10
	CHECK(!IsAccepted(Raw("\x06\1\0\0\0\0\0\0\0\0\0\0\1\0\x00\0")));
}

static void TestPlayerRanges(void)
{
	const PlayerRecord Player={0,1,false,false,false,false,false,false,"a",0,{16,16},0,0,0,0,0,BOMB_NORMAL,0,0,0,0,0};
	ITEM_RANGE(With,Player,Number,0,3);
	ITEM_RANGE(With,Player,Id,1,255);
	ITEM_RANGE(With,Player,Team,0,2);
	ITEM_RANGE(With,Player,At.X,16,624);
	ITEM_RANGE(With,Player,At.Y,16,464);
	ITEM_RANGE(With,Player,MaxBombs,0,96);
	ITEM_RANGE(With,Player,BombsLeft,0,96);
	ITEM_RANGE(With,Player,Reach,0,20);
	ITEM_RANGE(With,Player,MinesLeft,0,96);
	ITEM_RANGE(With,Player,FuseType,1,2);
	ITEM_RANGE(With,Player,FuseType,4,4);
	CheckText(1,31,[&](const std::string& Text) {PlayerRecord P=Player;P.Name=Text;return With(P);});

	const MatchRecord Match={0,0,0,false,0,0,0,0};
	ITEM_RANGE(With,Match,WallColumn,0,10);
	ITEM_RANGE(With,Match,SecondsLeft,0,5);

	const LeftScoreRecord Score={0,0,"a",0,0,0};
	ITEM_RANGE(With,Score,Index,0,7);
	ITEM_RANGE(With,Score,Team,0,0); //A team has no name
	CHECK(IsAccepted(With(LeftScoreRecord{0,2,"",0,0,0})));
	CHECK(!IsAccepted(With(LeftScoreRecord{0,3,"",0,0,0})));
	CheckText(1,31,[](const std::string& Text) {return With(LeftScoreRecord{0,0,Text,0,0,0});});
}

static void TestPlaceRanges(void)
{
	const Walk Still={LOOK_LEFT,0,0};
	const PlayerPlace There={{16,16},Still,0};
	ITEM_RANGE(WithPlace,There,At.X,16,624);
	ITEM_RANGE(WithPlace,There,At.Y,16,464);
	ITEM_RANGE(WithPlace,There,Goes.Look,1,4);
	CHECK(!IsAccepted(PlacesMessage{0,0,0,0,std::vector<PlayerPlace>(5,There)}));

	const OwnPlace Mine={{16,16},0,Still,Deed::None};
	ITEM_RANGE(WithMove,Mine,At.X,16,624);
	ITEM_RANGE(WithMove,Mine,At.Y,16,464);
	ITEM_RANGE(WithMove,Mine,Goes.Look,1,4);
	ITEM_RANGE(WithMove,Mine,Does,0,4);
	const MovesMessage Empty={1,0,{}};
	RANGE(Empty,First,1,UINT32_MAX);
	RANGE(Empty,NumPlayers,0,4);
	CHECK(!IsAccepted(MovesMessage{1,5,{{0,std::vector<OwnPlace>(5,Mine)}}}));
	CHECK(!IsAccepted(MovesMessage{1,0,std::vector<Sample>(MAX_SAMPLES+1)}));

	//The time of a sample never goes back, also where it starts again at 0
	CHECK(IsAccepted(MovesMessage{1,0,{{5,{}},{5,{}},{6,{}}}}));
	CHECK(!IsAccepted(MovesMessage{1,0,{{5,{}},{6,{}},{5,{}}}}));
	CHECK(IsAccepted(MovesMessage{1,0,{{UINT32_MAX,{}},{0,{}}}}));
	CHECK(!IsAccepted(MovesMessage{1,0,{{0,{}},{UINT32_MAX,{}}}}));
}

static void TestChatRanges(void)
{
	const ChatMessage ToAll={0,ChatTo::All,NOBODY_THERE,0,"a"};
	RANGE(ToAll,From,0,3);
	RANGE(ToAll,To,0,1);
	RANGE(ToAll,Player,255,255);
	const ChatMessage ToOne={0,ChatTo::Player,0,0,"a"};
	RANGE(ToOne,To,2,2);
	RANGE(ToOne,Player,0,3);
	CHECK(!IsAccepted(ChatMessage{0,ChatTo::Player,NOBODY_THERE,0,"a"}));
	CHECK(!IsAccepted(ChatMessage{0,ChatTo(3),NOBODY_THERE,0,"a"}));
	CheckText(1,127,[](const std::string& Text) {return ChatMessage{0,ChatTo::All,NOBODY_THERE,0,Text};});

	const SaidMessage Said={0,ChatTo::All,"a"};
	RANGE(Said,From,0,3);
	RANGE(Said,To,0,2);
	CheckText(1,127,[](const std::string& Text) {return SaidMessage{0,ChatTo::All,Text};});
}

static void TestHeirRanges(void)
{
	const auto WithHeir=[](const Heir& H) {return HeirsMessage{{H}};};
	const Heir Good={1,0,1,false};
	CheckRange(__LINE__,1,255,[&](uint32_t Value) {Heir H=Good;H.Id=Value;return WithHeir(H);});
	CheckRange(__LINE__,0,0xdfffffff,[&](uint32_t Value) {Heir H=Good;H.Address=Value;return WithHeir(H);});
	CheckRange(__LINE__,1,UINT16_MAX,[&](uint32_t Value) {Heir H=Good;H.Port=Value;return WithHeir(H);});
	CHECK(!IsAccepted(HeirsMessage{std::vector<Heir>(16,Good)}));
	CheckRange(__LINE__,1,2,[](uint32_t Value) {return LeavingMessage{LeaveReason(Value)};});
}

static void TestSkinRanges(void)
{
	const std::vector<SkinFile> One={{"a.bmp",1}};
	CHECK(IsAccepted(SkinMessage{"skin",One}));
	CHECK(IsAccepted(SkinMessage{"skin",{}}));
	CHECK(!IsAccepted(SkinMessage{"",One})); //Everybody has the default one
	for(const char* szBad: {"~recv","..","a/b","a\\b","c:","nul","a ","\xff"})
	{
		CHECK(!IsAccepted(SkinMessage{szBad,One}));
	}
	CHECK(!IsAccepted(SkinMessage{Full(128),One}));

	for(const char* szGood: {"a.BMP","a.wav","a.b.txt"})
	{
		CHECK(IsAccepted(SkinMessage{"skin",{{szGood,1}}}));
	}
	for(const char* szBad: {"","bmp","a.exe","a.bmp.exe","a.bmp ","../a.bmp","b/a.bmp","b\\a.bmp","con.bmp","a:b.bmp","a\n.bmp"})
	{
		CHECK(!IsAccepted(SkinMessage{"skin",{{szBad,1}}}));
	}
	CHECK(!IsAccepted(SkinMessage{"skin",{{Full(60)+".bmp",1}}}));
	CHECK(!IsAccepted(SkinMessage{"skin",{{"a.bmp",1},{"b.bmp",1},{"A.Bmp",1}}}));

	CheckRange(__LINE__,1,MAX_SKIN_FILE,[](uint32_t Value) {return SkinMessage{"skin",{{"a.bmp",Value}}};});
	CHECK(!IsAccepted(SkinMessage{"skin",{{"a.bmp",MAX_SKIN_FILE},{"b.bmp",MAX_SKIN_FILE},{"c.bmp",1}}}));
	CHECK(!IsAccepted(SkinMessage{"skin",ManyFiles(16,MAX_SKIN_FILE)}));
	CHECK(!IsAccepted(SkinMessage{"skin",ManyFiles(17,1)}));

	const GetBlockMessage Get={0,0};
	RANGE(Get,File,0,15);
	RANGE(Get,From,0,13981);
	const BlockMessage Block={0,0,"a"};
	RANGE(Block,File,0,15);
	RANGE(Block,Number,0,13981);
	CHECK(!IsAccepted(BlockMessage{0,0,""}));
	CHECK(!IsAccepted(BlockMessage{0,0,std::string(SKIN_BLOCK+1,'a')}));
}

//A later version can change JOIN: these two messages stay
static void TestOtherVersion(void)
{
	const auto Hello=ReadMessage(Raw("\x01" "BOMB" "\x02\x00"));
	CHECK(Hello&&(std::get<HelloMessage>(*Hello).Version==2)&&(PROTOCOL_VERSION!=2));
	const auto Refused=ReadMessage(Raw("\x02" "\x63" "\x02\x00")); //For a reason that this version does not know
	CHECK(Refused&&(std::get<RefusedMessage>(*Refused).Version==2));
	CHECK(WriteMessage(HelloMessage{})==Raw("\x01" "BOMB" "\x01\x00"));
}

//With their numbers: "3 JOIN"
template<class... Types> static std::vector<std::string> NamesOf(const std::variant<Types...>*)
{
	std::vector<std::string> Names;
	for(const char* szName: {Types::NAME...})
	{
		Names.push_back(std::to_string(Names.size()+1)+" "+szName);
	}
	return Names;
}

static std::vector<std::string> ReadLines(const char* szPath)
{
	std::vector<std::string> Lines;
	FILE* const F=fopen(szPath,"rb");
	CHECK(F!=NULL);
	char Line[4096];
	while((F!=NULL)&&(fgets(Line,sizeof(Line),F)!=NULL))
	{
		Lines.push_back(Line);
	}
	if(F!=NULL)
	{
		fclose(F);
	}
	return Lines;
}

//The table of messages, the one of records, and the titles of the chapters name the same as the code
static void TestDocument(void)
{
	std::vector<std::string> Messages,Records,Titles;
	for(const std::string& Line: ReadLines("../../docs/protocol.md"))
	{
		int Number=0,Used=0;
		char Name[32]="";
		if((sscanf(Line.c_str(),"| %d | `%31[^`|]` |%n",&Number,Name,&Used)==2)&&(Used>0))
		{
			Messages.push_back(std::to_string(Number)+" "+Name);
		}
		else if(sscanf(Line.c_str(),"| %d | %31[^|]|",&Number,Name)==2)
		{
			std::string Text=Name;
			Text.resize(Text.find_last_not_of(' ')+1);
			Records.push_back(std::to_string(Number)+" "+Text);
		}
		for(size_t At=Line.compare(0,4,"### ")==0?4:std::string::npos;At<Line.size();) //"### 13 SKIN, 14 GET, 15 BLOCK"
		{
			if(sscanf(Line.c_str()+At,"%d %31[A-Z]",&Number,Name)==2)
			{
				Titles.push_back(std::to_string(Number)+" "+Name);
			}
			At=Line.find_first_of("0123456789",Line.find(' ',At));
		}
	}
	CHECK(Messages==NamesOf((const Message*)NULL));
	CHECK(Titles==Messages);
	CHECK(Records==NamesOf((const Record*)NULL));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	RUN(TestBytes);
	RUN(TestReadFields);
	RUN(TestSmallestAndLargest);
	RUN(TestCut);
	RUN(TestTooLong);
	RUN(TestEachByte);
	RUN(TestRandom);
	RUN(TestRandomChanges);
	RUN(TestJoinRanges);
	RUN(TestRulesRanges);
	RUN(TestChangesRanges);
	RUN(TestPlayerRanges);
	RUN(TestPlaceRanges);
	RUN(TestChatRanges);
	RUN(TestHeirRanges);
	RUN(TestSkinRanges);
	RUN(TestOtherVersion);
	RUN(TestDocument);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
