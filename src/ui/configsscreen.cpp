#include "ui/configsscreen.h"
#include <memory>
#include "core/settings.h"
#include "lstrings.h"
#include "ui/questionscreen.h"

const int LEFT=48;
const int TOP=64;

//What all these screens need. The functions of their controls keep a copy
struct Manager
{
	Menu& M;
	struct GameFolders Folders;
	struct ConfigsLinks Links;
};

static void OpenList(const struct Manager& C,const std::string& Selected,const std::string& Problem="")
{
	C.M.Open(MakeConfigsScreen(C.M,C.Folders,C.Links,Selected,Problem));
}

//The configuration whose file this name would replace, as the list writes it. Empty if there is none.
//Two names that differ only in capitals are refused on all systems: a player can copy the folder to Windows.
//Linux can have both already: then the exact name counts first. Old is the one to rename, so it is no obstacle
static std::string FindConfig(const struct GameFolders& Folders,const std::string& Name,const std::string& Old)
{
	std::string Found;
	for(const std::string& Config: ListConfigs(Folders))
	{
		if(Config==Name)
		{
			return Config;
		}
		if((Config!=Old)&&(IsSameName(Config,Name)||IsSameFile(ConfigPath(Folders,Config),ConfigPath(Folders,Name))))
		{
			Found=Config;
		}
	}
	return Found;
}

//Old: empty for a new one. Replaced: another one that loses its file, or empty
static void SaveName(const struct Manager& C,const std::string& Old,const std::string& Name,const std::string& Replaced)
{
	C.M.Close();
	C.M.Close();
	const bool IsSaved=Old.empty()?C.Links.Create(Name):RenameFile(ConfigPath(C.Folders,Old),ConfigPath(C.Folders,Name));
	if(!IsSaved)
	{
		OpenList(C,Old,LSZ_CONFIGKEPT);
		return;
	}
	if(!Replaced.empty())
	{
		C.Links.Moved(Replaced,"");
	}
	if(!Old.empty())
	{
		C.Links.Moved(Old,Name);
	}
	OpenList(C,Name);
}

struct Screen MakeConfigNameScreen(Menu& M,const struct GameFolders& Folders,const struct ConfigsLinks& Links,const std::string& Old)
{
	const struct Manager C={M,Folders,Links};
	const int WIDTH=544,LABEL=60,NAME_TOP=180;
	struct NewName
	{
		char szText[BMAX_PATH-4]; //With ".txt" it still fits
		std::string Problem;
	};
	const auto pNew=std::make_shared<NewName>();
	CopyText(pNew->szText,sizeof(pNew->szText),Old.empty()?LSZ_NEWCONFIG:Old.c_str());

	const auto Keep=[C,Old,pNew](void)
	{
		const std::string Name=pNew->szText;
		if(!IsPathPart(Name))
		{
			pNew->Problem=LSZ_BADNAME;
			return;
		}
		const std::string Found=FindConfig(C.Folders,Name,Old);
		if(Found.empty()||(Found==Old))
		{
			SaveName(C,Old,Name,"");
			return;
		}
		C.M.Open(MakeQuestionScreen(C.M,LSZ_ASKREPLACE,Found,LSZ_REPLACE,[C,Old,Found](void) {SaveName(C,Old,Found,Found);}));
	};

	struct Screen S;
	S.Title=Old.empty()?LSZ_NEWCONFIG:LSZ_RENAME;
	S.Changed=[pNew](void) {pNew->Problem.clear();};
	S.Controls={
		MakeTextField({LEFT,NAME_TOP,WIDTH,LABEL},LSZ_CONFIGNAME,pNew->szText),
		MakeText({LEFT,NAME_TOP+2*ROW_HEIGHT,WIDTH},[pNew](void) {return pNew->Problem;}),
		MakeButton(AnswerSlot(0),LSZ_OK,Keep),
		MakeButton(AnswerSlot(1),LSZ_CANCEL,[&M](void) {M.Close();}),
	};
	S.Controls[0].Act=Keep;
	return S;
}

static void Delete(const struct Manager& C,const std::string& Name)
{
	const std::string Path=ConfigPath(C.Folders,Name);
	C.M.Close();
	RemoveFile(Path);
	if(DoesFileExist(Path))
	{
		OpenList(C,Name,LSZ_CONFIGKEPT);
		return;
	}
	C.Links.Moved(Name,"");
	OpenList(C,"");
}

struct Screen MakeConfigsScreen(Menu& M,const struct GameFolders& Folders,const struct ConfigsLinks& Links,const std::string& Selected,const std::string& Problem)
{
	const int WIDTH=300,NUM_LINES=18,PROBLEM_TOP=380,PROBLEM_WIDTH=544;
	const int ACTION_LEFT=392,ACTION_WIDTH=200,ACTION_STEP=40;
	struct Pick
	{
		std::vector<std::string> Names; //The first one is the default one
		int Line;
		std::string Problem;
		std::string Name(void) const {return Names[Line];}
	};
	const struct Manager C={M,Folders,Links};
	const auto pPick=std::make_shared<Pick>(Pick{ListConfigs(Folders),0,Problem});
	std::vector<std::string> Lines=pPick->Names;
	Lines.insert(Lines.begin(),LSZ_DEFAULT);
	pPick->Names.insert(pPick->Names.begin(),"");
	const auto Found=std::find(pPick->Names.begin(),pPick->Names.end(),Selected);
	pPick->Line=Found!=pPick->Names.end()?int(Found-pPick->Names.begin()):0;

	const auto Use=[C,pPick](void)
	{
		C.M.Close();
		if(!C.Links.Use(pPick->Name()))
		{
			OpenList(C,pPick->Name(),LSZ_BADCONFIG);
		}
	};
	const auto AskDelete=[C,pPick](void)
	{
		const std::string Name=pPick->Name();
		C.M.Open(MakeQuestionScreen(C.M,LSZ_ASKDELETE,Name,LSZ_DELETE,[C,Name](void) {Delete(C,Name);}));
	};

	struct Screen S;
	S.Title=LSZ_CONFIGS;
	S.Changed=[pPick](void) {pPick->Problem.clear();};
	S.Controls={
		MakeList({LEFT,TOP,WIDTH},NUM_LINES,Lines,pPick->Line),
		MakeButton({ACTION_LEFT,TOP,ACTION_WIDTH},LSZ_NEW,[C](void) {C.M.Open(MakeConfigNameScreen(C.M,C.Folders,C.Links,""));}),
		MakeButton({ACTION_LEFT,TOP+ACTION_STEP,ACTION_WIDTH},LSZ_RENAME,[C,pPick](void) {C.M.Open(MakeConfigNameScreen(C.M,C.Folders,C.Links,pPick->Name()));}),
		MakeButton({ACTION_LEFT,TOP+2*ACTION_STEP,ACTION_WIDTH},LSZ_DELETE,AskDelete),
		MakeText({LEFT,PROBLEM_TOP,PROBLEM_WIDTH},[pPick](void) {return pPick->Problem;}),
		MakeButton(AnswerSlot(0),LSZ_OK,Use),
		MakeButton(AnswerSlot(1),LSZ_CANCEL,[&M](void) {M.Close();}),
	};
	S.Controls[0].Act=Use;
	const int RENAME=2,DELETE=3;
	S.Controls[RENAME].IsShown=S.Controls[DELETE].IsShown=[pPick](void) {return pPick->Line>0;};
	return S;
}
