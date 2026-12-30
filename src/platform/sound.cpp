#include "platform/sound.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>

const char* const FILES[NUM_SOUNDS]={"explosion.wav","bonus.wav","vache.wav","mort.wav","suicide.wav","teleport.wav","beep.wav"};
//A skin can come from anybody
const size_t MAX_FILE=16*1024*1024; //As for a file from another player
const int MAX_FRAMES=2*1024*1024; //16 MB in memory: 47 seconds at the speed of a CD
const int MIN_FREQ=100; //Of DirectSound
const int MAX_FREQ=200000;

const int SILENCE=-10000; //In hundredths of a decibel
const double FULL_PAN=10000; //The other side is silent then
const int CHANNELS=2;

//A sound file in memory: left and right samples in turn
struct Recording
{
	float* pSamples; //NULL if it can not be heard
	int NbSamples;
	int Freq;
};

struct Voice
{
	SDL_AudioStream* pStream;
	const Recording* pSound;
	double PlaceSum; //Since it started
	int NbPlaces;

	//The sound card reads these in its own thread: lock the stream
	int Next; //Sample
	float Gain[CHANNELS];
};

static Recording Recordings[NUM_SOUNDS];
static Voice Voices[MAX_PLAYERS*SOUNDS_OF_PLAYER+1];
static SDL_AudioDeviceID Device; //0 when closed
static int MainVolume;
static Placement Placing;

static uint32_t LittleEndian(const std::string& Data,uint64_t Position,int Count)
{
	uint32_t Value=0;
	for(int b=0;(b<Count)&&(Position+b<Data.size());b++)
		Value|=uint32_t(uint8_t(Data[size_t(Position+b)]))<<8*b;
	return Value;
}

//SDL would also decode compressed files, which grow. It takes the first format too
static bool IsPlainWave(const std::string& Data)
{
	const int PCM=1;
	const int FLOAT=3;
	const int EXTENSIBLE=0xfffe; //The real format comes later
	const int REAL_FORMAT=24;
	const int CHUNK_HEADER=8; //Name and size

	if(Data.compare(0,4,"RIFF")!=0)
		return false;
	for(uint64_t Chunk=12;Chunk<Data.size();)
	{
		const uint32_t Size=LittleEndian(Data,Chunk+4,4);
		const uint64_t Content=Chunk+CHUNK_HEADER;
		if(Data.compare(size_t(Chunk),4,"fmt ")==0)
		{
			uint32_t Format=LittleEndian(Data,Content,2);
			if(Format==EXTENSIBLE)
				Format=LittleEndian(Data,Content+REAL_FORMAT,2);
			return (Format==PCM)||(Format==FLOAT);
		}
		Chunk=Content+Size+Size%2;
	}
	return false;
}

static Recording LoadRecording(const std::string& Path)
{
	Recording R={};
	std::string Data;
	SDL_AudioSpec Spec;
	Uint8* pWave=NULL;
	Uint32 Size=0;
	if(!LoadFileData(Path,Data,MAX_FILE)||!IsPlainWave(Data)
		||!SDL_LoadWAV_IO(SDL_IOFromConstMem(Data.data(),Data.size()),true,&Spec,&pWave,&Size))
		return R;

	const SDL_AudioSpec Wanted={SDL_AUDIO_F32,CHANNELS,Spec.freq};
	Uint8* pSamples=NULL;
	int NbBytes=0;
	if((Spec.freq>=MIN_FREQ)&&(Spec.freq<=MAX_FREQ)&&(Size>0)&&(Size/SDL_AUDIO_FRAMESIZE(Spec)<=MAX_FRAMES)
		&&SDL_ConvertAudioSamples(&Spec,pWave,int(Size),&Wanted,&pSamples,&NbBytes))
		R={(float*)pSamples,int(NbBytes/sizeof(float)),Spec.freq};
	SDL_free(pWave);
	return R;
}

