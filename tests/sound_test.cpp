#include "general.h"
#include "bomber.h"
#include "debug.h"
#include "son.h"
#include "voicestack.h"
#include "check.h"
#include <vector>

extern LPDIRECTSOUND lpDS;
extern LPDIRECTSOUNDBUFFER lpDSPrimary;
extern LPDIRECTSOUNDBUFFER lpDSBVS[MAX_PLAYERS];
extern char* lpVSUpsBlock;
extern DWORD FtDSize,FtCSize;

//A DirectSound buffer in memory. It starts with noise: DirectSound promises nothing about its contents
class FakeBuffer: public IDirectSoundBuffer
{
public:
	std::vector<char> Data;
	WAVEFORMATEX Format;
	DWORD dwPlayCursor;
	BOOL bNoisePlayed;
	int NbReleased;

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {NbReleased++;return 0;}

	STDMETHODIMP GetFormat(LPWAVEFORMATEX pFormat,DWORD,LPDWORD)
	{
		*pFormat=Format;
		return DS_OK;
	}

	STDMETHODIMP GetCurrentPosition(LPDWORD pPlay,LPDWORD)
	{
		*pPlay=dwPlayCursor;
		return DS_OK;
	}

	STDMETHODIMP Lock(DWORD dwOffset,DWORD dwBytes,LPVOID* ppData,LPDWORD pBytes,LPVOID*,LPDWORD,DWORD)
	{
		*ppData=&Data[dwOffset];
		*pBytes=dwBytes;
		return DS_OK;
	}

	STDMETHODIMP Play(DWORD,DWORD,DWORD)
	{
		for(size_t b=0;b<Data.size();b++)
			if(Data[b]!=0)
				bNoisePlayed=TRUE;
		return DS_OK;
	}

	//Not used by the tests
	STDMETHODIMP GetCaps(LPDSBCAPS) {return DS_OK;}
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

static FakeBuffer Primary,Voice;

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
		Voice.Data.assign(pDesc->dwBufferBytes,0x55);
		*ppBuffer=&Voice;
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
	DestroyAllVoiceStacks();
	SetFormat(&Primary.Format,44100,16,2);
	Voice.dwPlayCursor=0;
	Voice.bNoisePlayed=FALSE;
	Voice.NbReleased=0;
	Sound.hrCreate=DS_OK;
	lpDS=&Sound;
	lpDSPrimary=&Primary;
}

//A new skin or a lost buffer restarts the sound
static void TestSoundRestart(void)
{
	CreateVoiceStack(0);
	CHECK(lpDSBVS[0]==&Voice);
	FinSon();
	CHECK(lpDSBVS[0]==NULL);
	CHECK(lpVSUpsBlock==NULL); //Its size depends on the format of the old primary buffer
	CHECK(Voice.NbReleased==1);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	FT_Start((long*)&FtCSize,(long*)&FtDSize);

	RUN(TestSoundRestart);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
