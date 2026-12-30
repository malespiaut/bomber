#include <windows.h>
#include "platform/drawing.h"
#include "platform/window.h"
#include "check.h"
#include "fakeddraw.h"

extern IDirectDraw7* pDirectDraw;

static const uint32_t RED=RGB(200,20,10);
static const uint32_t DARK=RGB(1,2,3);

static void Setup(void)
{
	CloseGameWindow();
	CHECK(OpenDrawing());
}

class NoScreen: public FakeDDraw
{
	STDMETHODIMP SetDisplayMode(DWORD,DWORD,DWORD,DWORD,DWORD) {return DDERR_UNSUPPORTEDMODE;}
};

static void TestNoFullScreen(void)
{
	static NoScreen Refuses;
	CloseGameWindow();
	pDirectDraw=&Refuses;
	CHECK(!OpenGameWindow(NULL,ScreenMode::Full));
	CHECK(pDirectDraw==NULL);
}

static FakeDDraw Fake;

//Windows takes the size of the screen back when another program comes to the front
static void TestFullScreenAgain(void)
{
	const HWND hGame=CreateWindow("STATIC","",WS_POPUP|WS_VISIBLE,0,0,100,100,NULL,NULL,NULL,NULL);
	const HWND hOther=CreateWindow("STATIC","",WS_POPUP|WS_VISIBLE,0,0,100,100,NULL,NULL,NULL,NULL);
	SetForegroundWindow(hGame);
	pDirectDraw=&Fake;
	CHECK(OpenGameWindow(hGame,ScreenMode::Full));
	Fake.NbFullScreens=0;
	ShowPicture(Pace::Free);
	SetForegroundWindow(hOther);
	ShowPicture(Pace::Free);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==0);
	SetForegroundWindow(hGame);
	ShowPicture(Pace::Free);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==1);

	//A window leaves the screen as it is
	CloseGameWindow();
	pDirectDraw=&Fake;
	CHECK(OpenGameWindow(hGame,ScreenMode::Window));
	SetForegroundWindow(hOther);
	ShowPicture(Pace::Free);
	SetForegroundWindow(hGame);
	ShowPicture(Pace::Free);
	CHECK(Fake.NbFullScreens==1);
	CloseGameWindow();
	DestroyWindow(hOther);
	DestroyWindow(hGame);
}

//The real DirectDraw. The picture must fill the window, wherever it is
static void TestRealWindow(void)
{
	CloseGameWindow();
	const HWND hWindow=CreateWindow("STATIC","",WS_POPUP,1,2,100,100,NULL,NULL,NULL,NULL);
	CHECK(OpenGameWindow(hWindow,ScreenMode::Window));
	//The screen of the tests is as small as the picture: nothing may be outside
	SetWindowPos(hWindow,NULL,0,0,0,0,SWP_NOSIZE|SWP_NOZORDER);
	RECT Inside;
	GetClientRect(hWindow,&Inside);
	CHECK((Inside.right==PICTURE_WIDTH)&&(Inside.bottom==PICTURE_HEIGHT));

	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,RED);
	FillArea(608,448,32,32,DARK);
	ShowPicture(Pace::Free);
	const HDC hDC=GetDC(hWindow);
	CHECK((GetPixel(hDC,0,0)==RED)&&(GetPixel(hDC,607,479)==RED));
	CHECK((GetPixel(hDC,608,448)==DARK)&&(GetPixel(hDC,639,479)==DARK));
	ReleaseDC(hWindow,hDC);
	ShowPicture(Pace::OfScreen);
	CloseGameWindow();
	DestroyWindow(hWindow);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	CoInitialize(NULL);

	RUN(TestNoFullScreen);
	RUN(TestFullScreenAgain);
	RUN(TestRealWindow);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
