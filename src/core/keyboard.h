#ifndef _CORE_KEYBOARD_H_
#define _CORE_KEYBOARD_H_
#include <cstdint>
#include <string>

//A key is known by its place: W is the key above S, also where it writes Z. The numbers are those
//that SDL calls scancodes. 0 is no key
const uint8_t PLACE_1=30;
const uint8_t PLACE_4=33;
const uint8_t PLACE_RETURN=40;
const uint8_t PLACE_ESCAPE=41;
const uint8_t PLACE_TAB=43;
const uint8_t PLACE_SPACE=44;
const uint8_t PLACE_F1=58;
const uint8_t PLACE_F8=65;
const uint8_t PLACE_F12=69;
const uint8_t PLACE_PAUSE=72;
const uint8_t PLACE_NUMLOCK=83;
const uint8_t PLACE_MENU=101; //Between the right Alt and Ctrl
const uint8_t PLACE_LEFT_ALT=226;

//As on a keyboard of the USA. For the settings file: the names must not change
const char* KeyName(uint8_t Place); //Empty for a key that the game does not know
bool IsGameKey(uint8_t Place); //It does something else during a match
uint8_t FindKey(const std::string& Name); //Capitals do not matter. 0 if there is none

//The numbers in the messages of Windows. 0x80 is added for the "extended" keys
uint8_t PlaceOfScan(uint8_t Scan); //0 if the game does not know the key
uint8_t ScanOfPlace(uint8_t Place);
//Of a message like WM_KEYDOWN: its wParam and lParam
uint8_t PlaceOfMessage(uint32_t Virtual,uint32_t Details);
uint8_t PlaceOfDirectInput(uint8_t Number); //As older settings files have them

class HeldKeys
{
public:
	void Press(int Place);
	void Release(int Place);
	void ReleaseAll(void); //A key that is still down does nothing until it is pressed again
	void NextStep(void); //A key counts for one step at least, however short it was down
	bool IsHeld(uint8_t Place) const;

private:
	bool IsDown[256]={};
	bool WasPressed[256]={}; //In this step
};
#endif
