#include "core/text.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>

static bool IsInsideLetter(char Byte)
{
	return (Byte&0xc0)==0x80;
}

//Of a letter that starts with this byte. 0 if none does
static size_t LetterSize(uint8_t First)
{
	if(First<0x80)
	{
		return 1;
	}
	if((First>=0xc2)&&(First<0xe0))
	{
		return 2;
	}
	if((First>=0xe0)&&(First<0xf0))
	{
		return 3;
	}
	return (First>=0xf0)&&(First<0xf5)?4:0;
}

bool IsUtf8(const std::string& Text)
{
	for(size_t At=0;At<Text.size();)
	{
		const uint8_t First=Text[At];
		const size_t Size=LetterSize(First);
		if((Size==0)||(Size>Text.size()-At))
		{
			return false;
		}
		for(size_t b=1;b<Size;b++)
		{
			if(!IsInsideLetter(Text[At+b]))
			{
				return false;
			}
		}

		//Written with too many bytes, half of a UTF-16 pair, or above the last letter
		const uint8_t Second=Size>1?Text[At+1]:0;
		if(((First==0xe0)&&(Second<0xa0))||((First==0xed)&&(Second>=0xa0))
			||((First==0xf0)&&(Second<0x90))||((First==0xf4)&&(Second>=0x90)))
		{
			return false;
		}
		At+=Size;
	}
	return true;
}

std::string ToUtf8(const std::string& Text)
{
	//From 0x80 to 0x9f. A question mark for the five that mean nothing
	const char* const SPECIAL[]={
		"€","?","‚","ƒ","„","…","†","‡","ˆ","‰","Š","‹","Œ","?","Ž","?",
		"?","‘","’","“","”","•","–","—","˜","™","š","›","œ","?","ž","Ÿ",
	};
	if(IsUtf8(Text))
	{
		return Text;
	}
	std::string Converted;
	for(const char c: Text)
	{
		const uint8_t Letter=c;
		if(Letter<0x80)
		{
			Converted+=c;
		}
		else if(Letter<0xa0)
		{
			Converted+=SPECIAL[Letter-0x80];
		}
		else
		{
			Converted+={char(0xc0|(Letter>>6)),char(0x80|(Letter&0x3f))};
		}
	}
	return Converted;
}

size_t CountLetters(const char* szText)
{
	size_t Count=0;
	for(;*szText!='\0';szText++)
	{
		Count+=!IsInsideLetter(*szText);
	}
	return Count;
}

bool IsSameName(const std::string& A,const std::string& B)
{
	const auto IsSame=[](unsigned char a,unsigned char b) {return tolower(a)==tolower(b);};
	return std::equal(A.begin(),A.end(),B.begin(),B.end(),IsSame);
}

bool IsPathPart(const std::string& Part)
{
	//Also refuses "." and ".."
	if(!IsUtf8(Part)||Part.empty()||(Part.back()=='.')||(Part.back()==' '))
	{
		return false;
	}
	for(const char c: Part)
	{
		if((uint8_t(c)<' ')||(strchr("\\/:*?\"<>|",c)!=NULL))
		{
			return false;
		}
	}

	//Windows opens a device for "con", and also for "con.bmp" and "con .bmp"
	std::string Base=Part.substr(0,Part.find('.'));
	while(!Base.empty()&&(Base.back()==' '))
	{
		Base.pop_back();
	}
	for(const char* szDevice: {"con","prn","aux","nul","conin$","conout$"})
	{
		if(IsSameName(Base,szDevice))
		{
			return false;
		}
	}
	//com1, lpt1... and with a small 1, which has two bytes
	const std::string Port=Base.substr(0,3),Number=Base.substr(Port.size());
	const bool IsNumber=(CountLetters(Number.c_str())==1)&&!isalpha((unsigned char)Number[0]);
	return !IsNumber||(!IsSameName(Port,"com")&&!IsSameName(Port,"lpt"));
}

//An accent that is a letter of its own, from U+0300 to U+036F
static bool IsAccent(uint8_t First,uint8_t Second)
{
	return ((First==0xcc)&&IsInsideLetter(Second))||((First==0xcd)&&(Second>=0x80)&&(Second<0xb0));
}

std::vector<size_t> LetterEdges(const std::string& Text)
{
	std::vector<size_t> Edges={0};
	for(size_t At=1;At<Text.size();At++)
	{
		const char Next=At+1<Text.size()?Text[At+1]:'\0';
		if(!IsInsideLetter(Text[At])&&!IsAccent(Text[At],Next))
		{
			Edges.push_back(At);
		}
	}
	if(!Text.empty())
	{
		Edges.push_back(Text.size());
	}
	return Edges;
}

//Where the last letter starts
static size_t LastLetter(const char* szText)
{
	size_t At=strlen(szText);
	while((At>0)&&IsInsideLetter(szText[At-1]))
	{
		At--;
	}
	return At>0?At-1:0;
}

void DropLastLetter(char* szText)
{
	szText[LastLetter(szText)]='\0';
}

void DropCutLetter(char* szText)
{
	const size_t Last=LastLetter(szText);
	if(LetterSize(szText[Last])>strlen(szText+Last))
	{
		szText[Last]='\0';
	}
}

void CopyText(char* szTo,size_t Size,const char* szFrom)
{
	const size_t Length=strnlen(szFrom,Size-1);
	memmove(szTo,szFrom,Length);
	szTo[Length]='\0';
	DropCutLetter(szTo);
}
