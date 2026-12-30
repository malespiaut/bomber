#include "platform/sound.h"
#include "check.h"
#include "heardsound.h"
#include <cmath>

namespace fs=std::filesystem;

static const std::string FOLDER="sound_test.tmp/";
static const GameFolders Game={FOLDER,"",""};
const int LEVEL=8000;
const int FULL_VOLUME=0;

const int BONUS=SoundNumber(Sound::Bonus);
const int EXPLOSION=SoundNumber(Sound::Explosion);

static void Setup(void)
{
	fs::remove_all(FOLDER);
	fs::create_directories(FOLDER+"skin");
	UseFileAsCard();
}

static std::vector<Frame> CloseAndRead(void)
{
	CloseSounds();
	return ReadHeard();
}

//The middle of a sound that has one level
static Frame Middle(const std::vector<Frame>& Heard)
{
	return Heard.empty()?Frame{}:Heard[Heard.size()/2];
}

static bool IsFlat(const std::vector<Frame>& Heard,int Left,int Right)
{
	for(const Frame& F: Heard)
	{
		if(!IsAbout(F.Left,Left)||!IsAbout(F.Right,Right))
			return false;
	}
	return !Heard.empty();
}

//Every sample arrives, once and in order
static void TestGoodWave(void)
{
	std::string Data;
	const int LENGTH=5000;
	for(int f=0;f<LENGTH;f++)
		Data+=LittleEndian(1+f,2)+LittleEndian(-1-2*f,2);
	SaveWave(FOLDER+"bonus.wav",Data);
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	Listen(LENGTH);
	const std::vector<Frame> Heard=CloseAndRead();
	CHECK(Heard.size()==LENGTH);
	for(size_t f=0;f<Heard.size();f++)
	{
		if(!IsAbout(Heard[f].Left,1+int(f))||!IsAbout(Heard[f].Right,-1-2*int(f)))
		{
			CHECK(!"another sample");
			break;
		}
	}
}

//These failed or needed care in older versions
static void TestFormats(void)
{
	const int LENGTH=4000;
	for(const WaveFormat& Format: {WaveFormat{44100,16,1},{11025,16,1},{8000,16,1},{22050,8,1},{22050,8,2},{44100,16,6},{96000,16,2}})
	{
		WaveHeader Header;
		Header.Format=Format;
		const int Level=Format.Bits==8?128+LEVEL/256:LEVEL;
		SaveWave(FOLDER+"bonus.wav",Flat(LENGTH,Level,Format),Header);
		CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
		StartSound(BONUS,0);
		const int Expected=int(LENGTH*double(CARD_FREQ)/Format.Freq);
		Listen(Expected);
		const std::vector<Frame> Heard=CloseAndRead();
		CHECK((int(Heard.size())>=Expected)&&(int(Heard.size())<Expected+100)); //Its end too
		const Frame F=Middle(Heard);
		if(Format.Channels<=2)
			CHECK((abs(F.Left-LEVEL)<260)&&IsAbout(F.Left,F.Right));
	}
}

static void TestNoCardCanPlayIt(void)
{
	for(int Freq: {99,200001,0x7fffffff})
	{
		WaveHeader Header;
		Header.Format.Freq=Freq;
		SaveWave(FOLDER+"bonus.wav",Flat(100,LEVEL),Header);
		CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==0);
		StartSound(BONUS,0);
	}
	CloseSounds();
}

//The others are still heard
static void CheckNotHeard(void)
{
	SaveWave(FOLDER+"explosion.wav",Flat(3000,LEVEL));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	StartSound(EXPLOSION,0);
	Listen(3000);
	const std::vector<Frame> Heard=CloseAndRead();
	CHECK((Heard.size()==3000)&&IsFlat(Heard,LEVEL,LEVEL));
}

static void TestMissingFile(void)
{
	CheckNotHeard();
}

static void TestEmptyFiles(void)
{
	std::ofstream(FOLDER+"bonus.wav");
	CheckNotHeard();
	SaveWave(FOLDER+"bonus.wav","");
	CheckNotHeard();
	fs::remove(FOLDER+"bonus.wav");
	fs::create_directory(FOLDER+"bonus.wav");
	CheckNotHeard();
}

