#include "platform/language.h"
#include <SDL3/SDL.h>

std::string SystemLanguage(void)
{
	SDL_Locale** pLocales=SDL_GetPreferredLocales(NULL);
	const std::string Name=(pLocales!=NULL)&&(pLocales[0]!=NULL)?pLocales[0]->language:"";
	SDL_free(pLocales);
	return Name;
}
