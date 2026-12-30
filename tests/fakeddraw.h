#ifndef _FAKEDDRAW_H_
#define _FAKEDDRAW_H_
#include <ddraw.h>
#include <vector>

//A DirectDraw surface in memory, big enough for the screen in 32 bits
class FakeSurface: public IDirectDrawSurface7
{
public:
	std::vector<BYTE> Bits;
	DDSURFACEDESC2 Desc;
	HRESULT hrGetDC,hrLock;
	HDC hDC;
	int NbReleasedDC;

	void Init(int SizeX,int SizeY,int BitCount,int Pitch)
	{
		Bits.assign(SizeY*Pitch,0xff);
		memset(&Desc,0,sizeof(Desc));
		Desc.dwSize=sizeof(Desc);
		Desc.dwWidth=SizeX;
		Desc.dwHeight=SizeY;
		Desc.lPitch=Pitch;
		Desc.ddpfPixelFormat.dwSize=sizeof(Desc.ddpfPixelFormat);
		Desc.ddpfPixelFormat.dwRGBBitCount=BitCount;
		Desc.ddpfPixelFormat.dwRBitMask=BitCount==16?0xf800:0xff0000;
		Desc.ddpfPixelFormat.dwGBitMask=BitCount==16?0x07e0:0x00ff00;
		Desc.ddpfPixelFormat.dwBBitMask=BitCount==16?0x001f:0x0000ff;
		hrGetDC=hrLock=DD_OK;
		hDC=NULL;
		NbReleasedDC=0;
	}

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {return 0;}

	STDMETHODIMP GetDC(HDC* phDC)
	{
		if(hrGetDC==DD_OK)
			*phDC=hDC=CreateCompatibleDC(NULL);
		return hrGetDC;
	}

	STDMETHODIMP ReleaseDC(HDC hReleased)
	{
		NbReleasedDC++;
		DeleteDC(hReleased);
		return DD_OK;
	}

	STDMETHODIMP GetSurfaceDesc(LPDDSURFACEDESC2 pDesc)
	{
		*pDesc=Desc;
		return DD_OK;
	}

	STDMETHODIMP Lock(LPRECT,LPDDSURFACEDESC2 pDesc,DWORD,HANDLE)
	{
		if(hrLock!=DD_OK)
			return hrLock;
		*pDesc=Desc;
		pDesc->lpSurface=&Bits[0];
		return DD_OK;
	}

	//Not used by the tests
	STDMETHODIMP AddAttachedSurface(LPDIRECTDRAWSURFACE7) {return DD_OK;}
	STDMETHODIMP AddOverlayDirtyRect(LPRECT) {return DD_OK;}
	STDMETHODIMP Blt(LPRECT,LPDIRECTDRAWSURFACE7,LPRECT,DWORD,LPDDBLTFX) {return DD_OK;}
	STDMETHODIMP BltBatch(LPDDBLTBATCH,DWORD,DWORD) {return DD_OK;}
	STDMETHODIMP BltFast(DWORD,DWORD,LPDIRECTDRAWSURFACE7,LPRECT,DWORD) {return DD_OK;}
	STDMETHODIMP DeleteAttachedSurface(DWORD,LPDIRECTDRAWSURFACE7) {return DD_OK;}
	STDMETHODIMP EnumAttachedSurfaces(LPVOID,LPDDENUMSURFACESCALLBACK7) {return DD_OK;}
	STDMETHODIMP EnumOverlayZOrders(DWORD,LPVOID,LPDDENUMSURFACESCALLBACK7) {return DD_OK;}
	STDMETHODIMP Flip(LPDIRECTDRAWSURFACE7,DWORD) {return DD_OK;}
	STDMETHODIMP GetAttachedSurface(LPDDSCAPS2,LPDIRECTDRAWSURFACE7*) {return DD_OK;}
	STDMETHODIMP GetBltStatus(DWORD) {return DD_OK;}
	STDMETHODIMP GetCaps(LPDDSCAPS2) {return DD_OK;}
	STDMETHODIMP GetClipper(LPDIRECTDRAWCLIPPER*) {return DD_OK;}
	STDMETHODIMP GetColorKey(DWORD,LPDDCOLORKEY) {return DD_OK;}
	STDMETHODIMP GetFlipStatus(DWORD) {return DD_OK;}
	STDMETHODIMP GetOverlayPosition(LPLONG,LPLONG) {return DD_OK;}
	STDMETHODIMP GetPalette(LPDIRECTDRAWPALETTE*) {return DD_OK;}
	STDMETHODIMP GetPixelFormat(LPDDPIXELFORMAT) {return DD_OK;}
	STDMETHODIMP Initialize(LPDIRECTDRAW,LPDDSURFACEDESC2) {return DD_OK;}
	STDMETHODIMP IsLost(void) {return DD_OK;}
	STDMETHODIMP Restore(void) {return DD_OK;}
	STDMETHODIMP SetClipper(LPDIRECTDRAWCLIPPER) {return DD_OK;}
	STDMETHODIMP SetColorKey(DWORD,LPDDCOLORKEY) {return DD_OK;}
	STDMETHODIMP SetOverlayPosition(LONG,LONG) {return DD_OK;}
	STDMETHODIMP SetPalette(LPDIRECTDRAWPALETTE) {return DD_OK;}
	STDMETHODIMP Unlock(LPRECT) {return DD_OK;}
	STDMETHODIMP UpdateOverlay(LPRECT,LPDIRECTDRAWSURFACE7,LPRECT,DWORD,LPDDOVERLAYFX) {return DD_OK;}
	STDMETHODIMP UpdateOverlayDisplay(DWORD) {return DD_OK;}
	STDMETHODIMP UpdateOverlayZOrder(DWORD,LPDIRECTDRAWSURFACE7) {return DD_OK;}
	STDMETHODIMP GetDDInterface(LPVOID*) {return DD_OK;}
	STDMETHODIMP PageLock(DWORD) {return DD_OK;}
	STDMETHODIMP PageUnlock(DWORD) {return DD_OK;}
	STDMETHODIMP SetSurfaceDesc(LPDDSURFACEDESC2,DWORD) {return DD_OK;}
	STDMETHODIMP SetPrivateData(REFGUID,LPVOID,DWORD,DWORD) {return DD_OK;}
	STDMETHODIMP GetPrivateData(REFGUID,LPVOID,LPDWORD) {return DD_OK;}
	STDMETHODIMP FreePrivateData(REFGUID) {return DD_OK;}
	STDMETHODIMP GetUniquenessValue(LPDWORD) {return DD_OK;}
	STDMETHODIMP ChangeUniquenessValue(void) {return DD_OK;}
	STDMETHODIMP SetPriority(DWORD) {return DD_OK;}
	STDMETHODIMP GetPriority(LPDWORD) {return DD_OK;}
	STDMETHODIMP SetLOD(DWORD) {return DD_OK;}
	STDMETHODIMP GetLOD(LPDWORD) {return DD_OK;}
};