static void TestDamagedFiles(void)
{
	std::ofstream(FOLDER+"bonus.wav")<<std::string(5000,'x');
	CheckNotHeard();
}

//Cut anywhere: what is left is heard
static void TestCutFiles(void)
{
	const size_t HEADER_SIZE=44;
	SaveWave(FOLDER+"whole.wav",Flat(10,LEVEL));
	std::string Data;
	CHECK(LoadFileData(FOLDER+"whole.wav",Data)&&(Data.size()==HEADER_SIZE+10*FRAME_BYTES));
	for(size_t Size=0;Size<Data.size();Size++)
	{
		std::ofstream(FOLDER+"bonus.wav",std::ios::binary)<<Data.substr(0,Size);
		const size_t NbFrames=Size<HEADER_SIZE?0:(Size-HEADER_SIZE)/FRAME_BYTES;
		CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==(NbFrames>0));
		StartSound(BONUS,0);
		Listen(10);
		CHECK(CloseAndRead().size()==NbFrames);
	}
}

static void TestHugeSizes(void)
{
	WaveHeader Header;
	Header.DataSize=0x20000000;
	SaveWave(FOLDER+"bonus.wav",Flat(100,LEVEL),Header);
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	Listen(100);
	CHECK(CloseAndRead().size()==100);

	Header=WaveHeader();
	Header.FormatSize=0x7ffffff0;
	SaveWave(FOLDER+"bonus.wav",Flat(100,LEVEL),Header);
	CheckNotHeard();

	//A file that is really long
	SaveWave(FOLDER+"bonus.wav",std::string(16*1024*1024,'w'));
	CheckNotHeard();
}

//One byte of the file takes eight in memory
static void TestGrowingFile(void)
{
	const int LONGEST=2*1024*1024;
	WaveHeader Header;
	Header.Format={22050,8,1};
	SaveWave(FOLDER+"bonus.wav",std::string(LONGEST,'w'),Header);
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	SaveWave(FOLDER+"bonus.wav",std::string(LONGEST+1,'w'),Header);
	CheckNotHeard();
}

//Again and again: the native build finds memory that is not given back
static void TestCompressedWave(void)
{
	const int ADPCM=2;
	WaveHeader Header;
	Header.Tag=ADPCM;
	Header.FormatSize=1000;
	SaveWave(FOLDER+"bonus.wav",Flat(100,LEVEL),Header);
	for(int w=0;w<20;w++)
		CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==0);
	CheckNotHeard();
}

static WaveHeader Compressed(int Tag,int Bits,int BlockSize,const std::string& More)
{
	WaveHeader Header;
	Header.Tag=Tag;
	Header.Format={22050,Bits,1};
	Header.BlockSize=BlockSize;
	Header.More=LittleEndian(uint32_t(More.size()),2)+More;
	Header.FormatSize=uint32_t(16+Header.More.size());
	return Header;
}

//The rest of a format that names the real one
static std::string Extensible(int Tag)
{
	const std::string GUID_END("\0\0\0\0\x10\0\x80\0\0\xaa\0\x38\x9b\x71",14);
	return LittleEndian(8,2)+LittleEndian(0,4)+LittleEndian(Tag,2)+GUID_END;
}

//SDL could play these
static void TestRefusedFormats(void)
{
	const int EXTENSIBLE=0xfffe;
	std::string Coefficients=LittleEndian(60,2)+LittleEndian(7,2);
	for(int c: {256,0,512,-256,0,0,192,64,240,0,460,-208,392,-232})
		Coefficients+=LittleEndian(c,2);
	const WaveHeader FORMATS[]=
	{
		Compressed(2,4,36,Coefficients), //Microsoft ADPCM
		Compressed(0x11,4,36,LittleEndian(65,2)), //IMA ADPCM
		Compressed(6,8,1,""), //A-law
		Compressed(7,8,1,""), //Mu-law
		Compressed(EXTENSIBLE,8,1,Extensible(7))
	};
	const std::string FILE=FOLDER+"bonus.wav";
	for(const WaveHeader& Header: FORMATS)
	{
		SaveWave(FILE,std::string(36*100,'\0'),Header);
		SDL_AudioSpec Spec;
		Uint8* pSamples=NULL;
		Uint32 Size=0;
		CHECK(SDL_LoadWAV(FILE.c_str(),&Spec,&pSamples,&Size)&&(Size>0));
		SDL_free(pSamples);
		CheckNotHeard();
	}

	SaveWave(FILE,std::string(1000,'w'),Compressed(EXTENSIBLE,8,1,Extensible(1)));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==2); //Not compressed
}

