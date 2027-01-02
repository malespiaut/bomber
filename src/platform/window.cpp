#include "platform/window.h"
#include "core/keyboard.h"
#include "core/text.h"
#include "platform/drawing.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <utility>
#ifdef _WIN32
#include <windows.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#endif

static SDL_Window* pWindow;
static SDL_Renderer* pRenderer;
static SDL_Texture* pTexture; //Holds the picture. Belongs to the renderer
static Pace CurrentPace;
static ScreenMode CurrentMode;
static Pointer CurrentPointer=Pointer::HiddenInFullScreen;
static bool IsHeldBefore[SDL_SCANCODE_COUNT]; //Since a time before OpenGameWindow

//The left button of the mouse, while it stays down
static bool IsButtonDown;
static Uint64 NextRepeat;
static WindowEvent HeldAt={WindowEventType::MouseHeld,""};

static void ApplyPace(void)
{
	SDL_SetRenderVSync(pRenderer,CurrentPace==Pace::OfScreen?1:SDL_RENDERER_VSYNC_DISABLED);
}

static bool MakeRenderer(void)
{
	SDL_DestroyRenderer(pRenderer);
	pTexture=NULL;
	pRenderer=SDL_CreateRenderer(pWindow,NULL);
	if(pRenderer==NULL)
	{
		return false;
	}
	ApplyPace();
	SDL_SetRenderLogicalPresentation(pRenderer,PICTURE_WIDTH,PICTURE_HEIGHT,SDL_LOGICAL_PRESENTATION_LETTERBOX);
	//As drawing.cpp: 0xBBGGRR
	pTexture=SDL_CreateTexture(pRenderer,SDL_PIXELFORMAT_XBGR8888,SDL_TEXTUREACCESS_STREAMING,PICTURE_WIDTH,PICTURE_HEIGHT);
	SDL_SetTextureScaleMode(pTexture,SDL_SCALEMODE_PIXELART); //Sharp, and all pixels look equally large
	return pTexture!=NULL;
}

static std::function<void(void)> HeldStep;

void SetHeldStep(std::function<void(void)> Step)
{
	HeldStep=std::move(Step);
}

