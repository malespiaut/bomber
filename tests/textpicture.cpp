//The letters of the game: they must look the same on every computer
#include "platform/drawing.h"
#include "textpicture.h"

void DrawTexts(void)
{
	const int LEFT=PICTURE_WIDTH/4,MIDDLE=PICTURE_WIDTH/2,RIGHT=3*PICTURE_WIDTH/4;
	const uint32_t WHITE=0xffffff,BLUE=0xf00000,RED=0x0000ff,BLACK=0;
	const std::string LETTERS[]={
		"abcdefghijklmnopqrstuvwxyz",
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"0123456789 +-*/=%<>()[]{}",
		"!?.,:;'\"&@#$_|\\~^`",
		"àâäçéèêëîïôöùûüÿœæ",
		"ÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŸŒÆ",
		"«»’“”…–—€£°®",
		"ñßøåłžа́бвαβγ日", //Some have no picture in the font
	};
	int Line=20;
	for(const std::string& Text: LETTERS)
	{
		WriteText(Text,LEFT,Line,WHITE);
		WriteText(Text,RIGHT,Line,RED);
		WriteText(Text,RIGHT-1,Line-1,BLACK);
		Line+=GetTextSize().Height;
	}

	//Cut at the edges of the picture, and at both ends
	const std::string LONG="Élodie (IA) a tué Joueur 2, puis s'est suicidée. ";
	WriteText(LONG+LONG+LONG,MIDDLE,Line,BLUE);
	WriteText(LONG,0,Line+20,BLUE);
	WriteText(LONG,PICTURE_WIDTH,Line+20,BLUE);
	WriteText(LONG,MIDDLE,Line+20,BLUE,101);
	WriteText(LONG,LEFT,PICTURE_HEIGHT-5,BLUE);
	WriteText(LONG,RIGHT,-5,BLUE);
}
