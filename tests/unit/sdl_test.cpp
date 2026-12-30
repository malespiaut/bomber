#include "check.h"
#include <SDL3/SDL.h>
#include <string>

static void Setup(void)
{
}

static void TestVersion(void)
{
	const int Linked=SDL_GetVersion();
	CHECK(Linked==SDL_VERSION);
	CHECK(std::to_string(SDL_VERSIONNUM_MAJOR(Linked))+"."+std::to_string(SDL_VERSIONNUM_MINOR(Linked))
		+"."+std::to_string(SDL_VERSIONNUM_MICRO(Linked))==EXPECTED_VERSION);
}

//Without a sound card
static void TestStart(void)
{
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
	CHECK(SDL_Init(SDL_INIT_AUDIO));
	CHECK(SDL_GetCurrentAudioDriver()!=NULL);
	SDL_Quit();
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestVersion);
	RUN(TestStart);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
