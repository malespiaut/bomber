#include "ui/scoresscreen.h"
#include <memory>
#include "lstrings.h"
#include "platform/files.h"
#include "ui/questionscreen.h"

//A name can come from another player, or from the file
static std::string CleanName(const std::string& Name)
{
	std::string Clean=Name;
	std::replace_if(Clean.begin(),Clean.end(),[](unsigned char c) {return c<' ';},' ');
	return Clean;
}

static std::vector<std::string> MakeLines(const std::vector<SavedScore>& Scores,const GameRules& Rules)
{
	std::vector<std::string> Lines;
	for(const SavedScore& S: Scores)
	{
		Lines.push_back(std::to_string(Lines.size()+1)+": "+CleanName(S.Name));
		for(const long long Number: {(long long)Points(S,Rules),(long long)S.Rounds,(long long)S.Kills,(long long)S.Suicides})
		{
			Lines.back()+="\t"+std::to_string(Number);
		}
	}
	return Lines;
}

//With a button to go back, which Enter and a double click do too
static struct Screen MakeTable(Menu& M,const std::string& Title,const std::vector<SavedScore>& Scores,const GameRules& Rules)
{
	const int LEFT=48,TOP=52,WIDTH=544,MOST_LINES=19;
	const std::vector<int> COLUMNS={228,302,372,446,520};
	const auto pLine=std::make_shared<int>(0);
	const int NbShown=std::min<int>(Scores.size(),MOST_LINES);
	struct Screen S;
	S.Title=Title;
	S.Controls={
		MakeList({LEFT,TOP+ROW_HEIGHT,WIDTH},NbShown,MakeLines(Scores,Rules),*pLine),
		MakeText({LEFT,TOP,WIDTH},LSZ_SCOREHEAD),
		MakeButton(AnswerSlot(0),LSZ_BACK,[&M](void) {M.Close();}),
	};
	S.Controls[0].Act=[&M,pLine](void) {M.Close();}; //It keeps the line too
	S.Controls[0].Columns=S.Controls[1].Columns=COLUMNS;
	return S;
}

struct Screen MakeScoresScreen(Menu& M,const std::string& Title,const std::vector<SavedScore>& Scores,const GameRules& Rules,const std::string& Path)
{
	struct Screen S=MakeTable(M,Title,Scores,Rules);
	S.Controls.push_back(MakeButton(AnswerSlot(1),LSZ_ALLMATCHES,[&M,Path,Rules](void) {M.Open(MakeAllScoresScreen(M,Path,Rules));}));
	return S;
}

static void Delete(Menu& M,const std::string& Path)
{
	RemoveFile(Path);
	if(DoesFileExist(Path))
	{
		M.Open(MakeMessageScreen(M,LSZ_SCORES,LSZ_CONFIGKEPT));
	}
}

struct Screen MakeAllScoresScreen(Menu& M,const std::string& Path,const GameRules& Rules,ScoreOrder Order)
{
	std::string Data;
	std::vector<SavedScore> Scores;
	const bool IsLoaded=LoadFileData(Path,Data);
	if(IsLoaded&&!ReadScores(Data,Scores))
	{
		return MakeQuestionScreen(M,LSZ_ERRSCFILE,"",LSZ_DELETE,[&M,Path](void) {Delete(M,Path);});
	}
	if(Scores.empty())
	{
		return MakeMessageScreen(M,LSZ_SCORES,LSZ_NOSAVEDSCORES);
	}

	SortScores(Scores,Rules,Order);
	const bool IsByPoints=Order==ScoreOrder::ByPoints;
	struct Screen S=MakeTable(M,IsByPoints?LSZ_BESTPSCORES:LSZ_BESTRSCORES,Scores,Rules);
	S.Controls.push_back(MakeButton(AnswerSlot(1),IsByPoints?LSZ_BYYIELD:LSZ_BYPOINTS,[&M,Path,Rules,IsByPoints](void)
	{
		M.Close();
		M.Open(MakeAllScoresScreen(M,Path,Rules,IsByPoints?ScoreOrder::ByYield:ScoreOrder::ByPoints));
	}));
	S.Controls.push_back(MakeButton(AnswerSlot(2),LSZ_DELETE,[&M,Path](void)
	{
		M.Open(MakeQuestionScreen(M,LSZ_DELSCF,"",LSZ_DELETE,[&M,Path](void)
		{
			M.Close();
			Delete(M,Path);
		}));
	}));
	return S;
}
