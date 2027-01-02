//A window without a screen. Under Windows, a real one too
#include "core/keyboard.h"
#include "platform/drawing.h"
#include "platform/window.h"
#include "check.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdint>
#include <string>

static const uint32_t LEFT_COLOR=0x0a14c8; //0xBBGGRR
static const uint32_t RIGHT_COLOR=0xc81e05;
static const uint32_t BLACK=0;

static void Setup(void)
{
	CloseGameWindow();
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software"); //Its pictures can be read back
	CHECK(OpenDrawing());
	FillArea(0,0,PICTURE_WIDTH/2,PICTURE_HEIGHT,LEFT_COLOR);
	FillArea(PICTURE_WIDTH/2,0,PICTURE_WIDTH/2,PICTURE_HEIGHT,RIGHT_COLOR);
}

static SDL_Window* GetWindow(void)
{
	int Count=0;
	SDL_Window** pAll=SDL_GetWindows(&Count);
	SDL_Window* pFirst=Count==1?pAll[0]:NULL;
	SDL_free(pAll);
	CHECK(pFirst!=NULL);
	return pFirst;
}

static uint32_t ColorAt(SDL_Surface* pShown,int X,int Y)
{
	Uint8 Red=0,Green=0,Blue=0;
	CHECK(SDL_ReadSurfacePixel(pShown,X,Y,&Red,&Green,&Blue,NULL));
	return Red|uint32_t(Green)<<8|uint32_t(Blue)<<16;
}

//The picture is as large as possible, in the middle, and all around it is black
static void CheckShown(void)
{
	const int EDGE=2; //Of rounding
	SDL_Surface* pShown=SDL_RenderReadPixels(SDL_GetRenderer(GetWindow()),NULL);
	CHECK(pShown!=NULL);
	if(pShown==NULL)
	{
		return;
	}
	const double Scale=std::min(double(pShown->w)/PICTURE_WIDTH,double(pShown->h)/PICTURE_HEIGHT);
	const double Width=PICTURE_WIDTH*Scale,Height=PICTURE_HEIGHT*Scale;
	const double Left=(pShown->w-Width)/2,Top=(pShown->h-Height)/2;
	int NbWrong=0;
	for(int y=0;y<pShown->h;y++)
	{
		for(int x=0;x<pShown->w;x++)
		{
			const double FromEdge=std::min({std::abs(x-Left),std::abs(x-Left-Width),std::abs(y-Top),std::abs(y-Top-Height),std::abs(x-pShown->w/2.0)});
			if(FromEdge<=EDGE)
			{
				continue;
			}
			const bool IsInside=(x>Left)&&(x<Left+Width)&&(y>Top)&&(y<Top+Height);
			const uint32_t Expected=!IsInside?BLACK:x<pShown->w/2?LEFT_COLOR:RIGHT_COLOR;
			NbWrong+=ColorAt(pShown,x,y)!=Expected;
		}
	}
	CHECK(NbWrong==0);
	SDL_DestroySurface(pShown);
}

static void TestAllSizes(void)
{
	const SDL_Point SIZES[]={{640,480},{1280,960},{1000,480},{640,1100},{333,777},{801,599},{100,20}};
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	CHECK((SDL_GetWindowFlags(GetWindow())&SDL_WINDOW_RESIZABLE)!=0);
	for(const SDL_Point Size: SIZES)
	{
		CHECK(SDL_SetWindowSize(GetWindow(),Size.x,Size.y));
		ReadWindowEvents();
		ShowPicture();
		CheckShown();
	}
}

//All pixels of the picture, one by one
static void TestSamePixels(void)
{
	for(int y=0;y<PICTURE_HEIGHT;y+=8)
	{
		for(int x=0;x<PICTURE_WIDTH;x+=8)
		{
			FillArea(x,y,8,8,uint32_t(x*y*2654435761u)>>8);
		}
	}
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ShowPicture();
	SDL_Surface* pShown=SDL_RenderReadPixels(SDL_GetRenderer(GetWindow()),NULL);
	int NbWrong=0;
	for(int p=0;p<PICTURE_WIDTH*PICTURE_HEIGHT;p++)
	{
		NbWrong+=ColorAt(pShown,p%PICTURE_WIDTH,p/PICTURE_WIDTH)!=(GetPicture()[p]&0xffffff);
	}
	CHECK(NbWrong==0);
	SDL_DestroySurface(pShown);
}

