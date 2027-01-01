#include "ui/keytext.h"
#include <cstdio>
#include "core/keyboard.h"
#include "lstrings.h"
#include "platform/window.h"

std::string KeyText(uint8_t Place)
{
	const struct {const char* Name; const char* szText;} NAMED[]={ //Name: of core/keyboard.h
		{"Return",LSZ_KEY_RETURN},
		{"Escape",LSZ_KEY_ESCAPE},
		{"Backspace",LSZ_KEY_BACKSPACE},
		{"Tab",LSZ_KEY_TAB},
		{"Space",LSZ_KEY_SPACE},
		{"CapsLock",LSZ_KEY_CAPSLOCK},
		{"PrintScreen",LSZ_KEY_PRINT},
		{"ScrollLock",LSZ_KEY_SCROLLLOCK},
		{"Pause",LSZ_KEY_PAUSE},
		{"Insert",LSZ_KEY_INSERT},
		{"Home",LSZ_KEY_HOME},
		{"PageUp",LSZ_KEY_PAGEUP},
		{"Delete",LSZ_KEY_DELETE},
		{"End",LSZ_KEY_END},
		{"PageDown",LSZ_KEY_PAGEDOWN},
		{"Up",LSZ_KEY_UP},
		{"Down",LSZ_KEY_DOWN},
		{"Left",LSZ_KEY_LEFT},
		{"Right",LSZ_KEY_RIGHT},
		{"Numlock",LSZ_KEY_NUMLOCK},
		{"Keypad Enter",LSZ_KEY_PADENTER},
		{"Application",LSZ_KEY_MENU},
		{"Left Ctrl",LSZ_KEY_LEFTCTRL},
		{"Left Shift",LSZ_KEY_LEFTSHIFT},
		{"Left Alt",LSZ_KEY_LEFTALT},
		{"Left GUI",LSZ_KEY_LEFTGUI},
		{"Right Ctrl",LSZ_KEY_RIGHTCTRL},
		{"Right Shift",LSZ_KEY_RIGHTSHIFT},
		{"Right Alt",LSZ_KEY_RIGHTALT},
		{"Right GUI",LSZ_KEY_RIGHTGUI},
	};
	const std::string Name=KeyName(Place),KEYPAD="Keypad ";
	for(const auto& N: NAMED)
	{
		if(Name==N.Name)
		{
			return N.szText;
		}
	}
	if(Name.compare(0,KEYPAD.size(),KEYPAD)==0)
	{
		char szText[32];
		snprintf(szText,sizeof(szText),LSZ_KEY_PADs,Name.c_str()+KEYPAD.size());
		return szText;
	}
	const std::string Written=KeyOfLayout(Place);
	return Written.empty()?Name:Written;
}
