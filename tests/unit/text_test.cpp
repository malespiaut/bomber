#include "core/text.h"
#include "check.h"
#include <cstring>
#include <string>

static void Setup(void)
{
}

static void TestUtf8(void)
{
	for(const char* szGood: {"","plain","é","œ€","日本","😀","\x7f","\xc2\x80","\xdf\xbf","\xe0\xa0\x80","\xed\x9f\xbf","\xee\x80\x80","\xf4\x8f\xbf\xbf"})
	{
		CHECK(IsUtf8(szGood));
	}
	for(const char* szBad: {
		"\xe9","\xe9t\xe9","\x80","a\xbf", //Windows 1252, no first byte
		"\xc3","\xe2\x82","\xf0\x9f\x98","\xc3(","\xe2(\xac", //Cut
		"\xc0\x80","\xc1\xbf","\xe0\x9f\xbf","\xf0\x8f\xbf\xbf", //Too many bytes
		"\xed\xa0\x80","\xed\xbf\xbf","\xf4\x90\x80\x80","\xf5\x80\x80\x80","\xff"})
	{
		CHECK(!IsUtf8(szBad));
	}
	CHECK(IsUtf8(std::string("a\0b",3)));
}

static void TestOldText(void)
{
	CHECK(ToUtf8("\xc9milie d\xe9passe \x80\x85\x9c\x9f\xff")=="Émilie dépasse €…œŸÿ");
	CHECK(ToUtf8("Émilie")=="Émilie");
	CHECK(ToUtf8("\x81\x8d\x8f\x90\x9d")=="?????");
	CHECK(ToUtf8("").empty());
	for(int First=0;First<256;First++)
	{
		for(int Second=0;Second<256;Second++)
		{
			CHECK(IsUtf8(ToUtf8({char(First),char(Second)})));
		}
	}
}

static void TestCount(void)
{
	CHECK(CountLetters("")==0);
	CHECK(CountLetters("abc")==3);
	CHECK(CountLetters("é€😀a")==4);
}

static void TestEdges(void)
{
	CHECK((LetterEdges("")==std::vector<size_t>{0}));
	CHECK((LetterEdges("ab")==std::vector<size_t>{0,1,2}));
	CHECK((LetterEdges("é€😀a")==std::vector<size_t>{0,2,5,9,10}));
	CHECK((LetterEdges("e\u0301\u0327b\u036f")==std::vector<size_t>{0,5,8}));
	CHECK((LetterEdges("e\u0370")==std::vector<size_t>{0,1,3})); //No accent
	CHECK((LetterEdges("\u0301\u0301")==std::vector<size_t>{0,4}));
	CHECK((LetterEdges("\xc3\x80\x80\xcd")==std::vector<size_t>{0,3,4})); //Broken
}

static void TestLastLetter(void)
{
	char szText[]="aé€😀";
	for(const char* szLeft: {"aé€","aé","a","",""})
	{
		DropLastLetter(szText);
		CHECK(strcmp(szText,szLeft)==0);
	}
	char szBad[]="\x80\x80"; //No letter starts
	DropLastLetter(szBad);
	CHECK(szBad[0]=='\0');
}

//Every length of a text with letters of one to four bytes
static void TestCopy(void)
{
	const std::string Long="aé€😀b";
	for(size_t Size=1;Size<=Long.size()+3;Size++)
	{
		std::string To(Long.size()+3,'z');
		CopyText(&To[0],Size,Long.c_str());
		const size_t Length=strlen(To.c_str());
		CHECK((Length<Size)&&IsUtf8(To.c_str())&&(Long.compare(0,Length,To.c_str())==0));
		CHECK(To.substr(Size)==std::string(To.size()-Size,'z'));
		CHECK((Length==Long.size())==(Size>Long.size()));
	}
	char szSame[]="été";
	DropCutLetter(szSame);
	CHECK(strcmp(szSame,"été")==0);
}

static void TestPathPart(void)
{
	for(const char* szGood: {"a","été.txt","read me","con man","confine","com","com10","comx","lpt","a.con",".a"," a","日","compact disc"})
	{
		CHECK(IsPathPart(szGood));
	}
	for(const char* szBad: {"",".","..","a.","a ","a/b","a\\b","a:b","a*","a?","\"","<",">","|","a\nb","\x1f","\xe9",
		"con","CON","con.txt","Con .txt","nul","PRN.a.b","aux","conin$","CONOUT$","com1","LPT9","com1.txt","lpt1 .txt","com¹"})
	{
		CHECK(!IsPathPart(szBad));
	}
	CHECK(!IsPathPart(std::string("a\0b",3)));
}

static void TestSameName(void)
{
	CHECK(IsSameName("","")&&IsSameName("aBc.9","AbC.9")&&IsSameName("été","été"));
	CHECK(!IsSameName("a","ab")&&!IsSameName("ab","a")&&!IsSameName("a","b"));
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestUtf8);
	RUN(TestOldText);
	RUN(TestCount);
	RUN(TestEdges);
	RUN(TestLastLetter);
	RUN(TestCopy);
	RUN(TestPathPart);
	RUN(TestSameName);

	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