static bool IsFull(void)
{
	return (SDL_GetWindowFlags(GetWindow())&SDL_WINDOW_FULLSCREEN)!=0;
}

static void TestFullScreen(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Full,Pace::OfScreen));
	CHECK(IsFull()&&!SDL_CursorVisible());
	ShowPicture();
	CheckShown();
	SetScreenMode(ScreenMode::Window);
	CHECK(!IsFull()&&SDL_CursorVisible());
	ReadWindowEvents();
	ShowPicture();
	CheckShown();
	SetScreenMode(ScreenMode::Full);
	CHECK(IsFull()&&!SDL_CursorVisible());
}

static void Push(SDL_EventType Type,SDL_Keycode Key=SDLK_UNKNOWN,SDL_Scancode Place=SDL_SCANCODE_UNKNOWN)
{
	SDL_Event E={};
	E.type=Type;
	if((Type==SDL_EVENT_KEY_DOWN)||(Type==SDL_EVENT_KEY_UP))
	{
		E.key.key=Key;
		E.key.scancode=Place;
	}
	if(Type==SDL_EVENT_TEXT_INPUT)
	{
		E.text.text="é日😀";
	}
	CHECK(SDL_PushEvent(&E));
}

//Removes them from Events, and gives their places
static std::vector<int> TakePressed(std::vector<WindowEvent>& Events)
{
	std::vector<int> Places;
	std::vector<WindowEvent> Others;
	for(const WindowEvent& E: Events)
	{
		if(E.Type==WindowEventType::KeyPressed)
		{
			Places.push_back(E.Number);
		}
		else
		{
			Others.push_back(E);
		}
	}
	Events=Others;
	return Places;
}

static void TestEvents(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	CHECK(ReadWindowEvents().empty());
	CHECK(SDL_TextInputActive(GetWindow()));

	Push(SDL_EVENT_WINDOW_CLOSE_REQUESTED);
	Push(SDL_EVENT_KEY_DOWN,SDLK_A,SDL_SCANCODE_A);
	Push(SDL_EVENT_KEY_UP,SDLK_A,SDL_SCANCODE_A);
	Push(SDL_EVENT_KEY_DOWN,SDLK_AMPERSAND,SDL_SCANCODE_1); //As on a French keyboard
	Push(SDL_EVENT_TEXT_INPUT);
	Push(SDL_EVENT_KEY_DOWN,SDLK_9,SDL_SCANCODE_9);
	Push(SDL_EVENT_KEY_DOWN,SDLK_0,SDL_SCANCODE_0);
	Push(SDL_EVENT_KEY_DOWN,SDLK_BACKSPACE,SDL_SCANCODE_BACKSPACE);
	Push(SDL_EVENT_KEY_DOWN,SDLK_KP_ENTER,SDL_SCANCODE_KP_ENTER);
	Push(SDL_EVENT_KEY_DOWN,SDLK_RETURN,SDL_SCANCODE_RETURN);
	Push(SDL_EVENT_WINDOW_FOCUS_LOST);
	Push(SDL_EVENT_WINDOW_MINIMIZED);
	const WindowEventType EXPECTED[]={WindowEventType::Closed,WindowEventType::KeyReleased,WindowEventType::NumberKey,WindowEventType::Letters,
		WindowEventType::NumberKey,WindowEventType::EraseKey,WindowEventType::EnterKey,WindowEventType::EnterKey,WindowEventType::FocusLost,WindowEventType::Minimised};
	std::vector<WindowEvent> Events=ReadWindowEvents();
	CHECK(TakePressed(Events)==std::vector<int>({SDL_SCANCODE_A,SDL_SCANCODE_1,SDL_SCANCODE_9,SDL_SCANCODE_0,
		SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_KP_ENTER,SDL_SCANCODE_RETURN}));
	CHECK(Events.size()==std::size(EXPECTED));
	for(size_t e=0;e<std::min(Events.size(),std::size(EXPECTED));e++)
	{
		CHECK(Events[e].Type==EXPECTED[e]);
		CHECK(Events[e].Text==(EXPECTED[e]==WindowEventType::Letters?"é日😀":""));
	}
	CHECK((Events.size()>1)&&(Events[1].Number==SDL_SCANCODE_A));
	CHECK((Events.size()>4)&&(Events[2].Number==1)&&(Events[4].Number==9));

	//What came too late for one match must not end the next one, also when the sound keeps SDL open
	CHECK(SDL_InitSubSystem(SDL_INIT_EVENTS));
	Push(SDL_EVENT_QUIT);
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	for(const WindowEvent& E: ReadWindowEvents())
	{
		CHECK(E.Type!=WindowEventType::Closed);
	}
	SDL_QuitSubSystem(SDL_INIT_EVENTS);
}

