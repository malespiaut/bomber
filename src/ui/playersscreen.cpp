#include "ui/playersscreen.h"
#include <cstdio>
#include <cstring>
#include "lstrings.h"

static bool IsBlank(const char* szName)
{
	return szName[strspn(szName," ")]=='\0';
}

static bool IsGoodName(const char* szName)
{
	return !IsBlank(szName)&&(strlen(szName)<BMAX_NAME);
}

struct PlayersSetup ReadPlayers(const struct SETTINGS& Settings,int Count)
{
	const uint8_t TEAMS[MAX_PLAYERS]={Settings.GO.TEAM1,Settings.GO.TEAM2,Settings.GO.TEAM3,Settings.GO.TEAM4};
	struct PlayersSetup Setup={};
	Setup.Count=Count;
	Setup.SavesScores=Settings.SAVESCORES;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		CopyText(Setup.Names[p],sizeof(Setup.Names[p]),Settings.Nom[p]);
		Setup.AreBots[p]=Settings.IsIA[p]!=0;
		Setup.Teams[p]=ValidTeam(TEAMS[p]);
	}
	return Setup;
}

void KeepPlayers(const struct PlayersSetup& Setup,struct SETTINGS& Settings)
{
	uint8_t* const TEAMS[MAX_PLAYERS]={&Settings.GO.TEAM1,&Settings.GO.TEAM2,&Settings.GO.TEAM3,&Settings.GO.TEAM4};
	Settings.SAVESCORES=Setup.SavesScores;
	Settings.GO.TEAMPLAY=false;
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		if(IsGoodName(Setup.Names[p]))
		{
			CopyText(Settings.Nom[p],BMAX_NAME,Setup.Names[p]);
		}
		Settings.IsIA[p]=Setup.AreBots[p];
		*TEAMS[p]=Setup.Teams[p];
		if((p<Setup.Count)&&(Setup.Teams[p]!=VOID_TEAM))
		{
			Settings.GO.TEAMPLAY=true;
		}
	}
}

static std::vector<std::string> PlayerLabels(void)
{
	return {LSZ_NAME1,LSZ_NAME2,LSZ_NAME3,LSZ_NAME4};
}

static std::string FindProblem(const struct PlayersSetup& Setup)
{
	for(int p=0;p<Setup.Count;p++)
	{
		const char* const szName=Setup.Names[p];
		if(IsGoodName(szName))
		{
			continue;
		}
		char szCut[BMAX_NAME],szProblem[BMAX_PATH];
		CopyText(szCut,BMAX_NAME,szName);
		const int NbTooMany=CountLetters(szName)-CountLetters(szCut);
		snprintf(szProblem,sizeof(szProblem),IsBlank(szName)?LSZ_NONAMEs:LSZ_LONGNAMEsd,PlayerLabels()[p].c_str(),NbTooMany);
		return szProblem;
	}
	return "";
}

struct Screen MakePlayersScreen(Menu& M,struct PlayersSetup& Setup,int Min,int Max,bool& IsReady)
{
	const int LEFT=48,WIDTH=552,BUTTON_WIDTH=230,NAME_LABEL=66;
	const int COUNT_TOP=60,PLAYERS_TOP=104,PLAYER_HEIGHT=36,SCORES_TOP=256,PROBLEM_TOP=310,BUTTON_TOP=400;
	const std::vector<std::string> LABELS=PlayerLabels();
	Setup.Count=std::clamp(Setup.Count,Min,Max);

	struct Screen S;
	S.Title=LSZ_PLAYERS;
	S.Changed=[&Setup](void) {Setup.Problem.clear();};

	struct Control Count=MakeControl(ControlType::Choice,{LEFT,COUNT_TOP,232,140},LSZ_NBPLAYERS);
	for(int c=Min;c<=Max;c++)
	{
		Count.Lines.push_back(std::to_string(c));
	}
	Count.GetNumber=[&Setup,Min](void) {return Setup.Count-Min;};
	Count.SetNumber=[&Setup,Min](int Line) {Setup.Count=Min+Line;};
	S.Controls.push_back(Count);

	for(int p=0;p<Max;p++)
	{
		const int Top=PLAYERS_TOP+p*PLAYER_HEIGHT;
		for(struct Control C: {
			MakeTextField({LEFT,Top,232,NAME_LABEL},LABELS[p],Setup.Names[p]),
			MakeChoice({322,Top,96},"",{LSZ_HUMAN,LSZ_BOT},Setup.AreBots[p]),
			MakeChoice({460,Top,140},"",{LSZ_NOTEAM,LSZ_REDTEAM,LSZ_BLUETEAM},Setup.Teams[p])})
		{
			C.IsShown=[&Setup,p](void) {return p<Setup.Count;};
			S.Controls.push_back(C);
		}
	}

	const auto Start=[&](void)
	{
		Setup.Problem=FindProblem(Setup);
		if(Setup.Problem.empty())
		{
			IsReady=true;
			M.Close();
		}
	};
	S.Controls.push_back(MakeCheckBox({LEFT,SCORES_TOP,WIDTH},LSZ_SAVESCORES,Setup.SavesScores));
	S.Controls.push_back(MakeText({LEFT,PROBLEM_TOP,WIDTH},[&Setup](void) {return Setup.Problem;}));
	S.Controls.push_back(MakeButton({LEFT,BUTTON_TOP,BUTTON_WIDTH},LSZ_PLAY,Start));
	S.Controls.push_back(MakeButton({LEFT+WIDTH-BUTTON_WIDTH,BUTTON_TOP,BUTTON_WIDTH},LSZ_BACK,[&M](void) {M.Close();}));
	return S;
}
