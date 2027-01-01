#include "platform/drawing.h"
#include "platform/files.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

const float FONT_HEIGHT=13; //As the letters of Windows that the game had before

const SDL_PixelFormat PIXELS=SDL_PIXELFORMAT_XBGR8888; //As the colors of the interface
const int SPRITES_SIDE=512;
const int MAX_FILE_SIDE=2048;
const size_t MAX_FILE_BYTES=17*1024*1024; //The largest one with 32 bits, and its header

static SDL_Surface* pPicture;
static struct
{
	SDL_Surface* pKeyed; //Knows the transparent color
	SDL_Surface* pSolid; //The same pixels, all drawn
} Sprites[2]; //For each SpriteSet
static SpriteSet Used;
static SDL_Surface* pLogo;
static TTF_Font* pFont;

bool OpenDrawing(void)
{
	CloseDrawing();
	pPicture=SDL_CreateSurface(PICTURE_WIDTH,PICTURE_HEIGHT,PIXELS);
	bool IsComplete=pPicture!=NULL;
	for(auto& S: Sprites)
	{
		S.pKeyed=SDL_CreateSurface(SPRITES_SIDE,SPRITES_SIDE,PIXELS);
		if(S.pKeyed!=NULL)
		{
			SDL_SetSurfaceColorKey(S.pKeyed,true,SDL_MapSurfaceRGB(S.pKeyed,255,0,255));
			S.pSolid=SDL_CreateSurfaceFrom(SPRITES_SIDE,SPRITES_SIDE,PIXELS,S.pKeyed->pixels,S.pKeyed->pitch);
		}
		IsComplete=IsComplete&&(S.pSolid!=NULL);
	}
	if(!IsComplete)
	{
		CloseDrawing();
	}
	return IsComplete;
}

void CloseDrawing(void)
{
	SDL_DestroySurface(pLogo);
	for(auto& S: Sprites)
	{
		SDL_DestroySurface(S.pSolid);
		SDL_DestroySurface(S.pKeyed);
		S={};
	}
	Used=SpriteSet::Game;
	SDL_DestroySurface(pPicture);
	pLogo=pPicture=NULL;
	if(pFont!=NULL)
	{
		TTF_CloseFont(pFont);
		TTF_Quit();
	}
	pFont=NULL;
}

bool LoadFont(const std::string& Path)
{
	if(pPicture==NULL)
	{
		return true;
	}
	if((pFont!=NULL)||!TTF_Init())
	{
		return pFont!=NULL;
	}
	pFont=TTF_OpenFont(Path.c_str(),FONT_HEIGHT);
	if(pFont==NULL)
	{
		TTF_Quit();
		return false;
	}
	TTF_SetFontHinting(pFont,TTF_HINTING_MONO);
	TTF_SetFontKerning(pFont,false); //Another library does it on each system
	return true;
}

static uint32_t LittleEndian(const std::string& Data,size_t Place)
{
	uint32_t Value=0;
	for(size_t b=0;b<4;b++)
	{
		Value|=uint32_t(uint8_t(Data[Place+b]))<<8*b;
	}
	return Value;
}

//A skin can come from another player: SDL would make a picture of any size
static bool IsSmallBitmap(const std::string& Data,int MaxWidth,int MaxHeight)
{
	const size_t HEADERS=54,INFO_SIZE_AT=14,WIDTH_AT=18,HEIGHT_AT=22;
	if((Data.size()<HEADERS)||(LittleEndian(Data,INFO_SIZE_AT)<HEADERS-INFO_SIZE_AT))
	{
		return false;
	}
	const int64_t Width=int32_t(LittleEndian(Data,WIDTH_AT)),Height=int32_t(LittleEndian(Data,HEIGHT_AT));
	const int64_t Lines=Height<0?-Height:Height; //Negative: the first line is at the top
	return (Width>0)&&(Width<=MaxWidth)&&(Lines>0)&&(Lines<=MaxHeight);
}

