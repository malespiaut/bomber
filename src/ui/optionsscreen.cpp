#include "ui/optionsscreen.h"
#include <memory>
#include "lstrings.h"
#include "ui/controlsscreen.h"
#include "ui/messagesscreen.h"
#include "ui/rulesscreen.h"

const int LEFT=48;
const int TOP=52;
const int ROW=26;

static struct Control MakeLanguageChoice(struct Slot S,struct SETTINGS& Settings)
{
	static const char* const VALUES[]={"system","fr","en"}; //Of the settings
	struct Control C=MakeControl(ControlType::Choice,S,LSZ_LANGUAGE);
	C.Lines={LSZ_LANGUAGEOFSYSTEM,"Français","English"};
	C.GetNumber=[&Settings](void)
	{
		const auto pFound=std::find(std::begin(VALUES),std::end(VALUES),std::string(Settings.szLanguage));
		return pFound!=std::end(VALUES)?int(pFound-VALUES):0;
	};
	C.SetNumber=[&Settings](int Line) {CopyText(Settings.szLanguage,sizeof(Settings.szLanguage),VALUES[Line]);};
	return C;
}

//The window follows at once: Alt+Enter can come next
static struct Control MakeFullScreenBox(struct Slot S,struct SETTINGS& Settings)
{
	struct Control C=MakeControl(ControlType::CheckBox,S,LSZ_FULLSCREEN);
	C.GetNumber=[&Settings](void) {return Settings.DBGMODE==0;};
	C.SetNumber=[&Settings](int IsFull)
	{
		Settings.DBGMODE=IsFull==0;
		SetScreenMode(IsFull!=0?ScreenMode::Full:ScreenMode::Window);
	};
	return C;
}

static std::vector<Control> MakeOptions(struct SETTINGS& S)
{
	const int WIDTH=292,NUMBER_WIDTH=125,GAP=8;
	const auto Row=[&](int Number,int LabelWidth=0) {return Slot{LEFT,TOP+Number*ROW,WIDTH,LabelWidth};};
	std::vector<Control> Options={
		MakeLanguageChoice(Row(0,80),S),
		MakeFullScreenBox(Row(1),S),
		MakeCheckBox(Row(2),LSZ_VSYNC,S.VSYNC),
		MakeCheckBox(Row(4),LSZ_SOUND,S.ENABLESON),
		MakeCheckBox(Row(5),LSZ_STEREO,S.HISOUND),
		MakeSlider(Row(6,80),LSZ_VOLUME,MIN_VOLUME,MAX_VOLUME,S.Volume),
		MakeCheckBox(Row(8),LSZ_TEAMBOMBS,S.BOMBTCOLOR),
		MakeCheckBox(Row(9),LSZ_TEAMPLAYERS,S.PLAYERTCOLOR),
		MakeText(Row(11),LSZ_MAPDELAY),
		MakeNumberField({LEFT,TOP+12*ROW,NUMBER_WIDTH},"",S.MAPDELAY),
		MakeText({LEFT+NUMBER_WIDTH+GAP,TOP+12*ROW,WIDTH-NUMBER_WIDTH-GAP},LSZ_MAPDELAYZERO),
	};
	const int STEREO=4,VOLUME=5;
	Options[STEREO].IsShown=Options[VOLUME].IsShown=[&S](void) {return S.ENABLESON!=0;};
	return Options;
}

struct Screen MakeOptionsScreen(Menu& M,struct SETTINGS& Settings,const struct SETTINGS& Defaults,const std::string& Config,const struct OptionsLinks& Links,bool& IsConfirmed)
{
	const int LINK_LEFT=392,LINK_WIDTH=200,LINK_STEP=40;
	struct Screen S;
	S.Title=LSZ_OPTMENU+(Config.empty()?LSZ_DEFAULT:Config);
	S.Controls=MakeOptions(Settings);
	S.Changed=[&Settings](void) {LimitSettings(&Settings);};

