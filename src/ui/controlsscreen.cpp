#include "ui/controlsscreen.h"
#include <cstdio>
#include <memory>
#include "core/keyboard.h"
#include "lstrings.h"
#include "ui/keytext.h"

const int LEFT=48;

static std::string ActionText(int Action)
{
	//In their order in struct Controls
	const char* const TEXTS[NUM_ACTIONS]={LSZ_ACTIONUP,LSZ_ACTIONDOWN,LSZ_ACTIONLEFT,LSZ_ACTIONRIGHT,LSZ_ACTIONBOMB,LSZ_BONUSREMOTE,LSZ_ACTIONFAKE};
	return TEXTS[Action];
}

static std::string PlayerText(const char* szFormat,int Player,int Action)
{
	char szText[BMAX_PATH];
	snprintf(szText,sizeof(szText),szFormat,Player+1,ActionText(Action).c_str());
	return szText;
}

//Who else uses this key: the game or the first of the others. Empty if nobody does
static std::string FindOtherUse(const struct Controls& Keys,int Player,int Action)
{
	const uint8_t Place=Keys.Keys[Player][Action];
	if(IsGameKey(Place))
	{
		return LSZ_KEYOFGAME;
	}
	for(int k=0;(Place!=0)&&(k<MAX_PLAYERS*NUM_ACTIONS);k++)
	{
		const int OtherPlayer=k/NUM_ACTIONS,OtherAction=k%NUM_ACTIONS;
		const bool IsSelf=(OtherPlayer==Player)&&(OtherAction==Action);
		if(!IsSelf&&(Keys.Keys[OtherPlayer][OtherAction]==Place))
		{
			return PlayerText(LSZ_KEYTAKENds,OtherPlayer,OtherAction);
		}
	}
	return "";
}

struct Screen MakeKeyScreen(Menu& M,struct Controls& Keys,int Player,int Action)
{
	const int WIDTH=544,TOP=180,BUTTON_LEFT=245,BUTTON_WIDTH=150;
	struct Screen S;
	S.Title=LSZ_CONTROLS;
	S.Controls={
		MakeText({LEFT,TOP,WIDTH},PlayerText(LSZ_ASKKEYds,Player,Action)),
		MakeText({LEFT,TOP+ROW_HEIGHT,WIDTH},LSZ_KEEPKEY),
		MakeButton({BUTTON_LEFT,TOP+3*ROW_HEIGHT,BUTTON_WIDTH},LSZ_CANCEL,[&M](void) {M.Close();}),
	};
	S.TakeKey=[&M,&Keys,Player,Action](int Place)
	{
		//The settings file has no name for the others
		if((Place>UINT8_MAX)||(KeyName(Place)[0]=='\0'))
		{
			return;
		}
		Keys.Keys[Player][Action]=Place;
		M.Close();
	};
	return S;
}

struct Screen MakeControlsScreen(Menu& M,struct Controls& Keys)
{
	const int PLAYER_TOP=60,TOP=110,ROW=36;
	const int BUTTON_WIDTH=130,KEY_LEFT=190,KEY_WIDTH=140,USE_LEFT=334,USE_WIDTH=258;
	struct Draft
	{
		struct Controls New;
		int Player;
	};
	const auto pDraft=std::make_shared<Draft>(Draft{Keys,0});

	std::vector<std::string> Players;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		char szPlayer[BMAX_PATH];
		snprintf(szPlayer,sizeof(szPlayer),LSZ_PLAYERd,p+1);
		Players.push_back(szPlayer);
	}
	struct Screen S;
	S.Title=LSZ_CONTROLS;
	S.Controls={MakeChoice({LEFT,PLAYER_TOP,282,142},LSZ_KEYSOF,Players,pDraft->Player)};
	for(int a=0;a<NUM_ACTIONS;a++)
	{
		const int Top=TOP+a*ROW;
		S.Controls.push_back(MakeButton({LEFT,Top,BUTTON_WIDTH},ActionText(a),[&M,pDraft,a](void) {M.Open(MakeKeyScreen(M,pDraft->New,pDraft->Player,a));}));
		S.Controls.push_back(MakeText({KEY_LEFT,Top,KEY_WIDTH},[pDraft,a](void) {return KeyText(pDraft->New.Keys[pDraft->Player][a]);}));
		S.Controls.push_back(MakeText({USE_LEFT,Top,USE_WIDTH},[pDraft,a](void) {return FindOtherUse(pDraft->New,pDraft->Player,a);}));
	}
	AddAnswers(S,M,[pDraft,&Keys](void) {Keys=pDraft->New;},[pDraft](void) {SetDefaultControls(&pDraft->New);});
	return S;
}