//NULL for a bad or larger file
static SDL_Surface* LoadBitmap(const std::string& Path,int MaxWidth,int MaxHeight)
{
	std::string Data;
	if(!LoadFileData(Path,Data,MAX_FILE_BYTES)||!IsSmallBitmap(Data,MaxWidth,MaxHeight))
	{
		return NULL;
	}
	SDL_Surface* const pFile=SDL_LoadBMP_IO(SDL_IOFromConstMem(Data.data(),Data.size()),true);
	if(pFile!=NULL)
	{
		SDL_SetSurfaceBlendMode(pFile,SDL_BLENDMODE_NONE); //The fourth byte of a pixel says nothing
	}
	return pFile;
}

bool LoadSpriteFile(const std::string& Path,SpriteSet Set)
{
	if(pPicture==NULL)
	{
		return true;
	}
	SDL_Surface* const pFile=LoadBitmap(Path,MAX_FILE_SIDE,MAX_FILE_SIDE);
	if(pFile==NULL)
	{
		return false;
	}
	const bool IsCopied=SDL_BlitSurfaceScaled(pFile,NULL,Sprites[(int)Set].pSolid,NULL,SDL_SCALEMODE_NEAREST);
	SDL_DestroySurface(pFile);
	return IsCopied;
}

void UseSprites(SpriteSet Set)
{
	Used=Set;
}

bool LoadLogo(const std::string& Path)
{
	if(pPicture==NULL)
	{
		return true;
	}
	SDL_DestroySurface(pLogo);
	pLogo=LoadBitmap(Path,PICTURE_WIDTH,PICTURE_HEIGHT);
	return pLogo!=NULL;
}

void DrawLogo(int Middle,int Top)
{
	if(pLogo==NULL)
	{
		return;
	}
	const SDL_Rect To={Middle-pLogo->w/2,Top,pLogo->w,pLogo->h};
	SDL_BlitSurface(pLogo,NULL,pPicture,&To);
}

void DrawSprite(int FromX,int FromY,int X,int Y,ColorKey Key)
{
	const SDL_Rect From={FromX,FromY,SPRITE_SIZE,SPRITE_SIZE};
	const SDL_Rect To={X,Y,SPRITE_SIZE,SPRITE_SIZE};
	const auto& S=Sprites[(int)Used];
	SDL_BlitSurface(Key==ColorKey::Used?S.pKeyed:S.pSolid,&From,pPicture,&To);
}

void FillArea(int X,int Y,int Width,int Height,uint32_t Color)
{
	const SDL_Rect Area={X,Y,Width,Height};
	if((pPicture!=NULL)&&!SDL_RectEmpty(&Area))
	{
		SDL_FillSurfaceRect(pPicture,&Area,Color);
	}
}

struct TextSize GetTextSize(void)
{
	const char LETTERS[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
	int Width=0,Height=0;
	if((pFont==NULL)||!TTF_GetStringSize(pFont,LETTERS,0,&Width,&Height))
	{
		return {0,0};
	}
	return {Width/int(sizeof(LETTERS)-1),Height};
}

int GetTextWidth(const std::string& Text)
{
	int Width=0;
	if((pFont==NULL)||Text.empty()||!TTF_GetStringSize(pFont,Text.c_str(),Text.size(),&Width,NULL))
	{
		return 0;
	}
	return Width;
}

void WriteText(const std::string& Text,int Middle,int Top,uint32_t Color,int MaxWidth)
{
	if((pFont==NULL)||Text.empty())
	{
		return;
	}
	//Without soft edges: they would mix with each other where a text is drawn twice
	const SDL_Color Ink={uint8_t(Color),uint8_t(Color>>8),uint8_t(Color>>16),SDL_ALPHA_OPAQUE};
	SDL_Surface* pText=TTF_RenderText_Solid(pFont,Text.c_str(),Text.size(),Ink);
	if(pText==NULL)
	{
		return;
	}
	const SDL_Rect Shown={Middle-MaxWidth/2,0,MaxWidth,PICTURE_HEIGHT};
	const SDL_Rect To={Middle-pText->w/2,Top,pText->w,pText->h};
	SDL_SetSurfaceClipRect(pPicture,&Shown);
	SDL_BlitSurface(pText,NULL,pPicture,&To);
	SDL_SetSurfaceClipRect(pPicture,NULL);
	SDL_DestroySurface(pText);
}

const uint32_t* GetPicture(void)
{
	return pPicture!=NULL?(const uint32_t*)pPicture->pixels:NULL;
}