//A program that loaded for long: the keys were not for what comes now, the close button was
static void TestForgottenInput(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	Push(SDL_EVENT_KEY_DOWN,SDLK_A,SDL_SCANCODE_A);
	Push(SDL_EVENT_TEXT_INPUT);
	Push(SDL_EVENT_KEY_UP,SDLK_A,SDL_SCANCODE_A);
	Push(SDL_EVENT_MOUSE_BUTTON_DOWN);
	Push(SDL_EVENT_WINDOW_FOCUS_LOST);
	Push(SDL_EVENT_WINDOW_CLOSE_REQUESTED);
	ForgetInput();
	const std::vector<WindowEvent> Events=ReadWindowEvents();
	CHECK(Events.size()==2);
	CHECK((Events.size()==2)&&(Events[0].Type==WindowEventType::FocusLost)&&(Events[1].Type==WindowEventType::Closed));
}

//The menus and the matches share it
static void TestSameWindow(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	SDL_Window* const pBefore=GetWindow();
	int Sync=0;
	CHECK(SDL_GetRenderVSync(SDL_GetRenderer(pBefore),&Sync)&&(Sync==0));
	SDL_SetBooleanProperty(SDL_GetWindowProperties(pBefore),"same",true);
	SetWindowTitle("Wait");
	CHECK(OpenGameWindow("Bomber",ScreenMode::Full,Pace::OfScreen));
	CHECK(SDL_HasProperty(SDL_GetWindowProperties(GetWindow()),"same")&&IsFull());
	CHECK(std::string(SDL_GetWindowTitle(GetWindow()))=="Bomber");
	CHECK(SDL_GetRenderVSync(SDL_GetRenderer(GetWindow()),&Sync)&&(Sync==1));
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free)&&!IsFull());
	ReadWindowEvents();
	ShowPicture();
	CheckShown();
}

//Windows repeats a key that stays down. Only the letters repeat, and what erases them
static void TestRepeatedKeys(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	for(const SDL_Keycode Key: {SDLK_RETURN,SDLK_1,SDLK_A,SDLK_BACKSPACE})
	{
		SDL_Event E={};
		E.type=SDL_EVENT_KEY_DOWN;
		E.key.key=Key;
		E.key.scancode=SDL_GetScancodeFromKey(Key,NULL);
		E.key.repeat=true;
		CHECK(SDL_PushEvent(&E));
	}
	const std::vector<WindowEvent> Events=ReadWindowEvents();
	CHECK((Events.size()==1)&&(Events[0].Type==WindowEventType::EraseKey));
}

static void PushKey(SDL_Keycode Key,SDL_Keymod Held=SDL_KMOD_NONE,bool IsRepeat=false)
{
	SDL_Event E={};
	E.type=SDL_EVENT_KEY_DOWN;
	E.key.key=Key;
	E.key.mod=Held;
	E.key.repeat=IsRepeat;
	CHECK(SDL_PushEvent(&E));
}

static std::vector<WindowEvent> ReadOnly(WindowEventType Type)
{
	std::vector<WindowEvent> Found;
	for(const WindowEvent& E: ReadWindowEvents())
	{
		if(E.Type==Type)
		{
			Found.push_back(E);
		}
	}
	return Found;
}

