#include "ui/rulesscreen.h"
#include <cstdio>
#include <memory>
#include <numeric>
#include "core/bonus.h"
#include "lstrings.h"

const int LEFT=48;
const int WIDTH=544;

static struct Control MakeSecondsField(struct Slot S,const std::string& Label,uint32_t& Ms)
{
	const int SECOND=1000;
	const int64_t LONGEST=std::numeric_limits<uint32_t>::max();
	struct Control C=MakeControl(ControlType::NumberField,S,Label);
	C.MaxBytes=std::to_string(LONGEST/SECOND).size();
	C.GetNumber=[&Ms](void) {return int(Ms/SECOND);};
	C.SetNumber=[&Ms,LONGEST](int Seconds) {Ms=(uint32_t)std::clamp<int64_t>(int64_t(Seconds)*SECOND,0,LONGEST);};
	return C;
}

static std::vector<Control> MakeRules(struct GameOptions& GO)
{
	const int TOP=44,LABEL=400;
	const auto Row=[&](int Number,int LabelWidth=0) {return Slot{LEFT,TOP+Number*ROW_HEIGHT,WIDTH,LabelWidth};};
	return {
		MakeNumberField(Row(0,LABEL),LSZ_STARTBOMBS,GO.NBBOMB),
		MakeNumberField(Row(1,LABEL),LSZ_STARTMINES,GO.NBMINE),
		MakeNumberField(Row(2,LABEL),LSZ_STARTREACH,GO.NBBLAST),
		MakeNumberField(Row(3,LABEL),LSZ_MOSTBOMBS,GO.SIMULBOMB),
		MakeNumberField(Row(4,LABEL),LSZ_CRATES,GO.BLOC_COND),
		MakeNumberField(Row(5,LABEL),LSZ_KILLPOINTS,GO.MORTPNT),
		MakeNumberField(Row(6,LABEL),LSZ_SUICIDEPOINTS,GO.AKPNT),
		MakeSecondsField(Row(7,LABEL),LSZ_REVERSEDTIME,GO.REV_TOUT),
		MakeSecondsField(Row(8,LABEL),LSZ_FUSETIME,GO.MCH_TOUT),
		MakeSecondsField(Row(9,LABEL),LSZ_SUDDENDEATHTIME,GO.SDDEATH_TOUT),
		MakeChoice(Row(10,LABEL),LSZ_BOTLEVEL,{LSZ_NOVICE,LSZ_MEDIUM,LSZ_ADVANCED,LSZ_EXPERT},GO.BOTLEVEL),
		MakeCheckBox(Row(11),LSZ_NUCLEARTAKES,GO.RETNUCL),
		MakeCheckBox(Row(12),LSZ_NUCLEARREMOVES,GO.DISPRETNUCL),
		MakeCheckBox(Row(13),LSZ_NORMALENDS,GO.CANREV),
	};
}

static std::vector<Control> MakeChances(struct GameOptions& GO)
{
	const int TOP=60,ROW=36,ROWS=7,COLUMN=298,CHANCE_WIDTH=246,LABEL=156;
	//In the order of the manual
	const struct {const char* szLabel; uint8_t Bonus;} BONUSES[]={
		{LSZ_BONUSNOTHING,0},{LSZ_BONUSREACH,BONUS_LONGER_BLAST},{LSZ_BONUSBOMB,BONUS_MORE_BOMBS},
		{LSZ_BONUSLONGEST,BONUS_LONGEST_BLAST},{LSZ_BONUSSHORT,BONUS_SHORT_FUSE},{LSZ_BONUSNORMAL,BONUS_NORMAL_FUSE},
		{LSZ_BONUSLONG,BONUS_LONG_FUSE},{LSZ_BONUSFAKE,BONUS_FAKE_BOMBS},{LSZ_BONUSREMOTE,BONUS_REMOTE_BOMBS},
		{LSZ_BONUSNUCLEAR,BONUS_NUCLEAR},{LSZ_BONUSBLOWUP,BONUS_BLOW_UP_ALL},{LSZ_BONUSTELEPORT,BONUS_TELEPORT},
		{LSZ_BONUSMINE,BONUS_MORE_MINES},{LSZ_BONUSREVERSED,BONUS_REVERSED_KEYS},
	};
	std::vector<Control> Chances;
	for(const auto& B: BONUSES)
	{
		const int Number=Chances.size();
		const struct Slot S={LEFT+Number/ROWS*COLUMN,TOP+Number%ROWS*ROW,CHANCE_WIDTH,LABEL};
		Chances.push_back(MakeNumberField(S,B.szLabel,GO.BonusRepart[B.Bonus]));
	}
	return Chances;
}

static std::string TotalText(const struct GameOptions& GO)
{
	const int Total=std::accumulate(std::begin(GO.BonusRepart),std::end(GO.BonusRepart),0);
	if(Total==0)
	{
		return LSZ_CHANCETOTALZERO;
	}
	char szText[BMAX_PATH];
	snprintf(szText,sizeof(szText),LSZ_CHANCETOTALd,Total);
	return szText;
}

//The player changes a copy, which replaces the rules with OK
static struct Screen MakeEditor(Menu& M,struct GameOptions& GO,const char* szTitle,std::vector<Control> (*Make)(struct GameOptions&),std::shared_ptr<struct GameOptions> pNew)
{
	struct Screen S;
	S.Title=szTitle;
	S.Controls=Make(*pNew);
	S.Changed=[pNew](void) {LimitGameOptions(pNew.get());};
	const auto Reset=[pNew,Make](void)
	{
		struct GameOptions Defaults;
		SetDefaultGameOptions(&Defaults);
		CopyValues(Make(Defaults),Make(*pNew));
	};
	AddAnswers(S,M,[pNew,&GO](void) {GO=*pNew;},Reset);
	return S;
}

struct Screen MakeRulesScreen(Menu& M,struct GameOptions& GO)
{
	const int BONUS_TOP=384;
	const auto pNew=std::make_shared<struct GameOptions>(GO);
	struct Screen S=MakeEditor(M,GO,LSZ_RULES,MakeRules,pNew);
	S.Controls.insert(S.Controls.end()-NUM_ANSWERS,MakeButton({LEFT,BONUS_TOP,WIDTH},LSZ_BONUSCHANCES,[&M,pNew](void) {M.Open(MakeBonusScreen(M,*pNew));}));
	return S;
}

struct Screen MakeBonusScreen(Menu& M,struct GameOptions& GO)
{
	const int TOTAL_TOP=336;
	const auto pNew=std::make_shared<struct GameOptions>(GO);
	struct Screen S=MakeEditor(M,GO,LSZ_BONUSCHANCES,MakeChances,pNew);
	S.Controls.push_back(MakeText({LEFT,TOTAL_TOP,WIDTH},[pNew](void) {return TotalText(*pNew);}));
	return S;
}
