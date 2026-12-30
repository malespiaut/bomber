#ifndef _HEARDSOUND_H_
#define _HEARDSOUND_H_
#include "check.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

//Wave files, and a sound card that writes what one would hear into a file
const char* const HEARD="heard.tmp";
const int CARD_FREQ=44100;
const int CARD_BUFFER=1024; //Frames
const int FRAME_BYTES=4; //16 bits, left and right

struct Frame
{
	int16_t Left;
	int16_t Right;
};

struct WaveFormat
{
	int Freq;
	int Bits;
	int Channels;
};

inline std::string LittleEndian(uint32_t Value,int Count)
{
	std::string Data;
	for(int b=0;b<Count;b++)
		Data+=char(Value>>8*b);
	return Data;
}

//What the file announces may differ from what it holds
struct WaveHeader
{
	WaveFormat Format={CARD_FREQ,16,2};
	int Tag=1; //PCM
	uint32_t FormatSize=16;
	uint32_t DataSize=0; //0: that of the data
	int BlockSize=0; //0: that of one frame
	std::string More; //Rest of the format, for compressed files
};

inline void SaveWave(const std::string& Path,const std::string& Data,const WaveHeader& Header=WaveHeader())
{
	const int FrameSize=Header.BlockSize!=0?Header.BlockSize:Header.Format.Channels*Header.Format.Bits/8;
	std::string Format=LittleEndian(Header.Tag,2)+LittleEndian(Header.Format.Channels,2)+LittleEndian(Header.Format.Freq,4)
		+LittleEndian(uint32_t(Header.Format.Freq)*FrameSize,4)+LittleEndian(FrameSize,2)+LittleEndian(Header.Format.Bits,2)+Header.More;
	if(Header.FormatSize<10000)
		Format.resize(Header.FormatSize);
	const std::string Chunks="WAVEfmt "+LittleEndian(Header.FormatSize,4)+Format
		+"data"+LittleEndian(Header.DataSize!=0?Header.DataSize:uint32_t(Data.size()),4)+Data;
	std::ofstream(Path,std::ios::binary)<<"RIFF"<<LittleEndian(uint32_t(Chunks.size()),4)<<Chunks;
}

//The same value everywhere
inline std::string Flat(int NbFrames,int Level,const WaveFormat& Format={CARD_FREQ,16,2})
{
	std::string Data;
	for(int s=0;s<NbFrames*Format.Channels;s++)
		Data+=LittleEndian(Level,Format.Bits/8);
	return Data;
}

//Ten times faster than a real card
inline void UseFileAsCard(const char* szFile=HEARD)
{
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"disk");
	SDL_SetHint(SDL_HINT_AUDIO_DISK_OUTPUT_FILE,szFile);
	SDL_SetHint(SDL_HINT_AUDIO_DISK_TIMESCALE,"0.1");
}

//Until the card has played so many frames from now on
inline void Listen(int NbFrames)
{
	std::error_code Error;
	const auto Size=[&]() {return std::filesystem::file_size(HEARD,Error);};
	const uintmax_t End=Size()+uintmax_t(NbFrames+3*CARD_BUFFER)*FRAME_BYTES;
	for(int Wait=0;(Size()<End)&&(Wait<20000);Wait++)
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	CHECK(!Error&&(Size()>=End));
}

//From the first to the last frame with a sound. Close the sounds first
inline std::vector<Frame> ReadHeard(void)
{
	std::ifstream F(HEARD,std::ios::binary);
	const std::string Data((std::istreambuf_iterator<char>(F)),std::istreambuf_iterator<char>());
	std::vector<Frame> Heard(Data.size()/FRAME_BYTES);
	memcpy(Heard.data(),Data.data(),Heard.size()*FRAME_BYTES);

	const auto IsSilent=[](const Frame& A) {return (A.Left==0)&&(A.Right==0);};
	while(!Heard.empty()&&IsSilent(Heard.back()))
		Heard.pop_back();
	size_t First=0;
	while((First<Heard.size())&&IsSilent(Heard[First]))
		First++;
	Heard.erase(Heard.begin(),Heard.begin()+First);
	return Heard;
}

inline bool IsAbout(int A,int B)
{
	return abs(A-B)<=1; //Rounding
}
#endif
