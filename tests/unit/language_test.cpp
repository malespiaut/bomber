#include "lstrings.h"
#include "check.h"
#include "core/text.h"
#include "platform/language.h"
#include <SDL3/SDL.h>
#include <cstring>
#include <regex>
#include <string>
#include <vector>

static void Setup(void)
{
	SetLanguage(Language::French);
}

//Of a text for printf: "%s", "%ld"...
static std::vector<std::string> Values(const std::string& Text)
{
	const std::regex VALUE("%[-+ #0-9.*]*[hlLzjt]*[a-zA-Z%]");
	return {std::sregex_token_iterator(Text.begin(),Text.end(),VALUE),std::sregex_token_iterator()};
}

static void TestBothLanguages(void)
{
	CHECK(NB_TEXTS>150);
	CHECK((Values("a %s: 5%% %-3ld")==std::vector<std::string>{"%s","%%","%-3ld"}));
	for(int t=0;t<NB_TEXTS;t++)
	{
		const std::string French=TEXTS[t].Languages[0],English=TEXTS[t].Languages[1];
		const bool IsGood=!French.empty()&&!English.empty()&&IsUtf8(French)&&IsUtf8(English)&&(Values(French)==Values(English));
		CHECK(IsGood);
		if(!IsGood)
		{
			printf("%s\n%s\n",French.c_str(),English.c_str());
		}
	}
}

static void TestSetLanguage(void)
{
	CHECK(strcmp(LSZ_DEMO,"Démonstration")==0);
	SetLanguage(Language::English);
	CHECK((strcmp(LSZ_DEMO,"Demonstration")==0)&&(strcmp(LSZ_DP_HOSTQUIT,"Host has exited, reconnecting ...")==0));
	SetLanguage(Language::French);
	CHECK(strcmp(LSZ_DEMO,"Démonstration")==0);
}

static void TestChooseLanguage(void)
{
	CHECK(ChooseLanguage("fr","en")==Language::French);
	CHECK(ChooseLanguage("en","fr")==Language::English);
	for(const char* szSetting: {"system","","de","french"})
	{
		CHECK(ChooseLanguage(szSetting,"fr")==Language::French);
		CHECK(ChooseLanguage(szSetting,"en")==Language::English);
		CHECK(ChooseLanguage(szSetting,"ja")==Language::English);
		CHECK(ChooseLanguage(szSetting,"")==Language::English);
	}
}

#ifndef _WIN32
static void TestSystemLanguage(void)
{
	SDL_Environment* pVariables=SDL_GetEnvironment();
	SDL_UnsetEnvironmentVariable(pVariables,"LANGUAGE");
	SDL_SetEnvironmentVariable(pVariables,"LANG","fr_CA.UTF-8",true);
	CHECK(SystemLanguage()=="fr");
	SDL_SetEnvironmentVariable(pVariables,"LANG","en_GB.UTF-8",true);
	CHECK(SystemLanguage()=="en");
	SDL_SetEnvironmentVariable(pVariables,"LANG","C",true);
	CHECK(SystemLanguage()!="fr");
	SDL_UnsetEnvironmentVariable(pVariables,"LANG");
	CHECK(SystemLanguage()!="fr");
}
#else
static void TestSystemLanguage(void)
{
	const bool IsFrench=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_FRENCH;
	CHECK((SystemLanguage()=="fr")==IsFrench);
}
#endif

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestBothLanguages);
	RUN(TestSetLanguage);
	RUN(TestChooseLanguage);
	RUN(TestSystemLanguage);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