//The sound card asks for more. SDL has no volume for each side
static void SDLCALL Feed(void* pUser,SDL_AudioStream* pStream,int Needed,int)
{
	Voice& V=*(Voice*)pUser;
	const Recording& R=*V.pSound;
	while((Needed>0)&&(V.Next<R.NbSamples))
	{
		float Part[1024];
		const int Count=std::min<int>(std::size(Part),R.NbSamples-V.Next);
		for(int s=0;s<Count;s++)
			Part[s]=R.pSamples[V.Next+s]*V.Gain[s%CHANNELS];

		SDL_PutAudioStreamData(pStream,Part,Count*sizeof(float));
		V.Next+=Count;
		Needed-=Count*sizeof(float);
		if(V.Next==R.NbSamples)
			SDL_FlushAudioStream(pStream); //Else its last samples wait for the next ones
	}
}

static void OpenVoice(Voice& V,const Recording& R)
{
	V={};
	V.pSound=&R;
	V.Next=R.NbSamples;
	if(R.pSamples==NULL)
		return;

	const SDL_AudioSpec Spec={SDL_AUDIO_F32,CHANNELS,R.Freq};
	V.pStream=SDL_CreateAudioStream(&Spec,NULL);
	if(V.pStream==NULL)
		return;
	SDL_SetAudioStreamGetCallback(V.pStream,Feed,&V);
	SDL_BindAudioStream(Device,V.pStream);
}

int OpenSounds(const GameFolders& Folders,int Volume,Placement Places)
{
	CloseSounds();
	if(!SDL_InitSubSystem(SDL_INIT_AUDIO))
		return 0;
	Device=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,NULL);
	if(Device==0)
	{
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return 0;
	}

	MainVolume=std::clamp(Volume,SILENCE,0);
	Placing=Places;
	int NbHeard=0;
	for(int s=0;s<NUM_SOUNDS;s++)
	{
		Recordings[s]=LoadRecording(FindSkinFile(Folders,FILES[s]));
		NbHeard+=Recordings[s].pSamples!=NULL;
	}

	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int s=0;s<SOUNDS_OF_PLAYER;s++)
			OpenVoice(Voices[SoundNumber(Sound(s),p)],Recordings[s]);
	}
	OpenVoice(Voices[SoundNumber(Sound::Beep)],Recordings[int(Sound::Beep)]);
	return NbHeard;
}

static float GainOf(double Hundredths)
{
	return float(pow(10.0,Hundredths/2000.0));
}

void StartSound(int Number,double Place)
{
	if((Device==0)||(Number<0)||(Number>=int(std::size(Voices)))||(Voices[Number].pStream==NULL))
		return;
	SDL_PumpEvents(); //SDL moves to another sound card here when this one is gone

	Voice& V=Voices[Number];
	SDL_LockAudioStream(V.pStream);
	if(V.Next>=V.pSound->NbSamples)
	{
		V.Next=0;
		V.PlaceSum=0;
		V.NbPlaces=0;
	}
	V.PlaceSum+=Place;
	V.NbPlaces++;

	const double Mean=V.PlaceSum/V.NbPlaces;
	const double Pan=Placing==Placement::Stereo?rint(std::clamp(FULL_PAN*0.5*Mean*Mean*Mean,-FULL_PAN,FULL_PAN)):0;
	V.Gain[0]=GainOf(MainVolume-std::max(Pan,0.0));
	V.Gain[1]=GainOf(MainVolume+std::min(Pan,0.0));
	SDL_UnlockAudioStream(V.pStream);
}

void CloseSounds(void)
{
	if(Device==0)
		return;
	for(Voice& V: Voices)
	{
		SDL_DestroyAudioStream(V.pStream);
		V={};
	}
	SDL_CloseAudioDevice(Device);
	Device=0;
	for(Recording& R: Recordings)
	{
		SDL_free(R.pSamples);
		R={};
	}
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