static void TestMenuKeys(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	const struct {SDL_Keycode Code; SDL_Keymod Held; MenuKey Key;} KEYS[]={
		{SDLK_UP,SDL_KMOD_NONE,MenuKey::Up},{SDLK_DOWN,SDL_KMOD_NONE,MenuKey::Down},
		{SDLK_LEFT,SDL_KMOD_NONE,MenuKey::Left},{SDLK_RIGHT,SDL_KMOD_NONE,MenuKey::Right},
		{SDLK_PAGEUP,SDL_KMOD_NONE,MenuKey::PageUp},{SDLK_PAGEDOWN,SDL_KMOD_NONE,MenuKey::PageDown},
		{SDLK_HOME,SDL_KMOD_NONE,MenuKey::Home},{SDLK_END,SDL_KMOD_NONE,MenuKey::End},
		{SDLK_TAB,SDL_KMOD_NONE,MenuKey::Next},{SDLK_TAB,SDL_KMOD_LSHIFT,MenuKey::Previous},
		{SDLK_DELETE,SDL_KMOD_NONE,MenuKey::Delete},{SDLK_A,SDL_KMOD_RCTRL,MenuKey::MarkAll},
	};
	for(const bool IsRepeat: {false,true})
	{
		for(const auto& K: KEYS)
		{
			PushKey(K.Code,K.Held,IsRepeat);
			const std::vector<WindowEvent> Events=ReadOnly(WindowEventType::MenuKey);
			CHECK((Events.size()==1)&&(Events[0].Key==K.Key));
		}
	}
	PushKey(SDLK_A);
	PushKey(SDLK_A,SDL_KMOD_LCTRL|SDL_KMOD_RALT); //Alt Gr
	CHECK(ReadOnly(WindowEventType::MenuKey).empty());

	PushKey(SDLK_RETURN);
	PushKey(SDLK_RETURN,SDL_KMOD_LALT);
	const std::vector<WindowEvent> Enters=ReadOnly(WindowEventType::EnterKey);
	CHECK((Enters.size()==2)&&!Enters[0].IsAltDown&&Enters[1].IsAltDown);
}

static void TestPaste(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	CHECK(SDL_SetClipboardText("Élodie\n日"));
	PushKey(SDLK_V);
	PushKey(SDLK_V,SDL_KMOD_LCTRL|SDL_KMOD_RALT);
	PushKey(SDLK_V,SDL_KMOD_LCTRL,true);
	CHECK(ReadOnly(WindowEventType::Pasted).empty());
	PushKey(SDLK_V,SDL_KMOD_LCTRL);
	std::vector<WindowEvent> Events=ReadOnly(WindowEventType::Pasted);
	CHECK((Events.size()==1)&&(Events[0].Text=="Élodie\n日"));

	//Another program can put anything there. The last letter stays whole
	std::string Long="a";
	while(Long.size()<100000)
	{
		Long+="é";
	}
	CHECK(SDL_SetClipboardText(Long.c_str()));
	PushKey(SDLK_V,SDL_KMOD_RCTRL);
	Events=ReadOnly(WindowEventType::Pasted);
	CHECK((Events.size()==1)&&(Events[0].Text==Long.substr(0,MAX_PASTED-1)));
	CHECK(SDL_ClearClipboardData());
	PushKey(SDLK_V,SDL_KMOD_LCTRL);
	Events=ReadOnly(WindowEventType::Pasted);
	CHECK((Events.size()==1)&&Events[0].Text.empty());
}

static void PushButton(SDL_EventType Type,float X,float Y,Uint8 Button=SDL_BUTTON_LEFT)
{
	SDL_Event E={};
	E.type=Type;
	if(Type==SDL_EVENT_MOUSE_MOTION)
	{
		E.motion.windowID=SDL_GetWindowID(GetWindow());
		E.motion.x=X;
		E.motion.y=Y;
	}
	else
	{
		E.button.windowID=SDL_GetWindowID(GetWindow());
		E.button.button=Button;
		E.button.clicks=2;
		E.button.x=X;
		E.button.y=Y;
	}
	CHECK(SDL_PushEvent(&E));
}

