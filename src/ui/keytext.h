#ifndef _UI_KEYTEXT_H_
#define _UI_KEYTEXT_H_
#include <cstdint>
#include <string>

//The name of a key for the player: as his keyboard writes it, or in the language of the game for
//a key without a letter. Place: see core/keyboard.h
std::string KeyText(uint8_t Place);
#endif
