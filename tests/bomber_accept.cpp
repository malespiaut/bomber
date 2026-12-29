//Plays an acceptance script and says if it is true: see acceptance/README.md
#include "acceptdriver.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <regex>
#include <sstream>
#include <stdexcept>

static const int FRAME_MS=10;
static const int PRESS_MS=40; //Then one frame without the key
static const int MAX_MS_PER_CELL=1000; //Nine times as long as a free way

enum class Word {Given,When,Then};
enum class Outcome {True,False,Unknown,Broken};

//The program ends with one of these
static const int EXIT_AS_EXPECTED=0;
static const int EXIT_NOT_AS_EXPECTED=1;
static const int EXIT_BROKEN=2; //A script, a file or the game: never what is expected

static struct Match Setup;

//Values of the words in brackets of a sentence
class Values
{
public:
	explicit Values(const std::smatch& Found): M(Found) {}
	std::string Text(int n) const {return M[n].str();}
	bool Has(int n) const {return M[n].length()>0;}
	int Number(int n) const {return Text(n)=="no"?0:std::stoi(Text(n));}
	Cell At(int n) const {return Cell(Number(n),Number(n+1));}
	int Index(int n,std::initializer_list<const char*> Names) const
	{
		int i=0;
		for(const char* Name: Names)
		{
			if(Text(n)==Name)
				return i;
			i++;
		}
		throw std::runtime_error("no meaning for "+Text(n));
	}
	Key GetKey(int n) const {return (Key)Index(n,{"up","down","left","right","bomb","detonator","fake bomb"});}
	Team GetTeam(int n) const {return Index(n,{"red","blue"})==0?Team::Red:Team::Blue;}

private:
	const std::smatch& M;
};

//Of a "then": what is really the case
struct Fact
{
	bool IsTrue;
	std::string Actual;
};

struct Sentence
{
	Word Kind;
	std::regex Pattern;
	std::function<Fact(const Values&)> Do;
};

static Sentence Given(const std::string& Pattern,std::function<void(const Values&)> Do)
{
	return {Word::Given,std::regex(Pattern),[Do](const Values& V){Do(V);return Fact{true,""};}};
}

static Sentence When(const std::string& Pattern,std::function<void(const Values&)> Do)
{
	return {Word::When,std::regex(Pattern),[Do](const Values& V){Do(V);return Fact{true,""};}};
}

static Sentence Then(const std::string& Pattern,std::function<Fact(const Values&)> Do)
{
	return {Word::Then,std::regex(Pattern),Do};
}

static void Pass(int Ms)
{
	for(;Ms>0;Ms-=FRAME_MS)
		RunFrame(Ms<FRAME_MS?Ms:FRAME_MS);
}

static void Press(int NumPlayer,Key K)
{
	SetKey(NumPlayer,K,KeyState::Held);
	Pass(PRESS_MS);
	SetKey(NumPlayer,K,KeyState::Released);
	Pass(FRAME_MS);
}

static Cell CellOf(const struct Player& P)
{
	return Cell((int)std::lround(P.Column),(int)std::lround(P.Row));
}

static std::string Place(const struct Player& P)
{
	return "at column "+std::to_string(CellOf(P).first)+", row "+std::to_string(CellOf(P).second);
}

//How far the player is from the start of his walk
static double Walked(Cell From,const struct Player& To,Key Way)
{
	switch(Way)
	{
	case Key::Up: return From.second-To.Row;
	case Key::Down: return To.Row-From.second;
	case Key::Left: return From.first-To.Column;
	default: return To.Column-From.first;
	}
}

//From the middle of a cell to the middle of another
static void Walk(int NumPlayer,Key Way,int NbCells)
{
	const Cell From=CellOf(GetPlayer(NumPlayer));
	SetKey(NumPlayer,Way,KeyState::Held);
	for(int Ms=0;Walked(From,GetPlayer(NumPlayer),Way)<NbCells;Ms+=FRAME_MS)
	{
		if(Ms>=NbCells*MAX_MS_PER_CELL)
			throw std::runtime_error("player "+std::to_string(NumPlayer)+" is stuck "+Place(GetPlayer(NumPlayer)));
		Pass(FRAME_MS);
	}
	SetKey(NumPlayer,Way,KeyState::Released);
	Pass(FRAME_MS);
}

static void AddToBoard(Cell C,const struct Placed& P)
{
	if(!Setup.Board.insert(std::make_pair(C,P)).second)
		throw std::runtime_error("this cell is already set");
}

static Fact Equal(int Actual,int Expected)
{
	return {Actual==Expected,std::to_string(Actual)};
}