//The mouse is where the player sees it in the picture
static void TestMousePlace(void)
{
	const struct {SDL_Point Size; float X,Y; int PictureX,PictureY;} PLACES[]={
		{{640,480},0,0,0,0},{{640,480},639,479,639,479},
		{{1280,960},1279,959,639,479},{{1280,960},101,51,50,25},
		{{1000,480},180,0,0,0},{{1000,480},179,10,-1,10},{{1000,480},820,10,640,10}, //Bands on the sides
		{{640,1000},5,260,5,0},{{640,1000},5,259,5,-1},{{640,1000},5,740,5,480}, //Above and below
		{{320,240},319,239,638,478},
	};
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	for(const auto& P: PLACES)
	{
		CHECK(SDL_SetWindowSize(GetWindow(),P.Size.x,P.Size.y));
		ReadWindowEvents();
		PushButton(SDL_EVENT_MOUSE_MOTION,P.X,P.Y);
		PushButton(SDL_EVENT_MOUSE_BUTTON_DOWN,P.X,P.Y,SDL_BUTTON_RIGHT);
		PushButton(SDL_EVENT_MOUSE_BUTTON_DOWN,P.X,P.Y);
		PushButton(SDL_EVENT_MOUSE_BUTTON_UP,P.X,P.Y);
		const std::vector<WindowEvent> Events=ReadWindowEvents();
		CHECK((Events.size()==3)&&(Events[0].Type==WindowEventType::MouseMoved)
			&&(Events[1].Type==WindowEventType::MousePressed)&&(Events[1].Number==2)&&(Events[2].Type==WindowEventType::MouseReleased));
		for(const WindowEvent& E: Events)
		{
			CHECK((E.X==P.PictureX)&&(E.Y==P.PictureY));
		}
	}

	SDL_Event Wheel={};
	Wheel.type=SDL_EVENT_MOUSE_WHEEL;
	Wheel.wheel.windowID=SDL_GetWindowID(GetWindow());
	Wheel.wheel.mouse_x=10;
	Wheel.wheel.mouse_y=20;
	CHECK(SDL_PushEvent(&Wheel)); //Less than a line
	CHECK(ReadWindowEvents().empty());
	Wheel.wheel.integer_y=-3;
	CHECK(SDL_PushEvent(&Wheel));
	const std::vector<WindowEvent> Events=ReadWindowEvents();
	CHECK((Events.size()==1)&&(Events[0].Type==WindowEventType::WheelTurned)&&(Events[0].Number==3)&&(Events[0].X==20)&&(Events[0].Y==40));
}

//Without waiting for more than a second in all
static void TestMouseHeld(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	PushButton(SDL_EVENT_MOUSE_BUTTON_DOWN,10,20);
	CHECK(ReadOnly(WindowEventType::MouseHeld).empty());
	PushButton(SDL_EVENT_MOUSE_MOTION,30,40);
	SDL_Delay(450);
	std::vector<WindowEvent> Events=ReadOnly(WindowEventType::MouseHeld);
	CHECK((Events.size()==1)&&(Events[0].X==30)&&(Events[0].Y==40));
	SDL_Delay(60);
	CHECK(ReadOnly(WindowEventType::MouseHeld).size()==1);
	SDL_Delay(60);
	PushButton(SDL_EVENT_MOUSE_BUTTON_UP,30,40);
	CHECK(ReadOnly(WindowEventType::MouseHeld).empty());

	PushButton(SDL_EVENT_MOUSE_BUTTON_DOWN,10,20);
	Push(SDL_EVENT_WINDOW_FOCUS_LOST); //The release goes to another program
	ReadWindowEvents();
	SDL_Delay(450);
	CHECK(ReadOnly(WindowEventType::MouseHeld).empty());
}

static void TestPointer(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Full,Pace::Free));
	SetPointer(Pointer::Shown);
	CHECK(SDL_CursorVisible());
	SetScreenMode(ScreenMode::Window);
	SetScreenMode(ScreenMode::Full);
	CHECK(SDL_CursorVisible());
	SetPointer(Pointer::HiddenInFullScreen);
	CHECK(!SDL_CursorVisible());
	SetScreenMode(ScreenMode::Window);
	CHECK(SDL_CursorVisible());
}

