#ifndef _PLATFORM_WINDOW_H_
#define _PLATFORM_WINDOW_H_
#include <cstddef>
#include <cstdint>
#include <functional>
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
	KeyPressed, //Not again while it stays down
	KeyReleased,
	NumberKey, //1 to 9 of the row above the letters. Its letter, if any, comes next
	Letters, //Typed, in UTF-8
	EraseKey,
	EnterKey,
	FocusLost, //Another program is in front
	Minimised,

	//For the menus
	MenuKey, //Of WindowEvent::Key. Again while it stays down
	Pasted, //In UTF-8. At most MAX_PASTED bytes
	MouseMoved,
	MousePressed, //The left button. Number: 2 for a double click
	MouseHeld, //Again and again while it stays down
	MouseReleased,
	WheelTurned //Number: lines, down is positive
};

enum class MenuKey
{
	None,
	Up,
	Down,
	Left,
	Right,
	PageUp,
	PageDown,
	Home,
	End,
	Next, //Tab
	Previous, //Shift+Tab
	Delete, //What comes after the cursor
	MarkAll
};

const size_t MAX_PASTED=4096;

struct WindowEvent
{
	WindowEventType Type;
	std::string Text; //Of Letters
	int Number=0; //Of NumberKey. Of KeyPressed and KeyReleased: the place, see core/keyboard.h
	int X=0,Y=0; //Of the mouse, in the picture. In the black bands: outside of it
	MenuKey Key=MenuKey::None;
	bool IsAltDown=false; //Of EnterKey
};

enum class Pointer
{
	Shown,
	HiddenInFullScreen //At first
};

//False if it can not show pictures. A window that is open stays, with the new mode and pace. What the
//player did before is forgotten, and so are the keys that he still holds: they tell nothing when he releases them
bool OpenGameWindow(const std::string& Title,ScreenMode Mode,Pace Speed);
void CloseGameWindow(void);
bool IsWindowOpen(void);
//A box of the system, for what the window can not show. It waits for the player. Needs nothing to be open
void ShowMessageBox(const std::string& Title,const std::string& Text);

void SetScreenMode(ScreenMode Mode);
void SetPointer(Pointer New);
void SetWindowTitle(const std::string& Title);
void ShowPicture(void);
//Windows stops the program while the player holds the title bar or an edge of the window. This goes on
//then, and may draw but not read events. Empty: only the picture stays
void SetHeldStep(std::function<void(void)> Step);
std::vector<WindowEvent> ReadWindowEvents(void); //Since the last call. Call it in each frame
void WaitForEvents(int MaxMs); //Until there is one to read
std::string KeyOfLayout(uint8_t Place); //What the key of this place writes on the keyboard of the player. It can be empty
void ForgetInput(void); //As OpenGameWindow does, but the close button and the focus still count. After the program was busy
bool IsEnterDown(void); //While the game waits and reads no events

//HWND, for the dialogs. NULL without a window, or on another system than Windows
void* GetWindowHandle(void);
#endif
