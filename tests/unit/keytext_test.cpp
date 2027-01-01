//The names of the keys for the player
#include "ui/keytext.h"
#include "core/keyboard.h"
#include "check.h"
#include "lstrings.h"
#include <map>

static void Setup(void)
{
	SetLanguage(Language::English);
}

static std::string TextOf(const char* szName)
{
	return KeyText(FindKey(szName));
}

static void TestNames(void)
{
	CHECK((TextOf("E")=="E")&&(TextOf("Up")=="Up arrow")&&(TextOf("Left Ctrl")=="Left Ctrl")&&(TextOf("F5")=="F5"));
	CHECK((TextOf("Keypad 8")=="Keypad 8")&&(TextOf("Keypad Enter")=="Keypad Enter"));
	SetLanguage(Language::French);
	CHECK((TextOf("Up")=="Flèche haut")&&(TextOf("Left Shift")=="Maj gauche")&&(TextOf("Space")=="Espace"));
	CHECK((TextOf("Keypad 8")=="Pavé 8")&&(TextOf("Keypad Enter")=="Pavé Entrée"));
	CHECK(KeyText(0).empty());
}

//Also two keys that write the same
static void TestAllDiffer(void)
{
	for(const Language L: {Language::French,Language::English})
	{
		SetLanguage(L);
		std::map<std::string,int> Seen;
		for(int p=1;p<256;p++)
		{
			if(KeyName(p)[0]=='\0')
			{
				continue;
			}
			const std::string Text=KeyText(p);
			const bool IsNew=!Text.empty()&&Seen.emplace(Text,p).second;
			if(!IsNew)
			{
				printf("\"%s\" for %s\n",Text.c_str(),KeyName(p));
			}
			CHECK(IsNew);
		}
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestNames);
	RUN(TestAllDiffer);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