	const struct {const char* szLabel; std::function<void(void)> Open;} LINKS[]={
		{LSZ_RULES,[&M,&Settings](void) {M.Open(MakeRulesScreen(M,Settings.GO));}},
		{LSZ_CONTROLS,[&M,&Settings](void) {M.Open(MakeControlsScreen(M,Settings.C));}},
		{LSZ_SKINS,Links.OpenSkins},
		{LSZ_MAPS,Links.OpenMaps},
		{LSZ_CONFIGS,Links.OpenConfigs},
		{LSZ_MESSAGES,[&M,&Settings,Defaults](void) {M.Open(MakeMessagesScreen(M,Settings.TM,Defaults.TM));}},
		{LSZ_NETWORK,[&M,&Settings,Defaults](void) {M.Open(MakeNetworkScreen(M,Settings,Defaults));}},
	};
	int Top=TOP;
	for(const auto& L: LINKS)
	{
		S.Controls.push_back(MakeButton({LINK_LEFT,Top,LINK_WIDTH},L.szLabel,L.Open));
		Top+=LINK_STEP;
	}

	const auto Reset=[&Settings,Defaults](void)
	{
		struct SETTINGS New=Defaults;
		CopyValues(MakeOptions(New),MakeOptions(Settings));
	};
	AddAnswers(S,M,[&IsConfirmed](void) {IsConfirmed=true;},Reset);
	return S;
}

static std::vector<Control> MakeNetworkOptions(struct SETTINGS& S)
{
	const int WIDTH=544,LABEL=400,CONNECTION_LABEL=200;
	const auto Row=[&](int Number,int LabelWidth=0) {return Slot{LEFT,TOP+Number*ROW,WIDTH,LabelWidth};};
	std::vector<Control> Options={
		MakeCheckBox(Row(0),LSZ_SPECTATORS,S.ALLOWSPECTATORS),
		MakeCheckBox(Row(1),LSZ_NEXTHOST,S.MIGRATEHOST),
		MakeCheckBox(Row(2),LSZ_SHOWPING,S.SHOWPING),
		MakeCheckBox(Row(3),LSZ_SENDSKINS,S.TELSVR),
		MakeCheckBox(Row(4),LSZ_GETSKINS,S.TELCLNT),
		MakeCheckBox(Row(5),LSZ_HOSTSKIN,S.LOADSKIN),
		MakeNumberField(Row(6,LABEL),LSZ_BLOCKSIZE,S.FILE_BLOCK_SIZE),
		MakeChoice(Row(7,CONNECTION_LABEL),LSZ_CONNECTION,{LSZ_CON9k6,LSZ_CON14k4,LSZ_CON33k6,LSZ_CON1m,LSZ_CONmax},S.NET_TOUT),
		MakeCheckBox(Row(8),LSZ_DPPROTOCOL,S.USEDPPROTO),
		MakeCheckBox(Row(9),LSZ_ASYNCSEARCH,S.ASYNCENUM),
		MakeCheckBox(Row(10),LSZ_REPEATSEARCH,S.ENUMEVERY),
		MakeNumberField(Row(11,LABEL),LSZ_SEARCHTIME,S.TEVERY),
	};
	Options.back().IsShown=[&S](void) {return S.ENUMEVERY!=0;};
	return Options;
}

struct Screen MakeNetworkScreen(Menu& M,struct SETTINGS& Settings,const struct SETTINGS& Defaults)
{
	const auto pNew=std::make_shared<struct SETTINGS>(Settings);
	struct Screen S;
	S.Title=LSZ_NETWORK;
	S.Controls=MakeNetworkOptions(*pNew);
	S.Changed=[pNew](void) {LimitSettings(pNew.get());};
	const auto Keep=[pNew,&Settings](void) {CopyValues(MakeNetworkOptions(*pNew),MakeNetworkOptions(Settings));};
	const auto Reset=[pNew,Defaults](void)
	{
		struct SETTINGS New=Defaults;
		CopyValues(MakeNetworkOptions(New),MakeNetworkOptions(*pNew));
	};
	AddAnswers(S,M,Keep,Reset);
	return S;
}
