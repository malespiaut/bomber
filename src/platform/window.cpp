#include "platform/window.h"
#include "platform/drawing.h"
#include <windows.h>
#include <ddraw.h>

const int FULL_SCREEN_BITS=32;

IDirectDraw7* pDirectDraw; //Only for the size of the full screen and its pace. The tests put their own one here
static HWND hWindow;
static ScreenMode CurrentMode;
static bool IsInFront; //In the last frame

static bool SetScreen(ScreenMode Mode)
{
	if(pDirectDraw==NULL)
	{
		CoCreateInstance(CLSID_DirectDraw,NULL,CLSCTX_INPROC_SERVER,IID_IDirectDraw7,(void**)&pDirectDraw);
		if((pDirectDraw==NULL)||(pDirectDraw->Initialize(NULL)!=DD_OK))
		{
			return false;
		}
	}
	if(Mode==ScreenMode::Window)
	{
		return pDirectDraw->SetCooperativeLevel(hWindow,DDSCL_NORMAL)==DD_OK;
	}
	return (pDirectDraw->SetCooperativeLevel(hWindow,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN|DDSCL_ALLOWREBOOT)==DD_OK)
		&&(pDirectDraw->SetDisplayMode(PICTURE_WIDTH,PICTURE_HEIGHT,FULL_SCREEN_BITS,0,0)==DD_OK);
}

//In the middle of a desktop, or over all of it
static void PlaceWindow(ScreenMode Mode)
{
	const int ScreenWidth=GetSystemMetrics(SM_CXSCREEN),ScreenHeight=GetSystemMetrics(SM_CYSCREEN);
	const bool IsFull=Mode==ScreenMode::Full;
	const int Width=IsFull?ScreenWidth:PICTURE_WIDTH,Height=IsFull?ScreenHeight:PICTURE_HEIGHT;
	SetWindowPos(hWindow,IsFull?HWND_TOPMOST:HWND_NOTOPMOST,(ScreenWidth-Width)/2,(ScreenHeight-Height)/2,
		Width,Height,SWP_SHOWWINDOW);
}

bool OpenGameWindow(void* Window,ScreenMode Mode)
{
	hWindow=(HWND)Window;
	CurrentMode=Mode;
	IsInFront=true;
	if(!SetScreen(Mode))
	{
		CloseGameWindow();
		return false;
	}
	PlaceWindow(Mode);
	return true;
}

void CloseGameWindow(void)
{
	if(pDirectDraw!=NULL)
	{
		pDirectDraw->Release();
	}
	pDirectDraw=NULL;
	hWindow=NULL;
}

//Windows takes it away when another program comes to the front
static void KeepFullScreen(void)
{
	const bool WasInFront=IsInFront;
	IsInFront=GetForegroundWindow()==hWindow;
	if((CurrentMode==ScreenMode::Full)&&IsInFront&&!WasInFront)
	{
		SetScreen(CurrentMode);
		PlaceWindow(CurrentMode);
	}
}

void ShowPicture(Pace Speed)
{
	const uint32_t* const pPixels=GetPicture();
	if((pPixels==NULL)||(hWindow==NULL))
	{
		return;
	}
	KeepFullScreen();
	if(Speed==Pace::OfScreen)
	{
		pDirectDraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN,NULL);
	}
	BITMAPV4HEADER Info={};
	Info.bV4Size=sizeof(Info);
	Info.bV4Width=PICTURE_WIDTH;
	Info.bV4Height=-PICTURE_HEIGHT; //The first line is at the top
	Info.bV4Planes=1;
	Info.bV4BitCount=32;
	Info.bV4V4Compression=BI_BITFIELDS;
	Info.bV4RedMask=RGB(255,0,0);
	Info.bV4GreenMask=RGB(0,255,0);
	Info.bV4BlueMask=RGB(0,0,255);
	const HDC hTo=GetDC(hWindow);
	SetDIBitsToDevice(hTo,0,0,PICTURE_WIDTH,PICTURE_HEIGHT,0,0,0,PICTURE_HEIGHT,pPixels,(BITMAPINFO*)&Info,DIB_RGB_COLORS);
	ReleaseDC(hWindow,hTo);
}
