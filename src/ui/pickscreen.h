#ifndef _UI_PICKSCREEN_H_
#define _UI_PICKSCREEN_H_
#include "core/settings.h"
#include "platform/files.h"
#include "ui/menu.h"

//One of the installed skins or maps, with a preview. They change the settings with OK only, and
//list what is in the folders when they open. M and Settings must live longer than the screen
struct Screen MakeSkinsScreen(Menu& M,const struct GameFolders& Folders,struct SETTINGS& Settings);
struct Screen MakeMapsScreen(Menu& M,const struct GameFolders& Folders,struct SETTINGS& Settings);
#endif
