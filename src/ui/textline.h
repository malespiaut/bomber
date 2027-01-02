#ifndef _UI_TEXTLINE_H_
#define _UI_TEXTLINE_H_
#include <cstdint>
#include <string>
#include <vector>
#include "platform/drawing.h"

const int LINE_WIDTH=PICTURE_WIDTH-2*4; //A margin on each side

//Texts that stay inside their area
enum class CutSide
{
	End,
	Start
};

//What does not fit in the width is cut at a whole letter, with "…" in its place
std::string FitText(const std::string& Text,int Width,CutSide Side=CutSide::End);

//In lines that fit, cut at the spaces. A word that is too long is cut at a whole letter
std::vector<std::string> WrapText(const std::string& Text,int Width);

void DrawMessage(const std::string& Text,int Top,uint32_t Color); //In the middle, with light edges
void DrawTyped(const std::string& Text,uint32_t Color); //At the bottom. Its end stays in view
#endif