static void TestWait(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	ReadWindowEvents();
	const Uint64 Start=SDL_GetTicks();
	PushKey(SDLK_UP);
	WaitForEvents(60000);
	CHECK(SDL_GetTicks()-Start<30000);
	CHECK(ReadOnly(WindowEventType::MenuKey).size()==1); //It is still there
	WaitForEvents(10);
}

static void TestComesBack(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	SDL_MinimizeWindow(GetWindow());
	ShowPicture();
	SDL_RestoreWindow(GetWindow());
	ShowPicture();
	CheckShown();

	//Windows asks for it while the player drags the window
	SDL_SetRenderDrawColor(SDL_GetRenderer(GetWindow()),0,255,0,255);
	SDL_RenderClear(SDL_GetRenderer(GetWindow()));
	SDL_SetRenderDrawColor(SDL_GetRenderer(GetWindow()),0,0,0,255);
	Push(SDL_EVENT_WINDOW_EXPOSED);
	CheckShown();

	//The graphics card lost everything: only a new renderer has a good texture
	const char* const OLD="old";
	for(const SDL_EventType Type: {SDL_EVENT_RENDER_DEVICE_LOST,SDL_EVENT_RENDER_DEVICE_RESET})
	{
		CHECK(SDL_SetBooleanProperty(SDL_GetRendererProperties(SDL_GetRenderer(GetWindow())),OLD,true));
		Push(Type);
		ReadWindowEvents();
		CHECK(!SDL_HasProperty(SDL_GetRendererProperties(SDL_GetRenderer(GetWindow())),OLD));
		ShowPicture();
		CheckShown();
	}
}

static void TestTitle(void)
{
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	CHECK(std::string(SDL_GetWindowTitle(GetWindow()))=="Bomber");
	SetWindowTitle("Démonstration");
	CHECK(std::string(SDL_GetWindowTitle(GetWindow()))=="Démonstration");
}

//As in a dedicated server
static void TestNoWindow(void)
{
	ShowPicture();
	SetScreenMode(ScreenMode::Full);
	SetWindowTitle("Bomber");
	SetPointer(Pointer::Shown);
	WaitForEvents(60000);
	CHECK(ReadWindowEvents().empty()&&(GetWindowHandle()==NULL)&&!IsEnterDown());
	CHECK(!SDL_WasInit(SDL_INIT_VIDEO));
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free)&&IsWindowOpen());
	CloseGameWindow();
	CHECK(!IsWindowOpen());

	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"missing");
	CHECK(!OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER,"missing");
	CHECK(!OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	CHECK(!SDL_WasInit(SDL_INIT_VIDEO)&&(GetWindowHandle()==NULL));
}

#ifdef _WIN32
static bool IsOnScreen(HWND hWindow,int X,int Y,uint32_t Color)
{
	for(int Try=0;Try<50;Try++)
	{
		ReadWindowEvents();
		ShowPicture();
		const HDC hScreen=GetDC(NULL);
		POINT Place={X,Y};
		ClientToScreen(hWindow,&Place);
		const COLORREF Seen=GetPixel(hScreen,Place.x,Place.y);
		ReleaseDC(NULL,hScreen);
		if(Seen==Color)
		{
			return true;
		}
		Sleep(100);
	}
	return false;
}

