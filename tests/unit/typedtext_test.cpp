#include "ui/typedtext.h"
#include "core/text.h"
#include "drawntext.h"
#include <algorithm>

static const size_t LIMIT=BMAX_NAME-1;

static void Setup(void)
{
	OpenWithFont();
}

static struct TypedText Typed(const std::string& Text,size_t Cursor)
{
	return {Text,Cursor,false};
}

static bool IsSame(const struct TypedText& T,const std::string& Text,size_t Cursor)
{
	return (T.Text==Text)&&(T.Cursor==Cursor)&&!T.IsAllMarked;
}

static void TestTyping(void)
{
	struct TypedText T=StartTyping("");
	for(const char* szLetter: {"É","l","o","x"})
	{
		InsertText(T,szLetter,LIMIT);
	}
	EraseBefore(T);
	InsertText(T,"die",LIMIT);
	CHECK(IsSame(T,"Élodie",7));

	for(int l=0;l<5;l++)
	{
		MoveLeft(T);
	}
	CHECK(T.Cursor==2);
	EraseBefore(T);
	CHECK(IsSame(T,"lodie",0));
	EraseBefore(T);
	MoveLeft(T);
	CHECK(IsSame(T,"lodie",0));
	InsertText(T,"日",LIMIT);
	MoveLeft(T);
	EraseAfter(T);
	EraseAfter(T);
	CHECK(IsSame(T,"odie",0));
	MoveTo(T,4);
	MoveRight(T);
	EraseAfter(T);
	CHECK(IsSame(T,"odie",4));
}

//An accent of its own goes with its letter
static void TestAccents(void)
{
	const std::string E_ACUTE="e\u0301";
	struct TypedText T=Typed("a"+E_ACUTE+"b",4);
	MoveLeft(T);
	CHECK(T.Cursor==1);
	MoveRight(T);
	EraseBefore(T);
	CHECK(IsSame(T,"ab",1));
	InsertText(T,"e",LIMIT);
	InsertText(T,"\u0301",LIMIT);
	EraseBefore(T);
	CHECK(IsSame(T,"ab",1));
}

static void TestMarked(void)
{
	struct TypedText T=StartTyping("old");
	InsertText(T,"\n",LIMIT);
	InsertText(T,"",LIMIT);
	InsertText(T,"too long",3); //The letters that fit
	CHECK(IsSame(T,"too",3));

	T=StartTyping("old");
	EraseBefore(T);
	CHECK(IsSame(T,"",0));
	T=StartTyping("old");
	EraseAfter(T);
	CHECK(IsSame(T,"",0));
	T=StartTyping("old");
	MoveLeft(T);
	CHECK(IsSame(T,"old",0));
	T=StartTyping("old");
	MoveRight(T);
	CHECK(IsSame(T,"old",3));
}

//Never more bytes than the limit, never a part of a letter
static void TestLimit(void)
{
	for(const std::string& Name: LONG_NAMES)
	{
		for(size_t Limit=0;Limit<=LIMIT;Limit++)
		{
			struct TypedText T=Typed("",0);
			InsertText(T,Name+Name,Limit);
			const size_t Letter=LetterEdges(Name)[1];
			CHECK(T.Text==Name.substr(0,Limit/Letter*Letter));
		}
	}
	struct TypedText Full=Typed("ab",1);
	InsertText(Full,"éc",3); //é does not fit, c does
	CHECK(IsSame(Full,"acb",2));
}

static void TestHostile(void)
{
	struct TypedText T=Typed("",0);
	InsertText(T,std::string("a\0b\r\n\tc\x1b[1m\x7f\u0080\u0085\u009fé\u00a0",22),LIMIT);
	CHECK(T.Text=="abc[1mé\u00a0");
	for(const char* szBad: {"\xe9","\xc3","a\x80","\xed\xa0\x80","\xff"})
	{
		struct TypedText Same=Typed("a",1);
		InsertText(Same,szBad,LIMIT);
		CHECK(IsSame(Same,"a",1));
	}
}

static int WidthOf(const struct TypedText& T,size_t From,size_t To)
{
	return GetTextWidth(T.Text.substr(From,To-From));
}

static void TestShown(void)
{
	const int WIDTH=60;
	for(const std::string& Name: LONG_NAMES)
	{
		for(const size_t Cursor: LetterEdges(Name))
		{
			const struct TypedText T=Typed(Name,Cursor);
			const struct ShownText Shown=FindShown(T,WIDTH);
			const size_t End=Shown.First+Shown.Size;
			CHECK((Shown.First<=Cursor)&&(Cursor<=End)&&(End<=Name.size()));
			CHECK(WidthOf(T,Shown.First,End)<=WIDTH);
			CHECK((Shown.First==0)||(WidthOf(T,0,Cursor)>WIDTH));
			CHECK(IsUtf8(Name.substr(Shown.First,Shown.Size)));
		}
	}
	const struct ShownText Whole=FindShown(Typed("abc",0),WIDTH);
	CHECK((Whole.First==0)&&(Whole.Size==3));
	const struct ShownText None=FindShown(Typed("",0),WIDTH);
	CHECK((None.First==0)&&(None.Size==0));
	CHECK(FindShown(Typed("WW",1),1).Size==0);
}

static void TestFindCursor(void)
{
	const int WIDTH=60;
	for(const std::string& Name: LONG_NAMES)
	{
		const struct TypedText T=Typed(Name,Name.size());
		const struct ShownText Shown=FindShown(T,WIDTH);
		CHECK(FindCursor(T,WIDTH,-100)==Shown.First);
		CHECK(FindCursor(T,WIDTH,1000)==Name.size());
		for(const size_t Edge: LetterEdges(Name))
		{
			CHECK((Edge<Shown.First)||(FindCursor(T,WIDTH,WidthOf(T,Shown.First,Edge))==Edge));
		}
	}
	CHECK(FindCursor(Typed("",0),WIDTH,10)==0);
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestTyping);
	RUN(TestAccents);
	RUN(TestMarked);
	RUN(TestLimit);
	RUN(TestHostile);
	RUN(TestShown);
	RUN(TestFindCursor);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