//The format comes after another part of the file
static void TestLaterFormat(void)
{
	SaveWave(FOLDER+"whole.wav",Flat(1000,LEVEL));
	std::string Data;
	CHECK(LoadFileData(FOLDER+"whole.wav",Data));
	const size_t FIRST_CHUNK=12;
	Data.insert(FIRST_CHUNK,"LIST"+LittleEndian(5,4)+"fmt \x02"+'\0'); //An odd size is filled up
	std::ofstream(FOLDER+"bonus.wav",std::ios::binary)<<Data;
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);

	//A size that leads back to the beginning
	Data.replace(FIRST_CHUNK+4,4,LittleEndian(uint32_t(-20),4));
	std::ofstream(FOLDER+"bonus.wav",std::ios::binary)<<Data;
	CheckNotHeard();
}

static void TestSkinSounds(void)
{
	SaveWave(FOLDER+"skin/bonus.wav",Flat(2000,1000));
	SaveWave(FOLDER+"bonus.wav",Flat(2000,2000));
	SaveWave(FOLDER+"teleport.wav",Flat(2000,4000));
	const GameFolders Skin={FOLDER,"",FOLDER+"skin/"};

	CHECK(OpenSounds(Skin,FULL_VOLUME,Placement::Stereo)==2);
	StartSound(BONUS,0);
	Listen(2000);
	CHECK(IsFlat(CloseAndRead(),1000,1000));

	CHECK(OpenSounds(Skin,FULL_VOLUME,Placement::Stereo)==2);
	StartSound(SoundNumber(Sound::Teleport),0);
	Listen(2000);
	CHECK(IsFlat(CloseAndRead(),4000,4000));
}

//Another skin in the middle of a match
static void TestOpenAgain(void)
{
	SaveWave(FOLDER+"skin/bonus.wav",Flat(2000,1000));
	SaveWave(FOLDER+"bonus.wav",Flat(CARD_FREQ,2000));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	CHECK(OpenSounds({FOLDER,"",FOLDER+"skin/"},FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	Listen(2000);
	const std::vector<Frame> Heard=CloseAndRead();
	CHECK((Heard.size()==2000)&&IsFlat(Heard,1000,1000));

	CloseSounds();
	StartSound(BONUS,0); //Nothing happens
}

//Each sound has its own level: the sum tells which ones play
static void TestSoundsTogether(void)
{
	const char* const NAMES[]={"explosion","bonus","vache","mort","suicide","teleport","beep"};
	const int LENGTH=CARD_FREQ;
	for(int s=0;s<NUM_SOUNDS;s++)
		SaveWave(FOLDER+NAMES[s]+".wav",Flat(LENGTH,100<<s));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==NUM_SOUNDS);
	for(int p=0;p<MAX_PLAYERS;p++)
		StartSound(SoundNumber(Sound::Explosion,p),0);
	for(int s=1;s<NUM_SOUNDS;s++)
		StartSound(SoundNumber(Sound(s),s%MAX_PLAYERS),0);
	Listen(LENGTH);
	const Frame F=Middle(CloseAndRead());
	const int Sum=100*(MAX_PLAYERS-1)+100*((1<<NUM_SOUNDS)-1);
	CHECK(IsAbout(F.Left,Sum)&&IsAbout(F.Right,Sum));
}

static void TestNumbers(void)
{
	std::vector<int> Count(MAX_PLAYERS*SOUNDS_OF_PLAYER+1);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int s=0;s<SOUNDS_OF_PLAYER;s++)
			Count.at(SoundNumber(Sound(s),p))++;
	}
	Count.at(SoundNumber(Sound::Beep))++;
	for(int c: Count)
		CHECK(c==1);

	SaveWave(FOLDER+"bonus.wav",Flat(100,LEVEL));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	for(int Number: {-1,int(Count.size()),64,0x7fffffff,int(0x80000000)}) //From another computer
		StartSound(Number,0);
	Listen(1000);
	CHECK(CloseAndRead().empty());
}

