#include "platform/drawing.h"
#include <windows.h>
#include <ddraw.h>
#include <algorithm>
#include <filesystem>
#include <fstream>

const char FONT_NAME[]="MS Sans Serif";
const int FONT_POINTS=10;
const int POINTS_PER_INCH=72;

const int SPRITES_SIDE=512;
const int MAX_FILE_SIDE=2048;
const uintmax_t MAX_FILE_BYTES=17*1024*1024; //The largest one with 32 bits, and its header
const int FULL_SCREEN_BITS=32;
const uint32_t TRANSPARENT_COLOR=RGB(255,0,255);

//Not static: the tests put their own ones here
IDirectDraw7* pDirectDraw;
IDirectDrawSurface7* pPicture;
IDirectDrawSurface7* pSprites;
HFONT hFont;

static HWND hWindow;
static ScreenMode CurrentMode;
static bool IsInFront; //In the last frame

template<class Type>
static void Release(Type*& pObject)
{
	if(pObject!=NULL)
	{
		pObject->Release();
	}
	pObject=NULL;
}

static DDSURFACEDESC2 Describe(IDirectDrawSurface7* pSurface)
{
	DDSURFACEDESC2 Desc={};
	Desc.dwSize=sizeof(Desc);
	pSurface->GetSurfaceDesc(&Desc);
	return Desc;
}

//In the memory of the computer: only the processor draws, and Windows never takes it away
static IDirectDrawSurface7* CreateInMemory(int Width,int Height)
{
	DDSURFACEDESC2 Desc={};
	Desc.dwSize=sizeof(Desc);
	Desc.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
	Desc.dwWidth=Width;
	Desc.dwHeight=Height;
	Desc.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_SYSTEMMEMORY;
	IDirectDrawSurface7* pSurface=NULL;
	return pDirectDraw->CreateSurface(&Desc,&pSurface,NULL)==DD_OK?pSurface:NULL;
}

//A window has the colours of the desktop, which can have 16 bits
static DWORD ToPixel(uint32_t Color)
{
	const DDPIXELFORMAT Format=Describe(pPicture).ddpfPixelFormat;
	const DWORD MASKS[]={Format.dwRBitMask,Format.dwGBitMask,Format.dwBBitMask};
	DWORD Pixel=0;
	for(int c=0;c<3;c++)
	{
		const DWORD LowestBit=MASKS[c]&-MASKS[c];
		if(LowestBit!=0)
		{
			Pixel|=MASKS[c]/LowestBit*((Color>>8*c)&0xff)/255*LowestBit;
		}
	}
	return Pixel;
}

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

static void OpenFont(void)
{
	HDC hDC;
	if(pPicture->GetDC(&hDC)!=DD_OK)
	{
		return;
	}
	hFont=CreateFont(-MulDiv(FONT_POINTS,GetDeviceCaps(hDC,LOGPIXELSY),POINTS_PER_INCH),0,0,0,FW_BOLD,
		FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
		DEFAULT_PITCH|FF_DONTCARE,FONT_NAME);
	pPicture->ReleaseDC(hDC);
}

bool OpenDrawing(void* Window,ScreenMode Mode)
{
	hWindow=(HWND)Window;
	CurrentMode=Mode;
	IsInFront=true;
	if(!SetScreen(Mode))
	{
		CloseDrawing();
		return false;
	}
	if(hWindow!=NULL)
	{
		PlaceWindow(Mode);
	}

	pPicture=CreateInMemory(PICTURE_WIDTH,PICTURE_HEIGHT);
	pSprites=CreateInMemory(SPRITES_SIDE,SPRITES_SIDE);
	if((pPicture==NULL)||(pSprites==NULL))
	{
		CloseDrawing();
		return false;
	}
	OpenFont();
	return true;
}

void CloseDrawing(void)
{
	Release(pSprites);
	Release(pPicture);
	Release(pDirectDraw);
	if(hFont!=NULL)
	{
		DeleteObject(hFont);
	}
	hFont=NULL;
}

//GDI may leave anything in the fourth byte, which counts for the transparent colour
static void ClearFourthByte(void)
{
	DDSURFACEDESC2 Desc=Describe(pSprites);
	if((Desc.ddpfPixelFormat.dwRGBBitCount!=32)||(pSprites->Lock(NULL,&Desc,DDLOCK_WAIT|DDLOCK_SURFACEMEMORYPTR,NULL)!=DD_OK))
	{
		return;
	}
	for(int y=0;y<SPRITES_SIDE;y++)
	{
		DWORD* pLine=(DWORD*)((BYTE*)Desc.lpSurface+y*Desc.lPitch);
		for(int x=0;x<SPRITES_SIDE;x++)
		{
			pLine[x]&=0xffffff;
		}
	}
	pSprites->Unlock(NULL);
}

static bool CopyToSprites(HBITMAP hBitmap)
{
	BITMAP Size;
	HDC hTo;
	if((GetObject(hBitmap,sizeof(Size),&Size)==0)||(pSprites->GetDC(&hTo)!=DD_OK))
	{
		return false;
	}
	const HDC hFrom=CreateCompatibleDC(NULL);
	const HGDIOBJ hOld=SelectObject(hFrom,hBitmap);
	const bool IsCopied=StretchBlt(hTo,0,0,SPRITES_SIDE,SPRITES_SIDE,hFrom,0,0,Size.bmWidth,Size.bmHeight,SRCCOPY)!=0;
	SelectObject(hFrom,hOld);
	DeleteDC(hFrom);
	pSprites->ReleaseDC(hTo);
	return IsCopied;
}