static Fact Holds(Cell C,const std::string& Thing,bool bExpected)
{
	bool bFound=false;
	std::string All;
	for(const std::string& Seen: LookAt(C))
	{
		bFound=bFound||(Seen==Thing);
		All+=(All.empty()?"":" and ")+Seen;
	}
	if(All.empty())
		All="nothing";
	if(Thing=="nothing")
		bFound=All=="nothing";
	return {bFound==bExpected,"it holds "+All};
}

static std::string AnyBonus(void)
{
	std::string Names;
	for(const char* Bonus: BONUSES)
		Names+=std::string(Names.empty()?"(":"|")+Bonus;
	return Names+")";
}

//A sentence that is not here is unknown. New ones also go into the README
static std::vector<Sentence> AllSentences(void)
{
	const std::string PLAYER="player ([1-4])";
	const std::string AT="column ([0-9]{1,2}), row ([0-9]{1,2})";
	const std::string WAY="(up|down|left|right)";
	const std::string KEY="the (up|down|left|right|bomb|detonator|fake bomb) key";
	const std::string BONUS="the bonus "+AnyBonus();
	const std::string TEAM="the (red|blue) team";
	const std::string SMALL="([0-9]{1,2})";
	const std::string MS="([0-9]{1,6}) ms";

	return {
		Given("([2-4]) players",[](const Values& V){Setup.NbPlayers=V.Number(1);}),
		Given("seed ([0-9]{1,9})",[](const Values& V){Setup.Seed=V.Number(1);}),
		Given("map ([a-z0-9_]+)",[](const Values& V){Setup.Map=V.Text(1);}),
		Given("the board has no crates",[](const Values&){Setup.HasCrates=false;}),
		Given(AT+" holds (a wall|a crate)",[](const Values& V){AddToBoard(V.At(1),{V.Text(3),""});}),
		Given(AT+" holds a crate that hides "+BONUS,[](const Values& V){AddToBoard(V.At(1),{CRATE,V.Text(3)});}),
		Given(AT+" holds "+BONUS,[](const Values& V){AddToBoard(V.At(1),{"",V.Text(3)});}),
		Given(PLAYER+" starts at "+AT,[](const Values& V){Setup.Starts[V.Number(1)]=V.At(2);}),
		Given(PLAYER+" is in "+TEAM,[](const Values& V){Setup.Teams[V.Number(1)]=V.GetTeam(2);}),
		Given("every player starts with "+SMALL+" bombs?",[](const Values& V){Setup.NbBombs=V.Number(1);}),
		Given("every player starts with "+SMALL+" mines?",[](const Values& V){Setup.NbMines=V.Number(1);}),
		Given("every player starts with a reach of "+SMALL,[](const Values& V){Setup.Reach=V.Number(1);}),
		Given("sudden death after "+MS,[](const Values& V){Setup.SuddenDeathMs=V.Number(1);}),
		Given("the bonus normal fuse also ends reversed keys",[](const Values&){Setup.NormalFuseEndsReversed=true;}),

		When(MS+" pass",[](const Values& V){Pass(V.Number(1));}),
		When(PLAYER+" walks "+WAY+" "+SMALL+" cells?",[](const Values& V){Walk(V.Number(1),V.GetKey(2),V.Number(3));}),
		When(PLAYER+" presses "+KEY,[](const Values& V){Press(V.Number(1),V.GetKey(2));}),
		When(PLAYER+" holds "+KEY,[](const Values& V){SetKey(V.Number(1),V.GetKey(2),KeyState::Held);}),
		When(PLAYER+" releases "+KEY,[](const Values& V){SetKey(V.Number(1),V.GetKey(2),KeyState::Released);}),

		Then(AT+" (holds|does not hold) (a wall|a crate|a bomb|a mine|a blast|nothing|"+BONUS+")",[](const Values& V)
			{return Holds(V.At(1),V.Text(4),V.Text(3)=="holds");}),
		Then("the board has (no|[0-9]{1,3}) crates?",[](const Values& V){return Equal(CountCrates(),V.Number(1));}),
		Then(PLAYER+" is (not )?at "+AT,[](const Values& V)
			{
				const struct Player P=GetPlayer(V.Number(1));
				const bool bThere=CellOf(P)==V.At(3);
				return Fact{bThere!=V.Has(2),Place(P)};
			}),
		Then(PLAYER+" is (alive|dead)",[](const Values& V)
			{
				const std::string Actual=GetPlayer(V.Number(1)).IsAlive?"alive":"dead";
				return Fact{Actual==V.Text(2),Actual};
			}),
		Then(PLAYER+" has (-?[0-9]{1,4}) points?",[](const Values& V){return Equal(GetPlayer(V.Number(1)).Points,V.Number(2));}),
		Then(PLAYER+" has (no|[0-9]{1,4}) kills?",[](const Values& V){return Equal(GetPlayer(V.Number(1)).Kills,V.Number(2));}),
		Then(PLAYER+" has (no|[0-9]{1,4}) suicides?",[](const Values& V){return Equal(GetPlayer(V.Number(1)).Suicides,V.Number(2));}),
		Then(TEAM+" has (-?[0-9]{1,4}) points?",[](const Values& V){return Equal(GetTeamPoints(V.GetTeam(1)),V.Number(2));}),
		Then("round "+SMALL+" is being played",[](const Values& V){return Equal(GetRound(),V.Number(1));})
	};
}