//It goes on, and does not start again
static void TestStartedWhilePlaying(void)
{
	const int LENGTH=5*CARD_FREQ;
	SaveWave(FOLDER+"bonus.wav",Flat(LENGTH/2,1000)+Flat(LENGTH/2,2000));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,0);
	Listen(CARD_FREQ/2);
	StartSound(BONUS,0);
	Listen(LENGTH);
	StartSound(BONUS,0); //Now from the beginning
	Listen(LENGTH);
	const std::vector<Frame> Heard=CloseAndRead();
	int Count[2]={};
	for(const Frame& F: Heard)
	{
		Count[0]+=IsAbout(F.Left,1000);
		Count[1]+=IsAbout(F.Left,2000);
	}
	CHECK((Count[0]==LENGTH)&&(Count[1]==LENGTH));
	CHECK(IsAbout(Heard.front().Left,1000)&&IsAbout(Heard.back().Left,2000));
}

//What DirectSound did
static int Reduced(int Hundredths)
{
	return int(lrint(LEVEL*pow(10,Hundredths/2000.0)));
}

static void CheckPlace(const std::vector<double>& Places,Placement Placing,int Left,int Right)
{
	const int LENGTH=CARD_FREQ;
	SaveWave(FOLDER+"bonus.wav",Flat(LENGTH,LEVEL));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placing)==1);
	for(double Place: Places)
		StartSound(BONUS,Place);
	Listen(LENGTH);
	const std::vector<Frame> Heard=CloseAndRead();
	CHECK(Heard.size()==size_t(LENGTH));
	const Frame F=Heard.empty()?Frame{}:Heard.back();
	CHECK(IsAbout(F.Left,Left)&&IsAbout(F.Right,Right));
}

static void TestPlaces(void)
{
	const Placement ON=Placement::Stereo;
	CheckPlace({0},ON,LEVEL,LEVEL);
	CheckPlace({1},ON,Reduced(-5000),LEVEL);
	CheckPlace({-1},ON,LEVEL,Reduced(-5000));
	CheckPlace({0.5},ON,Reduced(-625),LEVEL);
	CheckPlace({-0.9},ON,LEVEL,Reduced(-3645));
	CheckPlace({5},ON,Reduced(-10000),LEVEL);

	//The average while it plays
	CheckPlace({1,0},ON,Reduced(-625),LEVEL);
	CheckPlace({-1,0.5,-1},ON,LEVEL,Reduced(-625));

	CheckPlace({1},Placement::None,LEVEL,LEVEL);
}

//The average begins again with each start
static void TestPlaceAfterEnd(void)
{
	SaveWave(FOLDER+"bonus.wav",Flat(3000,LEVEL));
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	StartSound(BONUS,-1);
	Listen(3000);
	StartSound(BONUS,1);
	Listen(3000);
	const std::vector<Frame> Heard=CloseAndRead();
	CHECK(IsAbout(Heard.front().Left,LEVEL)&&IsAbout(Heard.front().Right,Reduced(-5000)));
	CHECK(IsAbout(Heard.back().Left,Reduced(-5000))&&IsAbout(Heard.back().Right,LEVEL));
}

