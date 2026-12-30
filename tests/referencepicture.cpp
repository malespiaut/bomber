//Pictures that must always look the same: see reference/README.md
#include "reference.h"
#include "picturedriver.h"
#include "samplescreen.h"
#include <cstdio>
#include <stdexcept>

static const std::string SKIN="skin_";

static struct Picture PlayUntil(const std::string& MatchName,int Ms)
{
	const struct ReferenceMatch R=FindMatch(MatchName);
	StartMatch(R.Rules);
	OpenScreen("");
	int NowMs=0;
	for(int Step=0;NowMs<Ms;Step++)
	{
		const int StepMs=R.StepsMs[Step%R.StepsMs.size()];
		RunFrame(StepMs);
		NowMs+=StepMs;
	}
	return TakeScreen();
}

//The times are chosen without message on the screen
static struct Picture MakePicture(const std::string& Name)
{
	if(Name=="board_default")
		return PlayUntil("match_four",30);
	if(Name=="board_circus")
		return PlayUntil("match_circus",60);
	if(Name=="board_oldmap")
		return PlayUntil("match_oldmap",60);
	if(Name=="fight")
		return PlayUntil("match_four",15340);
	if(Name=="fight_teams")
		return PlayUntil("match_teams",22780);
	if(Name=="sudden_death")
		return PlayUntil("match_sudden_death",20080);

	struct Match M;
	M.NbPlayers=4;
	StartMatch(M);
	if(Name=="score_panel")
	{
		OpenScreen("");
		return DrawScorePanel();
	}
	if(Name=="letters")
	{
		OpenScreen("");
		return DrawLetters();
	}
	if(Name=="menu")
	{
		OpenScreen("");
		struct SampleValues Values;
		Menu Sample;
		Sample.Open(MakeSample(Language::French,Sample,Values));
		Sample.Step({});
		return TakeScreen();
	}
	if(Name.compare(0,SKIN.size(),SKIN)!=0)
		throw std::runtime_error("no picture "+Name);
	const std::string Skin=Name.substr(SKIN.size());
	OpenScreen(Skin=="default"?"":Skin);
	return DrawAllSprites();
}

bool DoPicture(const std::string& Name,const std::string& Expected,const std::string& Written)
{
	const struct Picture Actual=MakePicture(Name);
	WritePicture(Actual,Written);
	if(Expected.empty())
		return true;

	const std::string Difference=FindDifference(Actual,ReadPicture(Expected));
	if(Difference.empty())
	{
		remove(Written.c_str());
		return true;
	}
	printf("%s\nthe picture: %s\n",Difference.c_str(),Written.c_str());
	return false;
}
