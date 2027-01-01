#ifndef _UI_QUESTIONSCREEN_H_
#define _UI_QUESTIONSCREEN_H_
#include <functional>
#include <string>
#include "ui/menu.h"

//Before something that can not be undone. Cancel is selected, and is where OK was on the screen below.
//Action: what the button for yes says. Name: what it is about, can be empty. The screen closes before Yes is called
struct Screen MakeQuestionScreen(Menu& M,const std::string& Question,const std::string& Name,const std::string& Action,std::function<void(void)> Yes);

//Only tells something. OK or Enter closes it
struct Screen MakeMessageScreen(Menu& M,const std::string& Title,const std::string& Text);
#endif
