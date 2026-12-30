#ifndef _UI_STARTSCREEN_H_
#define _UI_STARTSCREEN_H_
#include <functional>
#include <string>
#include "ui/menu.h"

enum class StartChoice
{
	Quit,
	LocalGame,
	CreateGame, //On the network, as the next one
	JoinGame,
	Demo
};

//The first screen. It closes when the player has chosen, and leaves Choice as it was if he goes away.
//M and Choice must live longer. OpenOptions and ShowScores can close the screen and open it again
struct Screen MakeStartScreen(Menu& M,StartChoice& Choice,const std::string& Version,std::function<void(void)> OpenOptions,std::function<void(void)> ShowScores);
#endif
