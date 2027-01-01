#include "core/keyboard.h"
#include <algorithm>
#include <iterator>

struct Key
{
	uint8_t Place;
	uint8_t Scan;
	const char* Name; //As in SDL
};

static const Key KEYS[]={
	{0,0,""}, //No key
	{4,0x1e,"A"},{5,0x30,"B"},{6,0x2e,"C"},{7,0x20,"D"},{8,0x12,"E"},{9,0x21,"F"},{10,0x22,"G"},{11,0x23,"H"},
	{12,0x17,"I"},{13,0x24,"J"},{14,0x25,"K"},{15,0x26,"L"},{16,0x32,"M"},{17,0x31,"N"},{18,0x18,"O"},
	{19,0x19,"P"},{20,0x10,"Q"},{21,0x13,"R"},{22,0x1f,"S"},{23,0x14,"T"},{24,0x16,"U"},{25,0x2f,"V"},
	{26,0x11,"W"},{27,0x2d,"X"},{28,0x15,"Y"},{29,0x2c,"Z"},{30,0x02,"1"},{31,0x03,"2"},{32,0x04,"3"},
	{33,0x05,"4"},{34,0x06,"5"},{35,0x07,"6"},{36,0x08,"7"},{37,0x09,"8"},{38,0x0a,"9"},{39,0x0b,"0"},
	{40,0x1c,"Return"},{41,0x01,"Escape"},{42,0x0e,"Backspace"},{43,0x0f,"Tab"},{44,0x39,"Space"},{45,0x0c,"-"},
	{46,0x0d,"="},{47,0x1a,"["},{48,0x1b,"]"},{49,0x2b,"\\"},{51,0x27,";"},{52,0x28,"'"},{53,0x29,"`"},
	{54,0x33,","},{55,0x34,"."},{56,0x35,"/"},{57,0x3a,"CapsLock"},{58,0x3b,"F1"},{59,0x3c,"F2"},{60,0x3d,"F3"},
	{61,0x3e,"F4"},{62,0x3f,"F5"},{63,0x40,"F6"},{64,0x41,"F7"},{65,0x42,"F8"},{66,0x43,"F9"},{67,0x44,"F10"},
	{68,0x57,"F11"},{69,0x58,"F12"},{70,0xb7,"PrintScreen"},{71,0x46,"ScrollLock"},{72,0x45,"Pause"},
	{73,0xd2,"Insert"},{74,0xc7,"Home"},{75,0xc9,"PageUp"},{76,0xd3,"Delete"},{77,0xcf,"End"},{78,0xd1,"PageDown"},
	{79,0xcd,"Right"},{80,0xcb,"Left"},{81,0xd0,"Down"},{82,0xc8,"Up"},{83,0xc5,"Numlock"},{84,0xb5,"Keypad /"},
	{85,0x37,"Keypad *"},{86,0x4a,"Keypad -"},{87,0x4e,"Keypad +"},{88,0x9c,"Keypad Enter"},{89,0x4f,"Keypad 1"},
	{90,0x50,"Keypad 2"},{91,0x51,"Keypad 3"},{92,0x4b,"Keypad 4"},{93,0x4c,"Keypad 5"},{94,0x4d,"Keypad 6"},
	{95,0x47,"Keypad 7"},{96,0x48,"Keypad 8"},{97,0x49,"Keypad 9"},{98,0x52,"Keypad 0"},{99,0x53,"Keypad ."},
	{100,0x56,"NonUSBackslash"},{101,0xdd,"Application"},{103,0x59,"Keypad ="},{104,0x64,"F13"},{105,0x65,"F14"},
	{106,0x66,"F15"},{107,0x67,"F16"},{108,0x68,"F17"},{109,0x69,"F18"},{110,0x6a,"F19"},{111,0x6b,"F20"},
	{112,0x6c,"F21"},{113,0x6d,"F22"},{114,0x6e,"F23"},{115,0x76,"F24"},{133,0x7e,"Keypad ,"},
	{135,0x73,"International 1"},{136,0x70,"International 2"},{137,0x7d,"International 3"},
	{138,0x79,"International 4"},{139,0x7b,"International 5"},{140,0x5c,"International 6"},{144,0x72,"Language 1"},
	{145,0x71,"Language 2"},{146,0x78,"Language 3"},{147,0x77,"Language 4"},{224,0x1d,"Left Ctrl"},
	{225,0x2a,"Left Shift"},{226,0x38,"Left Alt"},{227,0xdb,"Left GUI"},{228,0x9d,"Right Ctrl"},
	{229,0x36,"Right Shift"},{230,0xb8,"Right Alt"},{231,0xdc,"Right GUI"},
};

