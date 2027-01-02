#ifndef _UI_JOINSCREEN_H_
#define _UI_JOINSCREEN_H_
#include <functional>
#include <string>
#include "core/settings.h"
#include "ui/menu.h"

//Everything given to these screens must live longer than they do

//Asks where the game is. Join: the button or Enter. It stays open, and shows Status: what happens now,
//or why he is not in
struct Screen MakeJoinScreen(Menu& M,char (&szAddress)[BMAX_PATH],std::function<void(void)> Join,std::function<std::string(void)> Status);

//Name of a new game. IsReady: he starts it
struct Screen MakeGameNameScreen(Menu& M,char (&szName)[BMAX_NAME],bool& IsReady);
#endif
