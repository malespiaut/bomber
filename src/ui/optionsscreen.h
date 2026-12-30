#ifndef _UI_OPTIONSSCREEN_H_
#define _UI_OPTIONSSCREEN_H_
#include <functional>
#include <string>
#include "core/settings.h"
#include "ui/menu.h"

//What the options lead to. Each one changes the same settings
struct OptionsLinks
{
	std::function<void(void)> OpenSkins,OpenMaps,OpenConfigs,OpenMessages;
};

//It changes Settings, and the window with it, before the player confirms: whoever opens it gives
//the old values back when IsConfirmed stays false. Language and vertical sync are only noted.
//M, Settings and IsConfirmed must live longer than the screen
struct Screen MakeOptionsScreen(Menu& M,struct SETTINGS& Settings,const struct SETTINGS& Defaults,const std::string& Config,const struct OptionsLinks& Links,bool& IsConfirmed);
//Opened by the one above, as those of the rules and the controls. It changes Settings with OK only
struct Screen MakeNetworkScreen(Menu& M,struct SETTINGS& Settings,const struct SETTINGS& Defaults);
#endif
