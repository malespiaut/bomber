#ifndef _LSTRINGS_H_
#define _LSTRINGS_H_
#include <string>

enum class Language
{
	French,
	English
};

struct GameText
{
	const char** pCurrent;
	const char* Languages[2]; //In the order above
};

//LSZ_PAUSE and the others: in the current language. French at first
#define GAME_TEXT(Name,French,English) extern const char* LSZ_##Name;
#include "texts.inc"
#undef GAME_TEXT

extern const struct GameText TEXTS[];
extern const int NB_TEXTS;

void SetLanguage(Language New);
//Setting: "fr", "en", or anything else for the language of the system: "fr_FR" for example
Language ChooseLanguage(const std::string& Setting,const std::string& System);
#endif
