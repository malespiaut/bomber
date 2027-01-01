#ifndef _UI_MESSAGESSCREEN_H_
#define _UI_MESSAGESSCREEN_H_
#include "core/settings.h"
#include "ui/menu.h"

//What F1 to F8 send to the other players. It changes Messages with OK only. M and Messages must live
//longer than the screen
struct Screen MakeMessagesScreen(Menu& M,struct TextMessages& Messages,const struct TextMessages& Defaults);
#endif
