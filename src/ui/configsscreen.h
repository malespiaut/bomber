#ifndef _UI_CONFIGSSCREEN_H_
#define _UI_CONFIGSSCREEN_H_
#include <functional>
#include <string>
#include "platform/files.h"
#include "ui/menu.h"

//What the game does with a configuration. The default one has no name.
//All are called while the screens of the configurations are closed
struct ConfigsLinks
{
	std::function<bool(const std::string&)> Use; //False for a damaged or a missing file
	std::function<bool(const std::string&)> Create; //With the default settings, in place of the old file
	std::function<void(const std::string&,const std::string&)> Moved; //From the first name to the second one. Without a second one: its file is gone
};

//Chooses, adds, renames and deletes configurations. After each change a new one opens: it shows what is
//in the folder. M must live longer than the screen
struct Screen MakeConfigsScreen(Menu& M,const struct GameFolders& Folders,const struct ConfigsLinks& Links,const std::string& Selected,const std::string& Problem="");
//Opened by the one above. Old: the one that gets another name, empty for a new one
struct Screen MakeConfigNameScreen(Menu& M,const struct GameFolders& Folders,const struct ConfigsLinks& Links,const std::string& Old);
#endif