//As the player has it: with the graphics card if SDL finds one
static void TestRealWindow(void)
{
	SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
	SDL_ResetHint(SDL_HINT_RENDER_DRIVER);
	for(const Pace Speed: {Pace::Free,Pace::OfScreen})
	{
		CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Speed));
		const HWND hWindow=(HWND)GetWindowHandle();
		CHECK(IsWindow(hWindow));
		SDL_SetWindowSize(GetWindow(),400,200);
		SDL_SetWindowPosition(GetWindow(),50,50);
		SDL_SyncWindow(GetWindow());
		CHECK(IsOnScreen(hWindow,150,100,LEFT_COLOR)&&IsOnScreen(hWindow,250,100,RIGHT_COLOR));
		CHECK(IsOnScreen(hWindow,20,100,BLACK)&&IsOnScreen(hWindow,380,100,BLACK));
		SetScreenMode(ScreenMode::Full);
		SDL_SyncWindow(GetWindow());
		RECT Inside;
		GetClientRect(hWindow,&Inside);
		CHECK((Inside.right==GetSystemMetrics(SM_CXSCREEN))&&(Inside.bottom==GetSystemMetrics(SM_CYSCREEN)));
		CHECK(IsOnScreen(hWindow,Inside.right/4,Inside.bottom/2,LEFT_COLOR));
		CloseGameWindow();
		CHECK(!IsWindow(hWindow));
	}
}
#endif

#ifdef _WIN32
static void PressReal(uint8_t Scan,bool IsPressed)
{
	const DWORD Extended=(Scan&0x80)!=0?KEYEVENTF_EXTENDEDKEY:0;
	const UINT Virtual=MapVirtualKey((Scan&0x7f)|(Extended!=0?0xe000:0),MAPVK_VSC_TO_VK_EX);
	keybd_event(Virtual,Scan&0x7f,Extended|(IsPressed?0:KEYEVENTF_KEYUP),0);
}

//As Windows does it: a left Ctrl at the same time, which is how SDL knows that it is not a real one
static void PressRealAltGr(DWORD Flags)
{
	const DWORD Now=GetTickCount();
	INPUT Keys[2]={};
	for(INPUT& Key: Keys)
	{
		Key.type=INPUT_KEYBOARD;
		Key.ki.dwFlags=Flags;
		Key.ki.time=Now;
	}
	Keys[0].ki.wVk=VK_LCONTROL;
	Keys[0].ki.wScan=0x1d;
	Keys[1].ki.wVk=VK_RMENU;
	Keys[1].ki.wScan=0x38;
	Keys[1].ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
	CHECK(SendInput(2,Keys,sizeof(INPUT))==2);
}