//Remembers what the game asks for
class FakeDDraw: public IDirectDraw7
{
public:
	std::vector<DWORD> Caps; //Of each surface created
	FakeSurface Surface; //Returned each time
	int NbFullScreens=0; //How often the game asked for its size of the screen

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {return 0;}

	STDMETHODIMP CreateSurface(LPDDSURFACEDESC2 pDesc,LPDIRECTDRAWSURFACE7* ppSurface,IUnknown*)
	{
		Caps.push_back(pDesc->ddsCaps.dwCaps);
		*ppSurface=&Surface;
		return DD_OK;
	}

	STDMETHODIMP SetDisplayMode(DWORD,DWORD,DWORD,DWORD,DWORD)
	{
		NbFullScreens++;
		return DD_OK;
	}

	//Not used by the tests
	STDMETHODIMP Compact(void) {return DD_OK;}
	STDMETHODIMP CreateClipper(DWORD,LPDIRECTDRAWCLIPPER*,IUnknown*) {return DD_OK;}
	STDMETHODIMP CreatePalette(DWORD,LPPALETTEENTRY,LPDIRECTDRAWPALETTE*,IUnknown*) {return DD_OK;}
	STDMETHODIMP DuplicateSurface(LPDIRECTDRAWSURFACE7,LPDIRECTDRAWSURFACE7*) {return DD_OK;}
	STDMETHODIMP EnumDisplayModes(DWORD,LPDDSURFACEDESC2,LPVOID,LPDDENUMMODESCALLBACK2) {return DD_OK;}
	STDMETHODIMP EnumSurfaces(DWORD,LPDDSURFACEDESC2,LPVOID,LPDDENUMSURFACESCALLBACK7) {return DD_OK;}
	STDMETHODIMP FlipToGDISurface(void) {return DD_OK;}
	STDMETHODIMP GetCaps(LPDDCAPS,LPDDCAPS) {return DD_OK;}
	STDMETHODIMP GetDisplayMode(LPDDSURFACEDESC2) {return DD_OK;}
	STDMETHODIMP GetFourCCCodes(LPDWORD,LPDWORD) {return DD_OK;}
	STDMETHODIMP GetGDISurface(LPDIRECTDRAWSURFACE7*) {return DD_OK;}
	STDMETHODIMP GetMonitorFrequency(LPDWORD) {return DD_OK;}
	STDMETHODIMP GetScanLine(LPDWORD) {return DD_OK;}
	STDMETHODIMP GetVerticalBlankStatus(BOOL*) {return DD_OK;}
	STDMETHODIMP Initialize(GUID*) {return DD_OK;}
	STDMETHODIMP RestoreDisplayMode(void) {return DD_OK;}
	STDMETHODIMP SetCooperativeLevel(HWND,DWORD) {return DD_OK;}
	STDMETHODIMP WaitForVerticalBlank(DWORD,HANDLE) {return DD_OK;}
	STDMETHODIMP GetAvailableVidMem(LPDDSCAPS2,LPDWORD,LPDWORD) {return DD_OK;}
	STDMETHODIMP GetSurfaceFromDC(HDC,LPDIRECTDRAWSURFACE7*) {return DD_OK;}
	STDMETHODIMP RestoreAllSurfaces(void) {return DD_OK;}
	STDMETHODIMP TestCooperativeLevel(void) {return DD_OK;}
	STDMETHODIMP GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2,DWORD) {return DD_OK;}
	STDMETHODIMP StartModeTest(LPSIZE,DWORD,DWORD) {return DD_OK;}
	STDMETHODIMP EvaluateMode(DWORD,DWORD*) {return DD_OK;}
};
#endif