static const Key& AtPlace(uint8_t Place)
{
	const auto pFound=std::find_if(std::begin(KEYS),std::end(KEYS),[=](const Key& K){return K.Place==Place;});
	return pFound!=std::end(KEYS)?*pFound:KEYS[0];
}

const char* KeyName(uint8_t Place)
{
	return AtPlace(Place).Name;
}

bool IsGameKey(uint8_t Place)
{
	switch(Place)
	{
	case PLACE_ESCAPE:
	case PLACE_TAB:
	case PLACE_F12:
	case PLACE_PAUSE:
	case PLACE_MENU:
		return true;
	default:
		return ((Place>=PLACE_1)&&(Place<=PLACE_4))||((Place>=PLACE_F1)&&(Place<=PLACE_F8));
	}
}

uint8_t ScanOfPlace(uint8_t Place)
{
	return AtPlace(Place).Scan;
}

uint8_t PlaceOfScan(uint8_t Scan)
{
	const auto pFound=std::find_if(std::begin(KEYS),std::end(KEYS),[=](const Key& K){return K.Scan==Scan;});
	return pFound!=std::end(KEYS)?pFound->Place:0;
}

static char ToCapital(char Letter)
{
	return (Letter>='a')&&(Letter<='z')?Letter-'a'+'A':Letter;
}

static bool IsSameName(const std::string& A,const std::string& B)
{
	return std::equal(A.begin(),A.end(),B.begin(),B.end(),[](char a,char b){return ToCapital(a)==ToCapital(b);});
}

uint8_t FindKey(const std::string& Name)
{
	const auto pFound=std::find_if(std::begin(KEYS),std::end(KEYS),[&](const Key& K){return IsSameName(K.Name,Name);});
	return pFound!=std::end(KEYS)?pFound->Place:0;
}

uint8_t PlaceOfMessage(uint32_t Virtual,uint32_t Details)
{
	//Wine gives them the scan numbers of other keys: Pause would be the left Ctrl
	const uint32_t VIRTUAL_PAUSE=0x13,VIRTUAL_MENU=0x5d,VIRTUAL_NUMLOCK=0x90;
	switch(Virtual)
	{
	case VIRTUAL_PAUSE:
		return PLACE_PAUSE;
	case VIRTUAL_MENU:
		return PLACE_MENU;
	case VIRTUAL_NUMLOCK:
		return PLACE_NUMLOCK;
	}
	const bool IsExtended=(Details>>24&1)!=0;
	return PlaceOfScan((Details>>16&0x7f)|(IsExtended?0x80:0));
}

uint8_t PlaceOfDirectInput(uint8_t Number)
{
	//It has these two the other way round
	const uint8_t PAUSE_SCAN=0x45,NUMLOCK_SCAN=0xc5;
	if(Number==PAUSE_SCAN)
	{
		return PlaceOfScan(NUMLOCK_SCAN);
	}
	return PlaceOfScan(Number==NUMLOCK_SCAN?PAUSE_SCAN:Number);
}

void HeldKeys::Press(int Place)
{
	if((Place>0)&&(Place<(int)std::size(IsDown)))
	{
		IsDown[Place]=WasPressed[Place]=true;
	}
}

void HeldKeys::Release(int Place)
{
	if((Place>0)&&(Place<(int)std::size(IsDown)))
	{
		IsDown[Place]=false;
	}
}

void HeldKeys::ReleaseAll(void)
{
	*this=HeldKeys();
}

void HeldKeys::NextStep(void)
{
	std::fill(std::begin(WasPressed),std::end(WasPressed),false);
}

bool HeldKeys::IsHeld(uint8_t Place) const
{
	return IsDown[Place]||WasPressed[Place];
}
