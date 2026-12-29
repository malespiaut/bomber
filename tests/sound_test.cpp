#include "general.h"
#include "bomber.h"
#include "debug.h"
#include "son.h"
#include "loadfile.h"
#include "check.h"
#include <direct.h>
#include <mmreg.h>
#include <malloc.h>
#include <string>
#include <vector>

extern LPDIRECTSOUND lpDS;
extern LPDIRECTSOUNDBUFFER lpDSPrimary;
extern LPDIRECTSOUNDBUFFER lpDSBuffer[];
extern struct SETTINGS Settings;
static DWORD FtDSize,FtCSize;

//A DirectSound buffer in memory
class FakeBuffer: public IDirectSoundBuffer
{
public:
	std::vector<char> Data;
	int NbReleased;

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {NbReleased++;return 0;}

	STDMETHODIMP Lock(DWORD dwOffset,DWORD dwBytes,LPVOID* ppData,LPDWORD pBytes,LPVOID*,LPDWORD,DWORD)
	{
		*ppData=&Data[dwOffset];
		*pBytes=dwBytes;
		return DS_OK;
	}

	//Not used by the tests
	STDMETHODIMP GetCaps(LPDSBCAPS) {return DS_OK;}
	STDMETHODIMP GetCurrentPosition(LPDWORD,LPDWORD) {return DS_OK;}
	STDMETHODIMP GetFormat(LPWAVEFORMATEX,DWORD,LPDWORD) {return DS_OK;}
	STDMETHODIMP Play(DWORD,DWORD,DWORD) {return DS_OK;}
	STDMETHODIMP GetVolume(LPLONG) {return DS_OK;}
	STDMETHODIMP GetPan(LPLONG) {return DS_OK;}
	STDMETHODIMP GetFrequency(LPDWORD) {return DS_OK;}
	STDMETHODIMP GetStatus(LPDWORD) {return DS_OK;}
	STDMETHODIMP Initialize(LPDIRECTSOUND,LPCDSBUFFERDESC) {return DS_OK;}
	STDMETHODIMP SetCurrentPosition(DWORD) {return DS_OK;}
	STDMETHODIMP SetFormat(LPCWAVEFORMATEX) {return DS_OK;}
	STDMETHODIMP SetVolume(LONG) {return DS_OK;}
	STDMETHODIMP SetPan(LONG) {return DS_OK;}
	STDMETHODIMP SetFrequency(DWORD) {return DS_OK;}
	STDMETHODIMP Stop(void) {return DS_OK;}
	STDMETHODIMP Unlock(LPVOID,DWORD,LPVOID,DWORD) {return DS_OK;}
	STDMETHODIMP Restore(void) {return DS_OK;}
};

static FakeBuffer Primary,Secondary;

class FakeSound: public IDirectSound
{
public:
	HRESULT hrCreate;

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {return 0;}

	STDMETHODIMP CreateSoundBuffer(LPCDSBUFFERDESC pDesc,LPLPDIRECTSOUNDBUFFER ppBuffer,IUnknown*)
	{
		if(hrCreate!=DS_OK)
			return hrCreate;
		Secondary.Data.assign(pDesc->dwBufferBytes,0x55);
		*ppBuffer=&Secondary;
		return DS_OK;
	}

	//Not used by the tests
	STDMETHODIMP GetCaps(LPDSCAPS) {return DS_OK;}
	STDMETHODIMP DuplicateSoundBuffer(LPDIRECTSOUNDBUFFER,LPLPDIRECTSOUNDBUFFER) {return DS_OK;}
	STDMETHODIMP SetCooperativeLevel(HWND,DWORD) {return DS_OK;}
	STDMETHODIMP Compact(void) {return DS_OK;}
	STDMETHODIMP GetSpeakerConfig(LPDWORD) {return DS_OK;}
	STDMETHODIMP SetSpeakerConfig(DWORD) {return DS_OK;}
	STDMETHODIMP Initialize(LPCGUID) {return DS_OK;}
};

static FakeSound Sound;