//A skin can come from another player: Windows would make a picture of any size
static bool IsSmallBitmap(const std::string& Path)
{
	std::error_code Error;
	const uintmax_t Bytes=std::filesystem::file_size(Path,Error);
	if(Error||(Bytes>MAX_FILE_BYTES))
	{
		return false;
	}
	BITMAPFILEHEADER File;
	BITMAPINFOHEADER Info;
	std::ifstream In(Path,std::ios::binary);
	if(!In.read((char*)&File,sizeof(File))||!In.read((char*)&Info,sizeof(Info))||(Info.biSize<sizeof(Info)))
	{
		return false;
	}
	//A negative height: the first line is at the top
	return (Info.biWidth>0)&&(Info.biWidth<=MAX_FILE_SIDE)
		&&(Info.biHeight!=0)&&(Info.biHeight>=-MAX_FILE_SIDE)&&(Info.biHeight<=MAX_FILE_SIDE);
}

bool LoadSpriteFile(const std::string& Path)
{
	if(pSprites==NULL)
	{
		return true;
	}
	if(!IsSmallBitmap(Path))
	{
		return false;
	}
	const HBITMAP hBitmap=(HBITMAP)LoadImage(NULL,Path.c_str(),IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
	if(hBitmap==NULL)
	{
		return false;
	}
	const bool IsCopied=CopyToSprites(hBitmap);
	DeleteObject(hBitmap);
	if(!IsCopied)
	{
		return false;
	}

	ClearFourthByte();
	const DWORD Pixel=ToPixel(TRANSPARENT_COLOR);
	DDCOLORKEY Key={Pixel,Pixel};
	return pSprites->SetColorKey(DDCKEY_SRCBLT,&Key)==DD_OK;
}

void DrawSprite(int FromX,int FromY,int X,int Y,ColorKey Key)
{
	if(pPicture==NULL)
	{
		return;
	}
	RECT From={FromX,FromY,FromX+SPRITE_SIZE,FromY+SPRITE_SIZE};
	pPicture->BltFast(X,Y,pSprites,&From,DDBLTFAST_WAIT|(Key==ColorKey::Used?DDBLTFAST_SRCCOLORKEY:DDBLTFAST_NOCOLORKEY));
}

void FillArea(int X,int Y,int Width,int Height,uint32_t Color)
{
	RECT Area={std::max(X,0),std::max(Y,0),std::min(X+Width,PICTURE_WIDTH),std::min(Y+Height,PICTURE_HEIGHT)};
	if((pPicture==NULL)||(Area.left>=Area.right)||(Area.top>=Area.bottom))
	{
		return;
	}
	DDBLTFX Effects={};
	Effects.dwSize=sizeof(Effects);
	Effects.dwFillColor=ToPixel(Color);
	pPicture->Blt(&Area,NULL,NULL,DDBLT_WAIT|DDBLT_COLORFILL,&Effects);
}

struct TextSize GetTextSize(void)
{
	HDC hDC;
	if((pPicture==NULL)||(hFont==NULL)||(pPicture->GetDC(&hDC)!=DD_OK))
	{
		return {0,0};
	}
	TEXTMETRIC Metric={};
	const HGDIOBJ hOld=SelectObject(hDC,hFont);
	GetTextMetrics(hDC,&Metric);
	SelectObject(hDC,hOld);
	pPicture->ReleaseDC(hDC);
	return {int(Metric.tmAveCharWidth),int(Metric.tmHeight)};
}

void WriteText(const std::string& Text,int Middle,int Top,uint32_t Color,int MaxWidth)
{
	const struct TextSize Size=GetTextSize();
	HDC hDC;
	if((Size.Height==0)||(pPicture->GetDC(&hDC)!=DD_OK))
	{
		return;
	}
	const HGDIOBJ hOld=SelectObject(hDC,hFont);
	const RECT Shown={Middle-MaxWidth/2,Top,Middle-MaxWidth/2+MaxWidth,Top+Size.Height};
	SetBkMode(hDC,TRANSPARENT);
	SetTextAlign(hDC,TA_CENTER);
	SetTextColor(hDC,Color);
	ExtTextOut(hDC,Middle,Top,ETO_CLIPPED,&Shown,Text.c_str(),UINT(Text.size()),NULL);
	SelectObject(hDC,hOld);
	pPicture->ReleaseDC(hDC);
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
	if((pPicture==NULL)||(hWindow==NULL))
	{
		return;
	}
	KeepFullScreen();
	if(Speed==Pace::OfScreen)
	{
		pDirectDraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN,NULL);
	}
	HDC hFrom;
	if(pPicture->GetDC(&hFrom)!=DD_OK)
	{
		return;
	}
	const HDC hTo=GetDC(hWindow);
	BitBlt(hTo,0,0,PICTURE_WIDTH,PICTURE_HEIGHT,hFrom,0,0,SRCCOPY);
	ReleaseDC(hWindow,hTo);
	pPicture->ReleaseDC(hFrom);
}
