#include "core/settings.h"
#include <algorithm>

uint8_t ValidTeam(uint8_t Team)
{
	return Team<=NUM_TEAMS?Team:VOID_TEAM;
}

void LimitBlockSize(struct SETTINGS* pSettings)
{
	pSettings->FILE_BLOCK_SIZE=std::clamp(pSettings->FILE_BLOCK_SIZE,MIN_FILE_BLOCK,MAX_FILE_BLOCK);
}

//The ranges of the dialog
void LimitGameOptions(struct GameOptions* GO)
{
	const uint8_t MAX_POINTS=32;
	const uint8_t MAX_MINES=8;
	const uint8_t MAX_REACH=20;
	const uint8_t MAX_BOMBS=50;
	const uint8_t PERCENT=100;
	const uint32_t MAX_SUDDEN_DEATH=1000*1000;

	GO->MORTPNT=std::min(GO->MORTPNT,MAX_POINTS);
	GO->AKPNT=std::min(GO->AKPNT,MAX_POINTS);
	GO->NBMINE=std::min(GO->NBMINE,MAX_MINES);
	GO->NBBLAST=std::clamp<uint8_t>(GO->NBBLAST,1,MAX_REACH);
	GO->SIMULBOMB=std::min(GO->SIMULBOMB,MAX_BOMBS);
	GO->NBBOMB=std::min(GO->NBBOMB,GO->SIMULBOMB);
	GO->BLOC_COND=std::min(GO->BLOC_COND,PERCENT);
	GO->SDDEATH_TOUT=std::min(GO->SDDEATH_TOUT,MAX_SUDDEN_DEATH);
	GO->TEAM1=ValidTeam(GO->TEAM1);
	GO->TEAM2=ValidTeam(GO->TEAM2);
	GO->TEAM3=ValidTeam(GO->TEAM3);
	GO->TEAM4=ValidTeam(GO->TEAM4);
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		GO->StartPos[2*p]=std::min<uint8_t>(GO->StartPos[2*p],19);
		GO->StartPos[2*p+1]=std::min<uint8_t>(GO->StartPos[2*p+1],14);
	}
}

void LimitSettings(struct SETTINGS* pSettings)
{
	char (*pTexts)[BMAX_PATH]=(char(*)[BMAX_PATH])&pSettings->TM;
	for(size_t t=0;t<sizeof(pSettings->TM)/BMAX_PATH;t++)
		pTexts[t][BMAX_PATH-1]='\0';
	for(int p=0;p<MAX_PLAYERS;p++)
		pSettings->Nom[p][BMAX_NAME-1]='\0';
	pSettings->szConfigName[BMAX_PATH-1]='\0';
	pSettings->szSelSkin[BMAX_PATH-1]='\0';
	pSettings->szSelMap[BMAX_PATH-1]='\0';

	if(pSettings->SERVER_TYPE>ST_NORMAL)
		pSettings->SERVER_TYPE=ST_NORMAL;
	if(pSettings->NET_TOUT>4) //One of the five connections of the dialog
		pSettings->NET_TOUT=2;
	LimitBlockSize(pSettings);
	LimitGameOptions(&pSettings->GO);
}
