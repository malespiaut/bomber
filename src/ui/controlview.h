#ifndef _UI_CONTROLVIEW_H_
#define _UI_CONTROLVIEW_H_
#include <string>
#include "ui/control.h"
#include "ui/typedtext.h"

//Draws the menus on the picture of platform/drawing.h
const uint32_t SELECTED_COLOR=0x00dcff; //Of the frame around the selected control
const int FRAME_WIDTH=2;

void DrawBackground(const std::string& Title);
void DrawControl(const struct Control& C);
void DrawSelected(const struct Control& C,const struct TypedText& Typed); //Typed: instead of its value, in a field
#endif
