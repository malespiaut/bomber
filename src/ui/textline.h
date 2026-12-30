#ifndef _UI_TEXTLINE_H_
#define _UI_TEXTLINE_H_
#include <cstdint>
#include <string>

//Texts that stay inside their area
enum class CutSide
{
	End,
	Start
};

//What does not fit in the width is cut at a whole letter, with "…" in its place
std::string FitText(const std::string& Text,int Width,CutSide Side=CutSide::End);

void DrawMessage(const std::string& Text,int Top,uint32_t Color); //In the middle, with light edges
void DrawTyped(const std::string& Text,uint32_t Color); //At the bottom. Its end stays in view
#endif
