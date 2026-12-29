//Bot matches that must always go the same way: see reference/README.md
#include "acceptdriver.h"
#include "reference.h"
#include <cstdio>
#include <fstream>
#include <stdexcept>

typedef std::map<std::string,std::string> State;

struct ReferenceMatch
{
	struct Match Rules;
	int Seconds;
	std::vector<int> StepsMs; //Repeated until the end
};

static const std::vector<int> EVEN={20};
static const std::vector<int> FAST={10};
//Short, long, and one over the 100 ms that the game accepts
static const std::vector<int> UNEVEN={3,17,8,33,1,12,50,20,7,16,130,9,25};
static const int MAX_SHOWN=8; //Values of the first different step

static struct Match Bots(int NbPlayers,int Level,unsigned int Seed,const std::string& Map="")
{
	struct Match M;
	M.NbPlayers=NbPlayers;
	M.BotLevel=Level;
	M.Seed=Seed;
	M.Map=Map;
	return M;
}

static struct ReferenceMatch FindMatch(const std::string& Name)
{
	if(Name=="match_default")
		return {Bots(2,3,2),60,EVEN};
	if(Name=="match_circus")
		return {Bots(3,2,12,"circus"),60,EVEN};
	if(Name=="match_oldmap")
		return {Bots(4,1,12,"oldmap"),60,EVEN};
	if(Name=="match_four")
	{
		struct Match M=Bots(4,3,18);
		M.NbBombs=2;
		M.NbMines=2;
		return {M,40,FAST};
	}
	if(Name=="match_teams")
	{
		struct Match M=Bots(4,2,4);
		M.Teams={{1,Team::Red},{2,Team::Blue},{3,Team::Red},{4,Team::Blue}};
		return {M,60,EVEN};
	}
	if(Name=="match_sudden_death")
	{
		struct Match M=Bots(4,0,6);
		M.SuddenDeathMs=20000;
		return {M,60,EVEN};
	}
	if(Name=="match_uneven_steps")
		return {Bots(4,0,10),60,UNEVEN};
	throw std::runtime_error("no match "+Name);
}

//One "@TIME" for each step where something changes, then one "NAME=VALUE" for
//each change
static void WriteChanges(std::ofstream& Out,int NowMs,const State& Before,const State& Now)
{
	bool bFirst=true;
	for(const auto& [Name,Value]: Now)
	{
		const auto Old=Before.find(Name);
		if((Old!=Before.end())&&(Old->second==Value))
			continue;
		if(bFirst)
			Out<<"@"<<NowMs<<"\n";
		bFirst=false;
		Out<<Name<<"="<<Value<<"\n";
	}
}

//Gives the recorded state at any time, going forward
class Recorded
{
public:
	explicit Recorded(const std::string& Path): File(Path)
	{
		if(!File||!Next())
			throw std::runtime_error("cannot read "+Path+": record it first");
	}

	const State& At(int NowMs)
	{
		while((Line[0]=='@')&&(std::stoi(Line.substr(1))<=NowMs))
			while(Next()&&(Line[0]!='@')&&(Line!=END))
			{
				const size_t Middle=Line.find('=');
				if(Middle==std::string::npos)
					throw std::runtime_error("the reference is damaged at: "+Line);
				Now[Line.substr(0,Middle)]=Line.substr(Middle+1);
			}
		return Now;
	}

	bool IsOver(void) const {return Line==END;}
	static constexpr const char* END="end";

private:
	bool Next(void)
	{
		if(std::getline(File,Line)&&!Line.empty())
			return true;
		Line="?"; //Neither a time nor the end
		return false;
	}

	std::ifstream File;
	std::string Line;
	State Now;
};

static std::string ValueOf(const State& S,const std::string& Name)
{
	const auto Found=S.find(Name);
	return Found==S.end()?"nothing":Found->second;
}

static void ShowDifferences(int Step,int NowMs,const State& Expected,const State& Actual)
{
	State Names=Expected;
	Names.insert(Actual.begin(),Actual.end());
	int Nb=0;
	printf("first difference at step %d, %d ms:\n",Step,NowMs);
	for(const auto& [Name,Unused]: Names)
	{
		const std::string Wanted=ValueOf(Expected,Name),Real=ValueOf(Actual,Name);
		if((Wanted!=Real)&&(++Nb<=MAX_SHOWN))
			printf("  %s: %s, but the reference has %s\n",Name.c_str(),Real.c_str(),Wanted.c_str());
	}
	if(Nb>MAX_SHOWN)
		printf("  and %d more\n",Nb-MAX_SHOWN);
}

bool DoMatch(const std::string& Name,const std::string& Expected,const std::string& Written)
{
	const struct ReferenceMatch R=FindMatch(Name);
	std::optional<Recorded> Reference;
	if(!Expected.empty())
		Reference.emplace(Expected);

	std::ofstream Out(Written,std::ios::binary); //No CR
	StartMatch(R.Rules);
	State Before;
	bool bSame=true;
	int NowMs=0;
	for(int Step=0;NowMs<=R.Seconds*1000;Step++)
	{
		const State Now=DescribeAll();
		WriteChanges(Out,NowMs,Before,Now);
		if(Reference&&bSame&&(Reference->At(NowMs)!=Now))
		{
			ShowDifferences(Step,NowMs,Reference->At(NowMs),Now);
			bSame=false;
		}
		Before=Now;

		const int Ms=R.StepsMs[Step%R.StepsMs.size()];
		RunFrame(Ms);
		NowMs+=Ms;
	}
	Out<<Recorded::END<<"\n";
	Out.close();
	if(!Out)
		throw std::runtime_error("cannot write "+Written);

	if(Reference&&bSame&&!Reference->IsOver())
	{
		printf("the reference does not end with this match\n");
		bSame=false;
	}
	if(!bSame)
		printf("the whole match: %s\n",Written.c_str());
	else if(Reference)
		remove(Written.c_str());
	return bSame;
}
