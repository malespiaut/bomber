//Runs bomber_accept as ctest does, on small scripts
#include "general.h"
#include "check.h"
#include <fstream>
#include <string>

static std::string Folder; //Of this program
static std::string Output; //Of the last run

static void Setup(void)
{
}

//Returns the exit code
static int RunFile(const std::string& Options,const std::string& File)
{
	//cmd.exe removes the outer quotes
	const std::string Command="\"\""+Folder+"bomber_accept.exe\" "+Options+" \""+File+"\" 2>&1\"";
	char szLine[256];
	FILE* Pipe=_popen(Command.c_str(),"rt");
	Output="";
	if(Pipe==NULL)
		return -1;
	while(fgets(szLine,sizeof(szLine),Pipe)!=NULL)
		Output+=szLine;
	return _pclose(Pipe);
}

static int Run(const std::string& Options,const std::string& Script)
{
	const std::string File=Folder+"accept_test.tmp.txt";
	std::ofstream(File.c_str())<<Script;
	const int Code=RunFile(Options,File);
	remove(File.c_str());
	return Code;
}

static bool Says(const std::string& Text)
{
	return Output.find(Text)!=std::string::npos;
}

static const char* const TRUE_SCRIPT="given 2 players\nand the board has no crates\n"
	"when player 1 walks right 2 cells\nthen player 1 is at column 3, row 1\n";
static const char* const FALSE_SCRIPT="given 2 players\nand the board has no crates\n"
	"when player 1 walks right 2 cells\nthen player 1 is at column 4, row 1\n";
static const char* const UNKNOWN_SCRIPT="given 2 players\nwhen player 1 sings\nthen player 1 is dead\n";

static void TestTrueScript(void)
{
	CHECK(Run("",TRUE_SCRIPT)==0);
	CHECK(Run("","# comment\n\n  given   2 players # comment\nthen player 1 is alive\n")==0);
}

static void TestFalseScript(void)
{
	CHECK(Run("",FALSE_SCRIPT)==1);
	CHECK(Says("line 4: then player 1 is at column 4, row 1"));
	CHECK(Says("actual: at column 3, row 1"));
	CHECK(Run("","given 2 players\nand the board has no crates\nthen the board has 3 crates\n")==1);
	CHECK(Says("actual: 0"));
	CHECK(Run("","given 2 players\nthen column 1, row 1 holds a wall\n")==1);
	CHECK(Says("actual: it holds nothing"));
	CHECK(Run("","given 2 players\nthen column 2, row 2 does not hold a wall\n")==1);
	CHECK(Says("actual: it holds a wall"));
}

//0 is a number like the others, not the usual one
static void TestZeroBombs(void)
{
	CHECK(Run("","given every player starts with 0 bombs\nwhen player 1 presses the bomb key\n"
		"then column 1, row 1 holds a bomb\n")==1);
	CHECK(Says("actual: it holds nothing"));
}

static void TestUnknownSentence(void)
{
	CHECK(Run("",UNKNOWN_SCRIPT)==1);
	CHECK(Says("unknown sentence: line 2: when player 1 sings"));

	//A known one, but not after this word
	CHECK(Run("","given 2 players\nthen 100 ms pass\n")==1);
	CHECK(Says("unknown sentence: line 2: then 100 ms pass"));
}

static void TestNotDelivered(void)
{
	CHECK(Run("--not-delivered",FALSE_SCRIPT)==0);
	CHECK(Run("--not-delivered",UNKNOWN_SCRIPT)==0);
	CHECK(Run("--not-delivered",TRUE_SCRIPT)==1);
	CHECK(Says("remove the mark"));
}

//Never what is expected of a function that does not exist yet
static void TestBrokenScripts(void)
{
	const char* const SCRIPTS[]={
		"",
		"2 players\nthen player 1 is alive\n",
		"and 2 players\nthen player 1 is alive\n",
		"given 2 players\nwhen player 1 walks right 1 cell\n",
		"given 2 players\nwhen 10 ms pass\ngiven seed 3\nthen player 1 is dead\n",
		"given 2 players\nthen player 3 is dead\n",
		"given 2 players\nthen column 21, row 1 holds a wall\n",
		"given map nowhere\nthen player 1 is dead\n",
		"given every player starts with 60 bombs\nthen player 1 is dead\n",
		"given every player starts with a reach of 0\nthen player 1 is dead\n",
		"given player 1 starts at column 2, row 2\nthen player 1 is dead\n",
		"given the board has no crates\nwhen player 1 walks up 1 cell\nthen player 1 is dead\n"
	};
	for(int s=0;s<(int)(sizeof(SCRIPTS)/sizeof(SCRIPTS[0]));s++)
	{
		CHECK(Run("--not-delivered",SCRIPTS[s])==2);
		CHECK(Says("broken: "));
	}

	CHECK(RunFile("--not-delivered",Folder+"nothing here.txt")==2);
	CHECK(Says("broken: cannot read this file"));
	CHECK(RunFile("--other",Folder+"nothing here.txt")==2);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);
	char szProgram[MAX_PATH];
	GetModuleFileName(NULL,szProgram,MAX_PATH);
	Folder=szProgram;
	Folder.resize(Folder.rfind('\\')+1);

	RUN(TestTrueScript);
	RUN(TestFalseScript);
	RUN(TestZeroBombs);
	RUN(TestUnknownSentence);
	RUN(TestNotDelivered);
	RUN(TestBrokenScripts);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
