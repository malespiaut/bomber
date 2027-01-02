#ifndef _UI_MENU_H_
#define _UI_MENU_H_
#include <functional>
#include <list>
#include <string>
#include <vector>
#include "platform/window.h"
#include "ui/control.h"
#include "ui/typedtext.h"

struct Screen
{
	std::string Title;
	std::vector<Control> Controls; //In the order of the keyboard
	std::function<void(void)> Changed; //After each new value: brings all of them back into their limits. It opens and closes no screen
	std::function<void(void)> Draw; //What is on the board beside the controls
	std::function<void(int)> TakeKey; //Gets the place of the next key that goes down and up again. Escape closes the screen, no key does anything else
	std::function<void(void)> Unused; //When the player did nothing for UNUSED_MS
};

const int UNUSED_MS=60000;

//The screens of the menus, one over the other: only the last one is seen.
//Escape closes it, the close button of the window closes them all
class Menu
{
public:
	std::function<void(void)> SwitchScreenMode; //With Alt+Enter

	void Open(struct Screen New); //Selects its first control
	void Close(void);

	//Handles what the player did, then draws. Ms: since the last step. False when no screen is left
	bool Step(const std::vector<WindowEvent>& Events,int Ms=0);
	bool IsWindowClosed(void) const; //The player leaves the program, not only the menus

private:
	struct OpenScreen
	{
		struct Screen Data;
		int Selected; //-1 if there is nothing to select
		struct TypedText Typed; //In the selected field
		bool IsBarHeld; //The mouse went down in the bar of a list
		bool IsControlHeld; //In the selected control
		int TakenKey; //Still down, for TakeKey
	};
	bool HasClosedWindow=false;
	int QuietMs=0; //Since the player did something
	bool IsSpaceUsed=false; //By a control, until the key goes up: its letters are not for a field
	std::list<OpenScreen> Screens; //A list: a control stays in its place while it opens another one

	struct Control* Selected(void);
	void Select(int Index);
	void SelectNext(int Step);
	void Leave(void);
	void SetNumber(struct Control& C,int Number);
	void AddTo(struct Control& C,int Steps);
	void ReadValue(void);
	void CallChanged(void);
	void Type(std::function<void(struct TypedText&)> Edit);
	void Insert(const std::string& Text);
	void Act(struct Control& C);
	void UseEnter(void);
	void UseSpace(void);
	void UseKey(MenuKey Key);
	void PressLine(struct Control& C,const WindowEvent& E);
	void PressMouse(const WindowEvent& E);
	void HoldMouse(const WindowEvent& E);
	void TurnWheel(const WindowEvent& E);
	void WaitForKey(const WindowEvent& E);
	void Handle(const WindowEvent& E);
	void CountQuiet(int Ms);
	void Draw(void);
};

//At the bottom of a screen that changes something: OK, Cancel and the default values. OK keeps the
//values and closes the screen, Cancel only closes it, as Escape does
const int NUM_ANSWERS=3;
struct Slot AnswerSlot(int Number); //Where they are, for a screen with others: from 0 on the left
void AddAnswers(struct Screen& S,Menu& M,std::function<void(void)> Keep,std::function<void(void)> Reset);

//In the window, until no screen is left. False if the player closed the window. Meanwhile: many times a second
bool RunMenu(Menu& M,const std::function<void(void)>& Meanwhile={});
#endif