static void SetFormat(WAVEFORMATEX* pFormat,int Freq,int Bits,int Channels)
{
	memset(pFormat,0,sizeof(*pFormat));
	pFormat->wFormatTag=WAVE_FORMAT_PCM;
	pFormat->nSamplesPerSec=Freq;
	pFormat->wBitsPerSample=Bits;
	pFormat->nChannels=Channels;
	pFormat->nBlockAlign=Channels*Bits/8;
	pFormat->nAvgBytesPerSec=Freq*pFormat->nBlockAlign;
}

static void Setup(void)
{
	Primary.NbReleased=Secondary.NbReleased=0;
	Sound.hrCreate=DS_OK;
	lpDS=&Sound;
	lpDSPrimary=&Primary;
	lpDSBuffer[0]=NULL;
	Settings.ENABLESON=TRUE;
}

static size_t MemoryUsed(void)
{
	size_t Total=0;
	_HEAPINFO Info;
	Info._pentry=NULL;
	while(_heapwalk(&Info)==_HEAPOK)
		if(Info._useflag==_USEDENTRY)
			Total+=Info._size;
	return Total;
}

//dwSize bytes that end at a page without access
static char* GuardedBlock(DWORD dwSize)
{
	const DWORD PAGE=4096;
	DWORD dwOld;
	char* lpPages=(char*)VirtualAlloc(NULL,2*PAGE,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
	VirtualProtect(lpPages+PAGE,PAGE,PAGE_NOACCESS,&dwOld);
	return lpPages+PAGE-dwSize;
}

//Compression and decompression handle 32 bits at a time and touch bytes after FtCSize
static void TestCompressedBlockSize(void)
{
	char* lpComp=GuardedBlock(FtCSize+FT_SLACK);
	std::vector<short> Wave(FtDSize/2);
	std::vector<char> Result(FtDSize);
	for(int t=0;t<2000;t++)
	{
		for(size_t s=0;s<Wave.size();s++)
			Wave[s]=(short)((rand()<<1)^rand());
		long CSize=FT_Comp((char*)&Wave[0],lpComp);
		CHECK((CSize>0)&&(CSize<=(long)FtCSize)); //The buffers have no more room
		FT_Decomp(lpComp,&Result[0]);
	}
	memset(lpComp,0xff,FtCSize);
	FT_Decomp(lpComp,&Result[0]);
}

static BOOL IsFormatKept(int Freq,int Bits,int Channels,BOOL bHighQuality)
{
	WAVEFORMATEX Format;
	SetFormat(&Format,Freq,Bits,Channels);
	ChoosePrimaryFormat(&Format,bHighQuality);
	if((Format.nSamplesPerSec==(DWORD)Freq)&&(Format.wBitsPerSample==Bits)&&(Format.nChannels==Channels))
		return TRUE;
	CHECK((Format.nSamplesPerSec==22050)&&(Format.wBitsPerSample==16)&&(Format.nChannels==1));
	CHECK((Format.wFormatTag==WAVE_FORMAT_PCM)&&(Format.nBlockAlign==2)&&(Format.nAvgBytesPerSec==44100));
	return FALSE;
}

static void TestPrimaryFormat(void)
{
	CHECK(IsFormatKept(44100,16,2,TRUE));
	CHECK(IsFormatKept(11025,16,1,TRUE));
	CHECK(!IsFormatKept(44100,16,2,FALSE));
	CHECK(!IsFormatKept(8000,16,1,TRUE)); //Divided by zero
	CHECK(!IsFormatKept(22050,8,1,TRUE));
	CHECK(!IsFormatKept(44100,16,6,TRUE));
}

//dwFmtSize and dwDataSize are only announced, unless they are small
static void WriteWave(const char* szFile,int Tag,DWORD dwFmtSize,DWORD dwDataSize)
{
	WAVEFORMATEX Format;
	SetFormat(&Format,22050,16,1);
	Format.wFormatTag=Tag;
	std::string Fmt((char*)&Format,16);
	if(dwFmtSize<100000)
		Fmt.resize(dwFmtSize);
	std::string Data=std::string("WAVEfmt ")+std::string((char*)&dwFmtSize,4)+Fmt
		+"data"+std::string((char*)&dwDataSize,4)+std::string(min(dwDataSize,100),'w');
	DWORD dwSize=Data.size();
	Data="RIFF"+std::string((char*)&dwSize,4)+Data;
	FILE* F=fopen(szFile,"wb");
	fwrite(Data.data(),1,Data.size(),F);
	fclose(F);
}

static char szWave[]="sound_test.wav";

static void TestGoodWave(void)
{
	WriteWave(szWave,WAVE_FORMAT_PCM,16,100);
	CreateWaveBuffer(0,szWave);
	CHECK(lpDSBuffer[0]==&Secondary);
	CHECK(std::string(&Secondary.Data[0],Secondary.Data.size())==std::string(100,'w'));

	WAVEFORMATEX Format;
	CHECK(LoadWave(szWave,&Format,NULL,NULL)&&(Format.nSamplesPerSec==22050));
}

//A new skin or a lost buffer restarts the sound
static void TestSoundRestart(void)
{
	WriteWave(szWave,WAVE_FORMAT_PCM,16,100);
	CreateWaveBuffer(0,szWave);
	CHECK(lpDSBuffer[0]==&Secondary);
	FinSon();
	CHECK(lpDSBuffer[0]==NULL);
	CHECK((lpDSPrimary==NULL)&&(lpDS==NULL));
	CHECK((Primary.NbReleased==1)&&(Secondary.NbReleased==1));
}

static void TestRefusedWave(void)
{
	WriteWave(szWave,WAVE_FORMAT_PCM,16,0x20000000);
	Sound.hrCreate=DSERR_INVALIDPARAM;
	CreateWaveBuffer(0,szWave);
	CHECK(lpDSBuffer[0]==NULL);
}

static void TestHugeWaveFormat(void)
{
	WriteWave(szWave,WAVE_FORMAT_PCM,0x7ffffff0,100);
	CreateWaveBuffer(0,szWave);
	LoadWave(szWave,NULL,NULL,NULL); //Must return
}

static void TestCompressedWave(void)
{
	WAVEFORMATEX Format;
	WriteWave(szWave,WAVE_FORMAT_ADPCM,1000,100);
	CHECK(!LoadWave(szWave,&Format,NULL,NULL));
	size_t Before=MemoryUsed();
	for(int w=0;w<20;w++)
	{
		CreateWaveBuffer(0,szWave);
		LoadWave(szWave,&Format,NULL,NULL);
	}
	CHECK(lpDSBuffer[0]==NULL);
	CHECK(MemoryUsed()<Before+1000);
}

static void TestSkinSounds(void)
{
	_mkdir("sound_test.tmp");
	_mkdir("sound_test.tmp\\skin");
	WriteWave("sound_test.tmp\\skin\\bonus.wav",WAVE_FORMAT_PCM,16,40);
	WriteWave("sound_test.tmp\\bonus.wav",WAVE_FORMAT_PCM,16,80);
	WriteWave("sound_test.tmp\\teleport.wav",WAVE_FORMAT_PCM,16,60);
	char szDir[MAX_PATH];
	_getcwd(szDir,MAX_PATH);
	const std::string Root=std::string(szDir)+"\\sound_test.tmp";
	InitFileLoader(Root.c_str(),(Root+"\\skin").c_str());

	CHECK(LoadFile("bonus.wav")&&LoadFile("teleport.wav"));
	char szBonus[]="bonus.wav",szTeleport[]="teleport.wav",szMissing[]="missing.wav";
	CreateWaveBuffer(0,szBonus);
	CHECK(Secondary.Data.size()==40);
	CreateWaveBuffer(0,szTeleport);
	CHECK(Secondary.Data.size()==60);
	CHECK(!LoadWave(szMissing,NULL,NULL,NULL));

	_chdir(szDir);
	remove("sound_test.tmp\\skin\\bonus.wav");
	remove("sound_test.tmp\\bonus.wav");
	remove("sound_test.tmp\\teleport.wav");
	_rmdir("sound_test.tmp\\skin");
	CHECK(_rmdir("sound_test.tmp")==0);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	FT_Start((long*)&FtCSize,(long*)&FtDSize);

	RUN(TestCompressedBlockSize);
	RUN(TestPrimaryFormat);
	RUN(TestGoodWave);
	RUN(TestSoundRestart);
	RUN(TestRefusedWave);
	RUN(TestHugeWaveFormat);
	RUN(TestCompressedWave);
	RUN(TestSkinSounds);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
