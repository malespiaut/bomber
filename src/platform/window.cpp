#include "platform/window.h"
#include "core/keyboard.h"
#include "platform/drawing.h"
#include <SDL3/SDL.h>
#ifdef _WIN32
#include <windows.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#endif

static SDL_Window* pWindow;
static SDL_Renderer* pRenderer;
static SDL_Texture* pTexture; //Holds the picture. Belongs to the renderer
static Pace CurrentPace;

static bool MakeRenderer(void)
{
	SDL_DestroyRenderer(pRenderer);
	pTexture=NULL;
	pRenderer=SDL_CreateRenderer(pWindow,NULL);
	if(pRenderer==NULL)
	{
		return false;
	}
	SDL_SetRenderVSync(pRenderer,CurrentPace==Pace::OfScreen?1:SDL_RENDERER_VSYNC_DISABLED);
	SDL_SetRenderLogicalPresentation(pRenderer,PICTURE_WIDTH,PICTURE_HEIGHT,SDL_LOGICAL_PRESENTATION_LETTERBOX);
	//As drawing.cpp: 0xBBGGRR
	pTexture=SDL_CreateTexture(pRenderer,SDL_PIXELFORMAT_XBGR8888,SDL_TEXTUREACCESS_STREAMING,PICTURE_WIDTH,PICTURE_HEIGHT);
	SDL_SetTextureScaleMode(pTexture,SDL_SCALEMODE_PIXELART); //Sharp, and all pixels look equally large
	return pTexture!=NULL;
}

//Windows stops the program while the player drags an edge of the window: SDL calls this meanwhile
static bool SDLCALL ShowAgain(void*,SDL_Event* pEvent)
{
	if(pEvent->type==SDL_EVENT_WINDOW_EXPOSED)
	{
		ShowPicture();
	}
	return true;
}

//SDL takes the class of its windows away with the last one. Wine 9 can refuse that, and then the
//window of the next match has no class: keep it
static void KeepWindowClass(void)
{
#ifdef _WIN32
	static const bool IsKept=SDL_RegisterApp(NULL,0,NULL);
	(void)IsKept;
#endif
}

#ifdef _WIN32
//SDL knows a key by its scan number, and Wine gives some a wrong one
static bool SDLCALL CorrectKey(void*,MSG* pMessage)
{
	switch(pMessage->message)
	{
	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
		const uint8_t Scan=ScanOfPlace(PlaceOfMessage(pMessage->wParam,pMessage->lParam));
		if(Scan!=0)
		{
			const LPARAM SCAN_BITS=0x1ff0000;
			pMessage->lParam=(pMessage->lParam&~SCAN_BITS)|((Scan&0x7f)<<16)|((Scan&0x80)!=0?KF_EXTENDED<<16:0);
		}
		break;
	}
	return true;
}
#endif

bool OpenGameWindow(const std::string& Title,ScreenMode Mode,Pace Speed)
{
	CloseGameWindow();
	//The dialogs of Windows have the size that they had before: SDL would change it for the whole
	//program. This name is not in the headers of SDL
	SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS","unaware");
	KeepWindowClass();
	if(!SDL_InitSubSystem(SDL_INIT_VIDEO))
	{
		return false;
	}
	SDL_FlushEvents(SDL_EVENT_FIRST,SDL_EVENT_LAST); //Of the window before
	const SDL_WindowFlags Flags=SDL_WINDOW_RESIZABLE|(Mode==ScreenMode::Full?SDL_WINDOW_FULLSCREEN:0);
	pWindow=SDL_CreateWindow(Title.c_str(),PICTURE_WIDTH,PICTURE_HEIGHT,Flags);
	CurrentPace=Speed;
	if((pWindow==NULL)||!MakeRenderer())
	{
		SDL_DestroyWindow(pWindow);
		pWindow=NULL;
		pRenderer=NULL;
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		return false;
	}
	SDL_AddEventWatch(ShowAgain,NULL);
#ifdef _WIN32
	SDL_SetWindowsMessageHook(CorrectKey,NULL);
#endif
	SDL_StartTextInput(pWindow);
	SetScreenMode(Mode);
	return true;
}

