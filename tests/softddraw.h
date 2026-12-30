#ifndef _SOFTDDRAW_H_
#define _SOFTDDRAW_H_
#include "fakeddraw.h"
#include <memory>
#include <utility>

//A surface that really holds pixels: 0x00RRGGBB, first line at the top
class SoftSurface: public FakeSurface
{
public:
	SoftSurface(int SizeX,int SizeY)
	{
		Init(SizeX,SizeY,32,SizeX*4);
		BITMAPINFO Info;
		memset(&Info,0,sizeof(Info));
		Info.bmiHeader.biSize=sizeof(Info.bmiHeader);
		Info.bmiHeader.biWidth=SizeX;
		Info.bmiHeader.biHeight=-SizeY;
		Info.bmiHeader.biPlanes=1;
		Info.bmiHeader.biBitCount=32;
		hPixels=CreateCompatibleDC(NULL);
		SelectObject(hPixels,CreateDIBSection(NULL,&Info,DIB_RGB_COLORS,(void**)&pPixels,NULL,0));
	}

	DWORD GetColor(int x,int y) const {return pPixels[y*Desc.dwWidth+x]&0xffffff;}

	//Fonts will change. Text then goes to a place outside of the surface
	void HideText(void)
	{
		SetTextAlign(hPixels,TA_UPDATECP);
		MoveToEx(hPixels,-10000,-10000,NULL);
	}

	//32 pixels wide and high
	void FillCell(int X,int Y,DWORD Color)
	{
		for(int y=Y;y<Y+32;y++)
			std::fill_n(pPixels+y*Desc.dwWidth+X,32,Color);
	}

	//From this line down
	void FillFrom(DWORD Line,DWORD Color)
	{
		std::fill(pPixels+Line*Desc.dwWidth,pPixels+Desc.dwHeight*Desc.dwWidth,Color);
	}

	STDMETHODIMP GetDC(HDC* phDC)
	{
		if(hrGetDC==DD_OK)
			*phDC=hPixels;
		return hrGetDC;
	}

	STDMETHODIMP ReleaseDC(HDC)
	{
		GdiFlush();
		return DD_OK;
	}

	STDMETHODIMP Lock(LPRECT,LPDDSURFACEDESC2 pDesc,DWORD,HANDLE)
	{
		*pDesc=Desc;
		pDesc->lpSurface=pPixels;
		return DD_OK;
	}

	STDMETHODIMP SetColorKey(DWORD,LPDDCOLORKEY pKey)
	{
		ColorKey=pKey->dwColorSpaceLowValue&0xffffff;
		return DD_OK;
	}

	//The game only fills whole surfaces
	STDMETHODIMP Blt(LPRECT pTo,LPDIRECTDRAWSURFACE7,LPRECT,DWORD Flags,LPDDBLTFX pEffects)
	{
		if((pTo!=NULL)||((Flags&DDBLT_COLORFILL)==0))
			return DDERR_UNSUPPORTED;
		std::fill(pPixels,pPixels+Desc.dwWidth*Desc.dwHeight,pEffects->dwFillColor);
		return DD_OK;
	}

	//As the real one: draws nothing if a part is outside
	STDMETHODIMP BltFast(DWORD X,DWORD Y,LPDIRECTDRAWSURFACE7 pFrom,LPRECT pRect,DWORD Flags)
	{
		const SoftSurface& From=*static_cast<SoftSurface*>(pFrom);
		const RECT All={0,0,(LONG)From.Desc.dwWidth,(LONG)From.Desc.dwHeight};
		const RECT R=pRect!=NULL?*pRect:All;
		if((R.left<0)||(R.top<0)||(R.right>All.right)||(R.bottom>All.bottom)||(R.left>=R.right)||(R.top>=R.bottom))
			return DDERR_INVALIDRECT;
		const DWORD SizeX=R.right-R.left,SizeY=R.bottom-R.top;
		if((X>Desc.dwWidth)||(SizeX>Desc.dwWidth-X)||(Y>Desc.dwHeight)||(SizeY>Desc.dwHeight-Y))
			return DDERR_INVALIDRECT;

		for(DWORD y=0;y<SizeY;y++)
			for(DWORD x=0;x<SizeX;x++)
			{
				const DWORD Color=From.GetColor(R.left+x,R.top+y);
				if(((Flags&DDBLTFAST_SRCCOLORKEY)==0)||(Color!=From.ColorKey))
					pPixels[(Y+y)*Desc.dwWidth+X+x]=Color;
			}
		return DD_OK;
	}

	//The screen and its back buffer change places
	STDMETHODIMP GetAttachedSurface(LPDDSCAPS2,LPDIRECTDRAWSURFACE7* ppBack)
	{
		pBack.reset(new SoftSurface(Desc.dwWidth,Desc.dwHeight));
		*ppBack=pBack.get();
		return DD_OK;
	}

	STDMETHODIMP Flip(LPDIRECTDRAWSURFACE7,DWORD)
	{
		std::swap(pPixels,pBack->pPixels);
		std::swap(hPixels,pBack->hPixels);
		return DD_OK;
	}

private:
	HDC hPixels;
	DWORD* pPixels;
	DWORD ColorKey=0;
	std::unique_ptr<SoftSurface> pBack;
};

class SoftDDraw: public FakeDDraw
{
public:
	STDMETHODIMP CreateSurface(LPDDSURFACEDESC2 pDesc,LPDIRECTDRAWSURFACE7* ppSurface,IUnknown*)
	{
		const bool bSized=(pDesc->dwFlags&DDSD_WIDTH)!=0;
		*ppSurface=new SoftSurface(bSized?pDesc->dwWidth:640,bSized?pDesc->dwHeight:480);
		return DD_OK;
	}
};
#endif
