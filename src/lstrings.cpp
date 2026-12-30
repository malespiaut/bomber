#include "lstrings.h"

#define GAME_TEXT(Name,French,English) const char* LSZ_##Name=French;
#include "texts.inc"
#undef GAME_TEXT

#define GAME_TEXT(Name,French,English) {&LSZ_##Name,{French,English}},
const struct GameText TEXTS[]={
#include "texts.inc"
};
#undef GAME_TEXT
const int NB_TEXTS=sizeof(TEXTS)/sizeof(TEXTS[0]);

void SetLanguage(Language New)
{
	for(const struct GameText& Text: TEXTS)
	{
		*Text.pCurrent=Text.Languages[int(New)];
	}
}

Language ChooseLanguage(const std::string& Setting,const std::string& System)
{
	const std::string FRENCH="fr",ENGLISH="en";
	if((Setting==FRENCH)||(Setting==ENGLISH))
	{
		return Setting==FRENCH?Language::French:Language::English;
	}
	return System.compare(0,FRENCH.size(),FRENCH)==0?Language::French:Language::English;
}