struct Line
{
	int Number;
	Word Kind;
	std::string Text; //Without its first word
	const Sentence* Meaning; //NULL if unknown
};

class ScriptError: public std::runtime_error
{
public:
	ScriptError(int Number,const std::string& Text): std::runtime_error("line "+std::to_string(Number)+": "+Text) {}
};

static const char* const WORDS[]={"given","when","then"};

//"and" stands for the word before it
static Word ReadWord(const std::string& First,const std::vector<Line>& Before,int Number)
{
	for(int w=0;w<3;w++)
		if(First==WORDS[w])
			return (Word)w;
	if((First=="and")&&!Before.empty())
		return Before.back().Kind;
	throw ScriptError(Number,"a line starts with given, when, then or and");
}

static std::vector<Line> ReadScript(const char* szFile,const std::vector<Sentence>& Known)
{
	std::ifstream File(szFile);
	if(!File)
		throw std::runtime_error("cannot read this file");

	std::vector<Line> Script;
	std::string Text;
	for(int Number=1;std::getline(File,Text);Number++)
	{
		//One space between the words, and no comment
		std::istringstream Words(Text.substr(0,Text.find('#')));
		std::string First,Next,All;
		if(!(Words>>First))
			continue;
		while(Words>>Next)
			All+=(All.empty()?"":" ")+Next;

		Line L={Number,ReadWord(First,Script,Number),All,NULL};
		if((L.Kind==Word::Given)&&!Script.empty()&&(Script.back().Kind!=Word::Given))
			throw ScriptError(Number,"given comes before when and then");
		for(const Sentence& S: Known)
			if((S.Kind==L.Kind)&&std::regex_match(All,S.Pattern))
				L.Meaning=&S;
		Script.push_back(L);
	}
	if(Script.empty()||(Script.back().Kind!=Word::Then))
		throw std::runtime_error("the last line must be a then: the rest checks nothing");
	return Script;
}

static std::string Whole(const Line& L)
{
	return "line "+std::to_string(L.Number)+": "+WORDS[(int)L.Kind]+" "+L.Text;
}

//Stops at the first false line
static Outcome Play(const std::vector<Line>& Script)
{
	bool bStarted=false;
	for(const Line& L: Script)
	{
		std::smatch Found;
		std::regex_match(L.Text,Found,L.Meaning->Pattern);
		Fact Result;
		try
		{
			if(!bStarted&&(L.Kind!=Word::Given))
			{
				StartMatch(Setup);
				bStarted=true;
			}
			Result=L.Meaning->Do(Values(Found));
		}
		catch(const std::exception& e)
		{
			throw std::runtime_error(Whole(L)+"\n  "+e.what());
		}
		if(!Result.IsTrue)
		{
			printf("false: %s\n  actual: %s\n",Whole(L).c_str(),Result.Actual.c_str());
			return Outcome::False;
		}
	}
	return Outcome::True;
}

static Outcome RunScript(const char* szFile)
{
	const std::vector<Sentence> Known=AllSentences();
	try
	{
		const std::vector<Line> Script=ReadScript(szFile,Known);
		bool bUnknown=false;
		for(const Line& L: Script)
			if(L.Meaning==NULL)
			{
				printf("unknown sentence: %s\n",Whole(L).c_str());
				bUnknown=true;
			}
		return bUnknown?Outcome::Unknown:Play(Script);
	}
	catch(const std::exception& e)
	{
		printf("broken: %s\n",e.what());
		return Outcome::Broken;
	}
}

int main(int argc,char** argv)
{
	const bool bNotDelivered=(argc==3)&&(strcmp(argv[1],"--not-delivered")==0);
	if((argc!=2)&&!bNotDelivered)
	{
		printf("usage: bomber_accept [--not-delivered] SCRIPT\nThe current folder must hold the data of the game.\n");
		return EXIT_BROKEN;
	}

	const char* const szFile=argv[argc-1];
	printf("%s\n",szFile);
	const Outcome Result=RunScript(szFile);
	if(Result==Outcome::Broken)
		return EXIT_BROKEN;
	if(!bNotDelivered)
		return Result==Outcome::True?EXIT_AS_EXPECTED:EXIT_NOT_AS_EXPECTED;
	if(Result!=Outcome::True)
	{
		printf("as expected: not delivered yet\n");
		return EXIT_AS_EXPECTED;
	}
	printf("true, but marked as not delivered: remove the mark\n");
	return EXIT_NOT_AS_EXPECTED;
}