static void CALLBACK ReleaseThenClose(HWND,UINT,UINT_PTR,DWORD)
{
	const uint8_t Escape=ScanOfPlace(PLACE_ESCAPE);
	if((GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0)
	{
		PressReal(Escape,false);
		return;
	}
	const HWND hBox=GetLastActivePopup((HWND)GetWindowHandle());
	if(hBox!=(HWND)GetWindowHandle())
	{
		SendMessage(hBox,WM_COMMAND,IDOK,0);
	}
}

//With real keys: all that the four players have at first, held together
static void TestRealKeys(void)
{
	SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	SDL_RaiseWindow(GetWindow());
	SDL_SyncWindow(GetWindow());
	ReadWindowEvents();
	std::vector<int> Places;
	for(const char* szName: {"E","D","S","F","Left Ctrl","Left Shift","Left Alt","I","K","J","L","Space","B","N",
		"Keypad 8","Keypad 5","Keypad 4","Keypad 6","Keypad 0","Keypad 7","Keypad +","Up","Down","Left","Right","End","Delete","Home",
		"Return","Tab"})
	{
		Places.push_back(FindKey(szName));
		PressReal(ScanOfPlace(Places.back()),true);
	}
	std::vector<WindowEvent> Events;
	const auto Wait=[&](void)
	{
		Events.clear();
		for(int Try=0;Try<20;Try++)
		{
			const std::vector<WindowEvent> New=ReadWindowEvents();
			Events.insert(Events.end(),New.begin(),New.end());
			Sleep(10);
		}
	};
	Wait();
	CHECK(TakePressed(Events)==Places);
	for(const WindowEvent& E: Events)
	{
		CHECK(E.Type!=WindowEventType::KeyReleased);
	}
	CHECK(IsEnterDown());

	for(const int Place: Places)
	{
		PressReal(ScanOfPlace(Place),false);
	}
	Wait();
	std::vector<int> Released;
	for(const WindowEvent& E: Events)
	{
		if(E.Type==WindowEventType::KeyReleased)
		{
			Released.push_back(E.Number);
		}
	}
	CHECK(Released==Places);
	CHECK(!IsEnterDown());

	//The key that chose a match in the menu is released during the match
	const uint8_t Enter=ScanOfPlace(PLACE_RETURN);
	PressReal(Enter,true);
	Wait();
	CHECK(OpenGameWindow("Bomber",ScreenMode::Window,Pace::Free));
	PressReal(Enter,false);
	Wait();
	CHECK(Events.empty());
	PressReal(Enter,true);
	PressReal(Enter,false);
	Wait();
	CHECK((TakePressed(Events)==std::vector<int>({PLACE_RETURN}))&&(Events.size()==2)&&(Events[1].Type==WindowEventType::KeyReleased));

	//Windows adds a left Ctrl before AltGr: a player who chooses this key must not get it
	PressRealAltGr(0);
	Wait();
	CHECK(TakePressed(Events)==std::vector<int>({FindKey("Right Alt")}));
	PressRealAltGr(KEYEVENTF_KEYUP);
	Wait();

	//A message box gets the release of the key that opened it: the next press counts all the same
	const uint8_t Escape=ScanOfPlace(PLACE_ESCAPE);
	PressReal(Escape,true);
	Wait();
	const UINT_PTR idTimer=SetTimer(NULL,0,300,ReleaseThenClose);
	MessageBoxW((HWND)GetWindowHandle(),L"text",L"title",MB_OK);
	KillTimer(NULL,idTimer);
	Wait();
	PressReal(Escape,true);
	Wait();
	CHECK(TakePressed(Events)==std::vector<int>({PLACE_ESCAPE}));
	PressReal(Escape,false);
	Wait();

	//With the wrong numbers that Wine gives them
	keybd_event(VK_PAUSE,0x1d,0,0);
	keybd_event(VK_NUMLOCK,0x45,0,0);
	keybd_event(VK_APPS,0x5f,0,0);
	Wait();
	CHECK(TakePressed(Events)==std::vector<int>({PLACE_PAUSE,PLACE_NUMLOCK,PLACE_MENU}));
	keybd_event(VK_PAUSE,0x1d,KEYEVENTF_KEYUP,0);
	keybd_event(VK_NUMLOCK,0x45,KEYEVENTF_KEYUP,0);
	keybd_event(VK_APPS,0x5f,KEYEVENTF_KEYUP,0);
	keybd_event(VK_NUMLOCK,0x45,0,0); //As it was before
	keybd_event(VK_NUMLOCK,0x45,KEYEVENTF_KEYUP,0);
	Wait();
	CHECK((Events.size()==5)&&(Events[0].Number==PLACE_PAUSE)&&(Events[1].Number==PLACE_NUMLOCK)&&(Events[2].Number==PLACE_MENU));
}
#endif

//Windows stops the program in the middle of ReadWindowEvents, and SDL then asks for new pictures
static void TestHeldWindow(void)
{
	CHECK(OpenGameWindow("t",ScreenMode::Window,Pace::Free));
	int NumSteps=0;
	SDL_Event E={};
	E.type=SDL_EVENT_WINDOW_EXPOSED;
	SetHeldStep([&](void)
	{
		NumSteps++;
		SDL_PushEvent(&E); //Not again inside
		ShowPicture();
	});
	SDL_PushEvent(&E);
	SDL_PushEvent(&E);
	CHECK(NumSteps==2);
	SetHeldStep({});
	SDL_PushEvent(&E);
	CHECK(NumSteps==2);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestAllSizes);
	RUN(TestSamePixels);
	RUN(TestFullScreen);
	RUN(TestEvents);
	RUN(TestForgottenInput);
	RUN(TestSameWindow);
	RUN(TestRepeatedKeys);
	RUN(TestMenuKeys);
	RUN(TestPaste);
	RUN(TestMousePlace);
	RUN(TestMouseHeld);
	RUN(TestPointer);
	RUN(TestWait);
	RUN(TestComesBack);
	RUN(TestTitle);
	RUN(TestHeldWindow);
	RUN(TestNoWindow);
#ifdef _WIN32
	RUN(TestRealWindow);
	RUN(TestRealKeys);
#endif

	CloseGameWindow();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
