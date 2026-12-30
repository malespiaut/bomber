#include "ui/typedtext.h"
#include "core/text.h"
#include "platform/drawing.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

struct TypedText StartTyping(const std::string& Text)
{
	return {Text,Text.size(),true};
}

//From U+0000 to U+001F, and from U+007F to U+009F
static bool IsControl(const std::string& Letter)
{
	const uint8_t First=Letter[0],Second=Letter.size()>1?Letter[1]:0;
	return (First<0x20)||(First==0x7f)||((First==0xc2)&&(Second<0xa0));
}

//Bad UTF-8 gives nothing
static std::vector<std::string> SplitLetters(const std::string& Text)
{
	std::vector<std::string> Letters;
	if(!IsUtf8(Text))
	{
		return Letters;
	}
	const std::vector<size_t> Edges=LetterEdges(Text);
	for(size_t e=1;e<Edges.size();e++)
	{
		Letters.push_back(Text.substr(Edges[e-1],Edges[e]-Edges[e-1]));
	}
	return Letters;
}

void InsertText(struct TypedText& T,const std::string& New,size_t MaxBytes)
{
	for(const std::string& Letter: SplitLetters(New))
	{
		const size_t Kept=T.IsAllMarked?0:T.Text.size();
		if(IsControl(Letter)||(Kept+Letter.size()>MaxBytes))
		{
			continue;
		}
		if(T.IsAllMarked)
		{
			T={"",0,false};
		}
		T.Text.insert(T.Cursor,Letter);
		T.Cursor+=Letter.size();
	}
}

//Of the letter before or after the cursor
static size_t EdgeBefore(const struct TypedText& T)
{
	const std::vector<size_t> Edges=LetterEdges(T.Text);
	const auto At=std::lower_bound(Edges.begin(),Edges.end(),T.Cursor);
	return At!=Edges.begin()?*(At-1):0;
}

static size_t EdgeAfter(const struct TypedText& T)
{
	const std::vector<size_t> Edges=LetterEdges(T.Text);
	const auto At=std::upper_bound(Edges.begin(),Edges.end(),T.Cursor);
	return At!=Edges.end()?*At:T.Text.size();
}

static void Erase(struct TypedText& T,size_t From,size_t To)
{
	if(T.IsAllMarked)
	{
		T={"",0,false};
		return;
	}
	T.Text.erase(From,To-From);
	T.Cursor=From;
}

void EraseBefore(struct TypedText& T)
{
	Erase(T,EdgeBefore(T),T.Cursor);
}

void EraseAfter(struct TypedText& T)
{
	Erase(T,T.Cursor,EdgeAfter(T));
}

void MoveLeft(struct TypedText& T)
{
	MoveTo(T,T.IsAllMarked?0:EdgeBefore(T));
}

void MoveRight(struct TypedText& T)
{
	MoveTo(T,T.IsAllMarked?T.Text.size():EdgeAfter(T));
}

void MoveTo(struct TypedText& T,size_t Cursor)
{
	T.Cursor=Cursor;
	T.IsAllMarked=false;
}

struct ShownText FindShown(const struct TypedText& T,int Width)
{
	const std::vector<size_t> Edges=LetterEdges(T.Text);
	const auto Fits=[&](size_t From,size_t To) {return GetTextWidth(T.Text.substr(From,To-From))<=Width;};
	const auto First=std::partition_point(Edges.begin(),Edges.end(),[&](size_t Edge) {return (Edge<T.Cursor)&&!Fits(Edge,T.Cursor);});
	const auto TooFar=std::partition_point(First,Edges.end(),[&](size_t Edge) {return Fits(*First,Edge);});
	return {*First,TooFar!=First?*(TooFar-1)-*First:0};
}

size_t FindCursor(const struct TypedText& T,int Width,int X)
{
	const struct ShownText Shown=FindShown(T,Width);
	size_t Nearest=Shown.First;
	int Least=abs(X);
	for(const size_t Edge: LetterEdges(T.Text))
	{
		if((Edge<Shown.First)||(Edge>Shown.First+Shown.Size))
		{
			continue;
		}
		const int Distance=abs(X-GetTextWidth(T.Text.substr(Shown.First,Edge-Shown.First)));
		if(Distance<Least)
		{
			Nearest=Edge;
			Least=Distance;
		}
	}
	return Nearest;
}
