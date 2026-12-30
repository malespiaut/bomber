#ifndef _PLATFORM_WINDOW_H_
#define _PLATFORM_WINDOW_H_

enum class ScreenMode
{
	Window,
	Full
};

enum class Pace
{
	Free,
	OfScreen //Waits until the screen has shown the last picture
};

//Window: its handle. False if it can not show the picture
bool OpenGameWindow(void* Window,ScreenMode Mode);
void CloseGameWindow(void);
void ShowPicture(Pace Speed); //Of platform/drawing.h
#endif
