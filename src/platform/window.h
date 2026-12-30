#ifndef _PLATFORM_WINDOW_H_
#define _PLATFORM_WINDOW_H_
#include <string>
#include <vector>

//The window of the game. It shows the picture of platform/drawing.h as large as it can, with
//black bands around it. A dedicated server opens none: then the functions below do nothing
enum class ScreenMode
{
	Window,
	Full
};

enum class Pace
{
	Free,
	OfScreen //One picture each time the screen shows a new one, where it is possible
};

enum class WindowEventType
{
	Closed, //The player wants to leave
	KeyReleased,
	NumberKey, //1 to 9 of the row above the letters. Its letter, if any, comes next
	Letters, //Typed, in UTF-8
	EraseKey,
	EnterKey,
	FocusLost, //Another program is in front
	Minimised
};

struct WindowEvent
{
	WindowEventType Type;
	std::string Text; //Of Letters
	int Number=0; //Of NumberKey
};

bool OpenGameWindow(const std::string& Title,ScreenMode Mode,Pace Speed); //False if it can not show pictures
void CloseGameWindow(void);

void SetScreenMode(ScreenMode Mode);
void SetWindowTitle(const std::string& Title);
void ShowPicture(void);
std::vector<WindowEvent> ReadWindowEvents(void); //Since the last call. Call it in each frame

//HWND, for the dialogs and DirectInput. NULL without a window, or on another system than Windows
void* GetWindowHandle(void);
#endif