//Windows stops the program while the player holds the window: SDL calls this meanwhile
static bool SDLCALL ShowAgain(void*,SDL_Event* pEvent)
{
	static bool IsInside;
	if((pEvent->type!=SDL_EVENT_WINDOW_EXPOSED)||IsInside)
	{
		return true;
	}
	IsInside=true;
	HeldStep?HeldStep():ShowPicture();
	IsInside=false;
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

//A dialog gets the release of the key that opened it. SDL would take the next press for a repetition
static void PumpEvents(void)
{
	SDL_PumpEvents();
#ifdef _WIN32
	int Count=0;
	const bool* const pKeys=SDL_GetKeyboardState(&Count);
	if(std::find(pKeys,pKeys+Count,true)==pKeys+Count)
	{
		return;
	}
	for(int Key=VK_BACK;Key<0xff;Key++) //The mouse is before
	{
		if((GetAsyncKeyState(Key)&0x8000)!=0)
		{
			return;
		}
	}
	SDL_ResetKeyboard();
#endif
}

static void Forget(SDL_EventType First,SDL_EventType Last)
{
	PumpEvents();
	SDL_FlushEvents(First,Last);
	int Count=0;
	const bool* const pKeys=SDL_GetKeyboardState(&Count);
	std::copy_n(pKeys,std::min<int>(Count,SDL_SCANCODE_COUNT),IsHeldBefore);
	IsButtonDown=false;
}

static void ForgetEvents(void)
{
	Forget(SDL_EVENT_FIRST,SDL_EVENT_LAST);
}

void ForgetInput(void)
{
	if(pWindow!=NULL)
	{
		Forget(SDL_EVENT_KEY_DOWN,SDL_EVENT_MOUSE_WHEEL); //All keys, letters and the mouse
	}
}

bool OpenGameWindow(const std::string& Title,ScreenMode Mode,Pace Speed)
{
	CurrentPace=Speed;
	if(pWindow!=NULL)
	{
		SetWindowTitle(Title);
		SetScreenMode(Mode);
		ApplyPace();
		ForgetEvents();
		return true;
	}
	//The dialogs of Windows have the size that they had before: SDL would change it for the whole
	//program. This name is not in the headers of SDL
	SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS","unaware");
	//Without Num Lock, the numeric keypad moves in the menus. The rest is as in SDL
	SDL_SetHint(SDL_HINT_KEYCODE_OPTIONS,"hide_numpad,french_numbers,latin_letters");
	KeepWindowClass();
	if(!SDL_InitSubSystem(SDL_INIT_VIDEO))
	{
		return false;
	}
	ForgetEvents(); //Of the window before
	const SDL_WindowFlags Flags=SDL_WINDOW_RESIZABLE|(Mode==ScreenMode::Full?SDL_WINDOW_FULLSCREEN:0);
	pWindow=SDL_CreateWindow(Title.c_str(),PICTURE_WIDTH,PICTURE_HEIGHT,Flags);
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
	IsButtonDown=false;
	CurrentPointer=Pointer::HiddenInFullScreen;
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool IsWindowOpen(void)
{
	return pWindow!=NULL;
}

void ShowMessageBox(const std::string& Title,const std::string& Text)
{
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,Title.c_str(),Text.c_str(),pWindow);
}

void SetPointer(Pointer New)
{
	if(pWindow==NULL)
	{
		return;
	}
	CurrentPointer=New;
	if((New==Pointer::HiddenInFullScreen)&&(CurrentMode==ScreenMode::Full))
	{
		SDL_HideCursor();
	}
	else
	{
		SDL_ShowCursor();
	}
}

void SetScreenMode(ScreenMode Mode)
{
	if(pWindow==NULL)
	{
		return;
	}
	SDL_SetWindowFullscreen(pWindow,Mode==ScreenMode::Full); //The desktop keeps its size
	CurrentMode=Mode;
	SetPointer(CurrentPointer);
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

//With Ctrl. Alt Gr is Ctrl and Alt under Windows, and writes letters
static bool IsCommand(const SDL_KeyboardEvent& E)
{
	return ((E.mod&SDL_KMOD_CTRL)!=0)&&((E.mod&SDL_KMOD_ALT)==0);
}

static MenuKey FindMenuKey(const SDL_KeyboardEvent& E)
{
	switch(E.key)
	{
	case SDLK_UP: return MenuKey::Up;
	case SDLK_DOWN: return MenuKey::Down;
	case SDLK_LEFT: return MenuKey::Left;
	case SDLK_RIGHT: return MenuKey::Right;
	case SDLK_PAGEUP: return MenuKey::PageUp;
	case SDLK_PAGEDOWN: return MenuKey::PageDown;
	case SDLK_HOME: return MenuKey::Home;
	case SDLK_END: return MenuKey::End;
	case SDLK_TAB: return (E.mod&SDL_KMOD_SHIFT)!=0?MenuKey::Previous:MenuKey::Next;
	case SDLK_DELETE: return MenuKey::Delete;
	case SDLK_A: return IsCommand(E)?MenuKey::MarkAll:MenuKey::None;
	default: return MenuKey::None;
	}
}

static std::string ReadClipboard(void)
{
	char* const szAll=SDL_GetClipboardText();
	char szStart[MAX_PASTED+1];
	CopyText(szStart,sizeof(szStart),szAll!=NULL?szAll:"");
	SDL_free(szAll);
	return szStart;
}

static void AddMenuKey(std::vector<WindowEvent>& Events,const SDL_KeyboardEvent& E)
{
	const MenuKey Key=FindMenuKey(E);
	if(Key!=MenuKey::None)
	{
		Events.push_back({WindowEventType::MenuKey,"",0,0,0,Key});
	}
	if((E.key==SDLK_V)&&!E.repeat&&IsCommand(E))
	{
		Events.push_back({WindowEventType::Pasted,ReadClipboard()});
	}
}

static WindowEvent AtMouse(WindowEventType Type,float X,float Y,int Number=0)
{
	return {Type,"",Number,int(std::floor(X)),int(std::floor(Y))};
}

static void AddMouse(std::vector<WindowEvent>& Events,SDL_Event E)
{
	const Uint64 FIRST_REPEAT_MS=400;
	SDL_ConvertEventToRenderCoordinates(pRenderer,&E); //From the window to the picture
	switch(E.type)
	{
	case SDL_EVENT_MOUSE_MOTION:
		Events.push_back(AtMouse(WindowEventType::MouseMoved,E.motion.x,E.motion.y));
		break;

	case SDL_EVENT_MOUSE_WHEEL:
		if(E.wheel.integer_y!=0)
		{
			Events.push_back(AtMouse(WindowEventType::WheelTurned,E.wheel.mouse_x,E.wheel.mouse_y,-E.wheel.integer_y));
		}
		return;

	default:
		if(E.button.button!=SDL_BUTTON_LEFT)
		{
			return;
		}
		IsButtonDown=E.type==SDL_EVENT_MOUSE_BUTTON_DOWN;
		NextRepeat=SDL_GetTicks()+FIRST_REPEAT_MS;
		Events.push_back(AtMouse(IsButtonDown?WindowEventType::MousePressed:WindowEventType::MouseReleased,E.button.x,E.button.y,E.button.clicks));
		break;
	}
	HeldAt.X=Events.back().X;
	HeldAt.Y=Events.back().Y;
}

static void RepeatButton(std::vector<WindowEvent>& Events)
{
	const Uint64 REPEAT_MS=50;
	if(IsButtonDown&&(SDL_GetTicks()>=NextRepeat))
	{
		NextRepeat=SDL_GetTicks()+REPEAT_MS;
		Events.push_back(HeldAt);
	}
}

static void AddKey(std::vector<WindowEvent>& Events,const SDL_KeyboardEvent& E)
{
	const SDL_Keycode Key=E.key;
	const SDL_Scancode Place=E.scancode;
	if(!E.repeat)
	{
		IsHeldBefore[Place]=false;
		Events.push_back({WindowEventType::KeyPressed,"",Place});
	}
	if(Key==SDLK_BACKSPACE)
	{
		Events.push_back({WindowEventType::EraseKey,""});
	}
	AddMenuKey(Events,E);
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
		Events.push_back({WindowEventType::EnterKey,"",0,0,0,MenuKey::None,(E.mod&SDL_KMOD_ALT)!=0});
	}
}

std::vector<WindowEvent> ReadWindowEvents(void)
{
	std::vector<WindowEvent> Events;
	SDL_Event E;
	if(pWindow!=NULL)
	{
		PumpEvents();
	}
	while((pWindow!=NULL)&&SDL_PollEvent(&E))
	{
		switch(E.type)
		{
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		case SDL_EVENT_QUIT:
			Events.push_back({WindowEventType::Closed,""});
			break;

		case SDL_EVENT_KEY_UP:
			if(!std::exchange(IsHeldBefore[E.key.scancode],false))
			{
				Events.push_back({WindowEventType::KeyReleased,"",E.key.scancode});
			}
			break;

		case SDL_EVENT_KEY_DOWN:
			AddKey(Events,E.key);
			break;

		case SDL_EVENT_TEXT_INPUT:
			Events.push_back({WindowEventType::Letters,E.text.text});
			break;

		case SDL_EVENT_MOUSE_MOTION:
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
		case SDL_EVENT_MOUSE_WHEEL:
			AddMouse(Events,E);
			break;

		case SDL_EVENT_WINDOW_FOCUS_LOST:
			IsButtonDown=false;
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
	RepeatButton(Events);
	return Events;
}

void WaitForEvents(int MaxMs)
{
	if(pWindow!=NULL)
	{
		SDL_WaitEventTimeout(NULL,MaxMs);
	}
}

std::string KeyOfLayout(uint8_t Place)
{
	return SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_Scancode(Place),SDL_KMOD_NONE,true));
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