static void TestVolume(void)
{
	SaveWave(FOLDER+"bonus.wav",Flat(3000,LEVEL));
	const int VOLUMES[][2]={{0,LEVEL},{500,LEVEL},{-700,Reduced(-700)},{-1500,Reduced(-1500)},{-10000,0},{-20000,0}};
	for(const auto& Volume: VOLUMES)
	{
		CHECK(OpenSounds(Game,Volume[0],Placement::Stereo)==1);
		StartSound(BONUS,0);
		Listen(3000);
		const Frame F=Middle(CloseAndRead());
		CHECK(IsAbout(F.Left,Volume[1])&&IsAbout(F.Right,Volume[1]));
	}

	//With a place
	CHECK(OpenSounds(Game,-700,Placement::Stereo)==1);
	StartSound(BONUS,0.5);
	Listen(3000);
	const Frame F=Middle(CloseAndRead());
	CHECK(IsAbout(F.Left,Reduced(-700-625))&&IsAbout(F.Right,Reduced(-700)));
}

static void TestNoCard(void)
{
	SaveWave(FOLDER+"bonus.wav",Flat(3000,LEVEL));
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"none");
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==0);
	StartSound(BONUS,0);
	CloseSounds();

	UseFileAsCard("no folder/heard.tmp"); //There is one, but it does not open
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==0);
	StartSound(BONUS,0);
	CloseSounds();

	UseFileAsCard();
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);
	CloseSounds();
}

#ifdef __linux__
//The card stops at once: this file is always full
static void TestCardDisappears(void)
{
	SaveWave(FOLDER+"bonus.wav",Flat(3000,LEVEL));
	UseFileAsCard("/dev/full");
	CHECK(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)==1);

	bool IsGone=false;
	const Uint64 Start=SDL_GetTicks();
	while(!IsGone&&(SDL_GetTicks()<Start+10000))
	{
		StartSound(BONUS,0);
		SDL_Event E;
		while(SDL_PeepEvents(&E,1,SDL_GETEVENT,SDL_EVENT_FIRST,SDL_EVENT_LAST)>0)
			IsGone|=E.type==SDL_EVENT_AUDIO_DEVICE_REMOVED;
		SDL_Delay(1);
	}
	CHECK(IsGone);

	const Uint64 Lost=SDL_GetTicks();
	for(int s=0;s<100000;s++)
		StartSound(s%30,0);
	CloseSounds();
	CHECK(SDL_GetTicks()<Lost+5000);
}
#endif

//Each file of the game and its skins
static void TestSoundsOfGame(void)
{
	int NbFiles=0;
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
	for(const auto& Entry: fs::recursive_directory_iterator(DATA_FOLDER))
	{
		if((Entry.path().extension()!=".wav")||(Entry.path().filename()=="bomber.wav")) //That one is empty, and never played
			continue;
		NbFiles++;
		fs::copy_file(Entry.path(),FOLDER+"beep.wav",fs::copy_options::overwrite_existing);
		if(OpenSounds(Game,FULL_VOLUME,Placement::Stereo)!=1)
		{
			printf("%s\n",Entry.path().string().c_str());
			CHECK(!"this sound is not heard");
		}
	}
	CHECK(NbFiles>NUM_SOUNDS);
	CHECK(OpenSounds({DATA_FOLDER,"",""},FULL_VOLUME,Placement::Stereo)==NUM_SOUNDS);
	CloseSounds();
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestGoodWave);
	RUN(TestFormats);
	RUN(TestNoCardCanPlayIt);
	RUN(TestMissingFile);
	RUN(TestEmptyFiles);
	RUN(TestDamagedFiles);
	RUN(TestCutFiles);
	RUN(TestHugeSizes);
	RUN(TestGrowingFile);
	RUN(TestCompressedWave);
	RUN(TestRefusedFormats);
	RUN(TestLaterFormat);
	RUN(TestSkinSounds);
	RUN(TestOpenAgain);
	RUN(TestSoundsTogether);
	RUN(TestNumbers);
	RUN(TestStartedWhilePlaying);
	RUN(TestPlaces);
	RUN(TestPlaceAfterEnd);
	RUN(TestVolume);
	RUN(TestNoCard);
#ifdef __linux__
	RUN(TestCardDisappears);
#endif
	RUN(TestSoundsOfGame);

	fs::remove_all(FOLDER);
	fs::remove(HEARD);
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
