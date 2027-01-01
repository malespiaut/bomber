#ifndef _UI_RULESSCREEN_H_
#define _UI_RULESSCREEN_H_
#include "core/settings.h"
#include "ui/menu.h"

//Both change the rules with OK only. M and GO must live longer than the screen
struct Screen MakeRulesScreen(Menu& M,struct GameOptions& GO);
struct Screen MakeBonusScreen(Menu& M,struct GameOptions& GO); //Opened by the one above: the chance of each bonus
#endif
