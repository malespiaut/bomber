#ifndef _UI_CONTROLSSCREEN_H_
#define _UI_CONTROLSSCREEN_H_
#include "core/settings.h"
#include "ui/menu.h"

//Changes the keys with OK only. M and Keys must live longer than the screens
struct Screen MakeControlsScreen(Menu& M,struct Controls& Keys);
//Opened by the one above: the next key is for this action of this player, both counted from 0
struct Screen MakeKeyScreen(Menu& M,struct Controls& Keys,int Player,int Action);
#endif
