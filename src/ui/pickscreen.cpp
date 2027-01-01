#include "ui/pickscreen.h"
#include <memory>
#include "core/mapfile.h"
#include "lstrings.h"
#include "platform/drawing.h"
#include "ui/mappreview.h"
#include "ui/skinpreview.h"

const int TOP=64;
const int PREVIEW_LEFT=320;

//What differs between skins and maps
struct PickKind
{
	std::string Title,Problem;
	std::function<bool(const std::string&)> Load; //For Draw. False for a damaged file: the default one is loaded then, as in a match
	std::function<void(void)> Draw;
};

//Names: without the default one
static struct Screen MakePickScreen(Menu& M,const struct PickKind& Kind,std::vector<std::string> Names,char (&Value)[BMAX_PATH])
{
	const int LEFT=48,WIDTH=232,NUM_LINES=18,PROBLEM_TOP=380,PROBLEM_WIDTH=544;
	struct Pick
	{
		std::vector<std::string> Names;
		int Line,Loaded;
		bool IsGood;
	};
	std::vector<std::string> Lines=Names;
	Lines.insert(Lines.begin(),LSZ_DEFAULT);
	Names.insert(Names.begin(),"");
	const auto Found=std::find(Names.begin(),Names.end(),Value);
	const auto pPick=std::make_shared<Pick>(Pick{Names,Found!=Names.end()?int(Found-Names.begin()):0,-1,true});

	const auto LoadPicked=[pPick,Kind](void)
	{
		if(pPick->Line!=pPick->Loaded)
		{
			pPick->Loaded=pPick->Line;
			pPick->IsGood=Kind.Load(pPick->Names[pPick->Line]);
		}
	};
	const auto Keep=[pPick,&Value](void) {CopyText(Value,sizeof(Value),pPick->Names[pPick->Line].c_str());};
	LoadPicked();

	struct Screen S;
	S.Title=Kind.Title;
	S.Controls={
		MakeList({LEFT,TOP,WIDTH},NUM_LINES,Lines,pPick->Line),
		MakeText({LEFT,PROBLEM_TOP,PROBLEM_WIDTH},[pPick,Kind](void) {return pPick->IsGood?"":Kind.Problem;}),
	};
	S.Controls[0].Act=[&M,Keep](void)
	{
		Keep();
		M.Close();
	};
	S.Changed=LoadPicked;
	S.Draw=Kind.Draw;
	AddAnswers(S,M,Keep,[pPick,LoadPicked](void)
	{
		pPick->Line=0;
		LoadPicked();
	});
	return S;
}

struct Screen MakeSkinsScreen(Menu& M,const struct GameFolders& Folders,struct SETTINGS& Settings)
{
	const auto Load=[Folders](const std::string& Skin)
	{
		const char SPRITES[]="sprites.bmp";
		struct GameFolders Picked=Folders;
		Picked.Skin=SkinFolder(Folders,Skin);
		if(LoadSpriteFile(FindSkinFile(Picked,SPRITES),SpriteSet::Preview))
		{
			return true;
		}
		LoadSpriteFile(Folders.Data+SPRITES,SpriteSet::Preview);
		return false;
	};
	return MakePickScreen(M,{LSZ_SKINS,LSZ_BADSKIN,Load,DrawSkinPreview},ListSkins(Folders),Settings.szSelSkin);
}

struct Screen MakeMapsScreen(Menu& M,const struct GameFolders& Folders,struct SETTINGS& Settings)
{
	const auto pPlan=std::make_shared<MapPlan>();
	const auto Load=[Folders,pPlan](const std::string& Map)
	{
		std::string Text;
		const bool IsRead=LoadFileData(MapPath(Folders,Map),Text,MAX_MAP_BYTES);
		return ReadMap(IsRead?Text:"",*pPlan);
	};
	const auto Draw=[pPlan](void) {DrawMapPreview(*pPlan,PREVIEW_LEFT,TOP);};
	return MakePickScreen(M,{LSZ_MAPS,LSZ_BADMAP,Load,Draw},ListMaps(Folders),Settings.szSelMap);
}
