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
};

//The screens of the menus, one over the other: only the last one is seen.
//Escape closes it, the close button of the window closes them all
class Menu
{
public:
	void Open(struct Screen New); //Selects its first control
	void Close(void);

	//Handles what the player did, then draws. False when no screen is left
	bool Step(const std::vector<WindowEvent>& Events);

private:
	struct OpenScreen
	{
		struct Screen Data;
		int Selected; //-1 if there is nothing to select
		struct TypedText Typed; //In the selected field
		bool IsBarHeld; //The mouse went down in the bar of a list
		bool IsControlHeld; //In the selected control
	};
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
	void Handle(const WindowEvent& E);
	void Draw(void);
};

void RunMenu(Menu& M); //In the window, until no screen is left
#endif
