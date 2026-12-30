#ifndef _SAMPLESCREEN_H_
#define _SAMPLESCREEN_H_
#include "core/settings.h"
#include "lstrings.h"
#include "ui/menu.h"

//A screen with each part of the menus. The game does not show it
struct SampleValues
{
	char szName[BMAX_NAME]="Élodie";
	int32_t IsBot=1;
	int32_t SavesScores=0;
	uint8_t Level=1; //From 0 to 3
	uint8_t NbBombs=3; //From 1 to 50
	int32_t Volume=9500; //From 8500 to 10000
	int32_t Skin=2; //Line of a list with 15 lines, 8 of them in view
	int NbStarts=0; //Of the button
	int NbChosen=0; //Of the list
};

enum SamplePart
{
	SAMPLE_NAME,
	SAMPLE_BOT,
	SAMPLE_LEVEL,
	SAMPLE_BOMBS,
	SAMPLE_VOLUME,
	SAMPLE_SAVE,
	SAMPLE_SKINS,
	SAMPLE_START,
	SAMPLE_BACK,
	SAMPLE_TITLE_OF_LIST //Only to read
};

struct Screen MakeSample(Language L,Menu& M,struct SampleValues& V); //Both must live longer than the screen
#endif