void CloseGameWindow(void)
{
	if(pWindow==NULL)
	{
		return;
	}
	SDL_RemoveEventWatch(ShowAgain,NULL);
	SDL_DestroyRenderer(pRenderer);
	SDL_DestroyWindow(pWindow);
	pTexture=NULL;
	pRenderer=NULL;
	pWindow=NULL;
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void SetScreenMode(ScreenMode Mode)
{
	if(pWindow==NULL)
	{
		return;
	}
	const bool IsFull=Mode==ScreenMode::Full;
	SDL_SetWindowFullscreen(pWindow,IsFull); //The desktop keeps its size
	if(IsFull)
	{
		SDL_HideCursor();
	}
	else
	{
		SDL_ShowCursor();
	}
}

void SetWindowTitle(const std::string& Title)
{
	if(pWindow!=NULL)
	{
		SDL_SetWindowTitle(pWindow,Title.c_str());
	}
}

void ShowPicture(void)
{
	const uint32_t* const pPixels=GetPicture();
	if((pTexture==NULL)||(pPixels==NULL))
	{
		return;
	}
	SDL_UpdateTexture(pTexture,NULL,pPixels,PICTURE_WIDTH*sizeof(uint32_t));
	SDL_RenderClear(pRenderer); //Black
	SDL_RenderTexture(pRenderer,pTexture,NULL,NULL);
	SDL_RenderPresent(pRenderer);
}

static void AddKey(std::vector<WindowEvent>& Events,const SDL_KeyboardEvent& E)
{
	const SDL_Keycode Key=E.key;
	const SDL_Scancode Place=E.scancode;
	if(!E.repeat)
	{
		Events.push_back({WindowEventType::KeyPressed,"",Place});
	}
	if(Key==SDLK_BACKSPACE)
	{
		Events.push_back({WindowEventType::EraseKey,""});
	}
	if(E.repeat)
	{
		return;
	}
	if((Place>=SDL_SCANCODE_1)&&(Place<=SDL_SCANCODE_9))
	{
		Events.push_back({WindowEventType::NumberKey,"",Place-SDL_SCANCODE_1+1});
	}
	if((Key==SDLK_RETURN)||(Key==SDLK_KP_ENTER))
	{
		Events.push_back({WindowEventType::EnterKey,""});
	}
}

std::vector<WindowEvent> ReadWindowEvents(void)
{
	std::vector<WindowEvent> Events;
	SDL_Event E;
	while((pWindow!=NULL)&&SDL_PollEvent(&E))
	{
		switch(E.type)
		{
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		case SDL_EVENT_QUIT:
			Events.push_back({WindowEventType::Closed,""});
			break;

		case SDL_EVENT_KEY_UP:
			Events.push_back({WindowEventType::KeyReleased,"",E.key.scancode});
			break;

		case SDL_EVENT_KEY_DOWN:
			AddKey(Events,E.key);
			break;

		case SDL_EVENT_TEXT_INPUT:
			Events.push_back({WindowEventType::Letters,E.text.text});
			break;

		case SDL_EVENT_WINDOW_FOCUS_LOST:
			Events.push_back({WindowEventType::FocusLost,""});
			break;

		case SDL_EVENT_WINDOW_MINIMIZED:
			Events.push_back({WindowEventType::Minimised,""});
			break;

		//The graphics card took the texture away, for example after sleep
		case SDL_EVENT_RENDER_DEVICE_RESET:
		case SDL_EVENT_RENDER_DEVICE_LOST:
			MakeRenderer();
			break;
		}
	}
	return Events;
}

bool IsEnterDown(void)
{
	if(pWindow==NULL)
	{
		return false;
	}
	SDL_PumpEvents(); //They stay in the queue
	return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_RETURN];
}

void* GetWindowHandle(void)
{
	if(pWindow==NULL)
	{
		return NULL;
	}
	return SDL_GetPointerProperty(SDL_GetWindowProperties(pWindow),SDL_PROP_WINDOW_WIN32_HWND_POINTER,NULL);
}
