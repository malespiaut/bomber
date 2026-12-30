#include "core/keyboard.h"
#include "check.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>

static void Setup(void)
{
}

static std::string VersionText(int Version)
{
	return std::to_string(SDL_VERSIONNUM_MAJOR(Version))+"."+std::to_string(SDL_VERSIONNUM_MINOR(Version))
		+"."+std::to_string(SDL_VERSIONNUM_MICRO(Version));
}

static void TestVersion(void)
{
	CHECK(SDL_GetVersion()==SDL_VERSION);
	CHECK(VersionText(SDL_GetVersion())==EXPECTED_VERSION);
	CHECK(TTF_Version()==SDL_TTF_VERSION);
	CHECK(VersionText(TTF_Version())==EXPECTED_TTF_VERSION);
}

//The files of the fonts are read by the same version on all systems
static void TestFreeType(void)
{
	int Major=0,Minor=0,Patch=0;
	CHECK(TTF_Init());
	TTF_GetFreeTypeVersion(&Major,&Minor,&Patch);
	CHECK((Major==2)&&(Minor==13)&&(Patch==2));
	TTF_GetHarfBuzzVersion(&Major,&Minor,&Patch);
	CHECK((Major==8)&&(Minor==5)&&(Patch==0));
	TTF_Quit();
}

//Without a sound card
static void TestStart(void)
{
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
	CHECK(SDL_Init(SDL_INIT_AUDIO));
	CHECK(SDL_GetCurrentAudioDriver()!=NULL);
	SDL_Quit();
}

//The settings file has these names
static void TestKeyNames(void)
{
	int NbKeys=0;
	for(int Place=1;Place<256;Place++)
	{
		const std::string Name=KeyName(Place);
		if(!Name.empty())
		{
			NbKeys++;
			CHECK(Name==SDL_GetScancodeName((SDL_Scancode)Place));
		}
	}
	CHECK(NbKeys>=100);
	CHECK((PLACE_RETURN==SDL_SCANCODE_RETURN)&&(PLACE_ESCAPE==SDL_SCANCODE_ESCAPE)&&(PLACE_TAB==SDL_SCANCODE_TAB));
	CHECK((PLACE_F1==SDL_SCANCODE_F1)&&(PLACE_F8==SDL_SCANCODE_F8)&&(PLACE_F12==SDL_SCANCODE_F12));
	CHECK((PLACE_PAUSE==SDL_SCANCODE_PAUSE)&&(PLACE_NUMLOCK==SDL_SCANCODE_NUMLOCKCLEAR)&&(PLACE_MENU==SDL_SCANCODE_APPLICATION)&&(PLACE_LEFT_ALT==SDL_SCANCODE_LALT));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestVersion);
	RUN(TestStart);
	RUN(TestFreeType);
	RUN(TestKeyNames);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
