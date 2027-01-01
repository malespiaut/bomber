#include "ui/textline.h"
#include "drawntext.h"
#include "lstrings.h"
#include "core/text.h"
#include <algorithm>

static const std::string MORE="…";
static const uint32_t RED=0x0000f0;
static const int MARGIN=4;

static void Setup(void)
{
	OpenWithFont();
	SetLanguage(Language::French);
}

static bool StartsWith(const std::string& Text,const std::string& Start)
{
	return Text.compare(0,Start.size(),Start)==0;
}

static bool EndsWith(const std::string& Text,const std::string& End)
{
	return (Text.size()>=End.size())&&(Text.compare(Text.size()-End.size(),End.size(),End)==0);
}

static void TestWholeText(void)
{
	const std::string NAME="Émilie";
	const int Width=GetTextWidth(NAME);
	CHECK(Width>0);
	CHECK(FitText(NAME,Width)==NAME);
	CHECK(FitText(NAME,Width-1)!=NAME);
	CHECK(FitText("",0).empty());
}

//As many letters as fit, whole ones only
static void TestCutText(void)
{
	for(const std::string& Text: LONG_NAMES)
	{
		const int Whole=GetTextWidth(Text),NbLetters=LetterEdges(Text).size()-1;
		const std::string Letter=Text.substr(0,LetterEdges(Text)[1]);
		for(int Width=GetTextWidth(MORE);Width<Whole;Width++)
		{
			for(const CutSide Side: {CutSide::End,CutSide::Start})
			{
				const std::string Short=FitText(Text,Width,Side);
				CHECK(IsUtf8(Short)&&(GetTextWidth(Short)<=Width));
				const std::string Kept=Side==CutSide::End?Short.substr(0,Short.size()-MORE.size()):Short.substr(MORE.size());
				CHECK(Side==CutSide::End?EndsWith(Short,MORE)&&StartsWith(Text,Kept):StartsWith(Short,MORE)&&EndsWith(Text,Kept));
				const int NbKept=LetterEdges(Kept).size()-1;
				CHECK((Kept==Repeat(Letter,NbKept))&&(NbKept<NbLetters));
				CHECK(GetTextWidth(Side==CutSide::End?Repeat(Letter,NbKept+1)+MORE:MORE+Repeat(Letter,NbKept+1))>Width);
			}
		}
	}
}

static void TestNoRoom(void)
{
	for(const CutSide Side: {CutSide::End,CutSide::Start})
	{
		CHECK(FitText("WWW",GetTextWidth(MORE),Side)==MORE);
		CHECK(FitText("WWW",GetTextWidth(MORE)-1,Side).empty());
		CHECK(FitText("WWW",0,Side).empty());
		CHECK(FitText("WWW",-5,Side).empty());
	}
}

static std::string Join(const std::vector<std::string>& Lines)
{
	std::string Text;
	for(const std::string& Line: Lines)
	{
		Text+=(Text.empty()?"":" ")+Line;
	}
	return Text;
}

//Nothing is lost at any width, and each line takes all words that it can
static void TestWrappedText(void)
{
	const std::string TEXT="Le fichier n'a pas pu être modifié : le dossier est peut-être protégé";
	const int Longest=GetTextWidth("peut-être"),Whole=GetTextWidth(TEXT);
	CHECK((WrapText(TEXT,Whole)==std::vector<std::string>{TEXT})&&WrapText("",100).empty());
	CHECK(WrapText(TEXT,Whole-1).size()==2);
	for(int Width=Longest;Width<Whole;Width++)
	{
		const std::vector<std::string> Lines=WrapText(TEXT,Width);
		CHECK(Join(Lines)==TEXT);
		for(size_t l=0;l<Lines.size();l++)
		{
			CHECK(GetTextWidth(Lines[l])<=Width);
			const std::string Next=l+1<Lines.size()?Lines[l+1].substr(0,Lines[l+1].find(' ')):"";
			CHECK(Next.empty()||(GetTextWidth(Lines[l]+" "+Next)>Width));
		}
	}
}

static void TestWrappedLetters(void)
{
	for(const std::string& Word: LONG_NAMES)
	{
		for(const int Width: {-1,0,1,50,200})
		{
			std::string All;
			for(const std::string& Line: WrapText(Word,Width))
			{
				CHECK(IsUtf8(Line)&&((GetTextWidth(Line)<=Width)||(LetterEdges(Line).size()==2)));
				All+=Line;
			}
			CHECK(All==Word);
		}
	}
	for(const char* szText: {" "," a","a ","  a  b  "})
	{
		for(const int Width: {0,10,100})
		{
			CHECK(WrapText(szText,Width).size()<=strlen(szText));
		}
	}
}

//Without a font nothing is written
static void TestNoFont(void)
{
	CloseDrawing();
	CHECK((GetTextWidth("text")==0)&&(FitText("text",1)=="text"));
	DrawMessage("text",10,RED);
	DrawTyped("text",RED);
}

struct Area
{
	int Left,Top,Right,Bottom; //Of what is not DARK. Left is above Right when there is nothing
};

static struct Area FindDrawn(void)
{
	struct Area A={PICTURE_WIDTH,PICTURE_HEIGHT,0,0};
	for(int y=0;y<PICTURE_HEIGHT;y++)
	{
		for(int x=0;x<PICTURE_WIDTH;x++)
		{
			if(ColorAt(x,y)!=DARK)
			{
				A={std::min(A.Left,x),std::min(A.Top,y),std::max(A.Right,x),std::max(A.Bottom,y)};
			}
		}
	}
	return A;
}

static bool IsInMiddle(struct Area A)
{
	return (A.Left>=MARGIN-1)&&(A.Right<=PICTURE_WIDTH-MARGIN)&&(abs(A.Left+A.Right-PICTURE_WIDTH)<=4);
}

//A message holds up to BMAX_PATH-1 bytes, whoever sends it
static void TestLongMessages(void)
{
	const int TOP=240,HEIGHT=GetTextSize().Height;
	for(const std::string& Name: LONG_NAMES)
	{
		std::string Text=Name+": ";
		while(Text.size()<size_t(BMAX_PATH))
		{
			Text+=Name;
		}
		char szText[BMAX_PATH];
		CopyText(szText,BMAX_PATH,Text.c_str());

		const int Least=std::min(GetTextWidth(szText),PICTURE_WIDTH-2*MARGIN)-30;
		Erase();
		DrawMessage(szText,TOP,RED);
		const struct Area Message=FindDrawn();
		CHECK(IsInMiddle(Message)&&(Message.Right-Message.Left>Least));
		CHECK((Message.Top>=TOP-1)&&(Message.Bottom<TOP+HEIGHT));

		Erase();
		DrawTyped(szText,RED);
		const struct Area Typed=FindDrawn();
		CHECK(IsInMiddle(Typed)&&(Typed.Right-Typed.Left>Least));
		CHECK(Typed.Top>=PICTURE_HEIGHT-HEIGHT-1);
	}
}

//Many accents on one letter, only to disturb the others
static void TestTowerOfAccents(void)
{
	const int TOP=240;
	DrawMessage("W"+Repeat("\u0301",40),TOP,RED);
	const struct Area Message=FindDrawn();
	CHECK((Message.Top>=TOP-1)&&(Message.Bottom<TOP+GetTextSize().Height));
}

static std::string TakePicture(void)
{
	return std::string((const char*)GetPicture(),PICTURE_WIDTH*PICTURE_HEIGHT*sizeof(uint32_t));
}

//The player must see the letter that he types, also in a long line
static void TestTypedEnd(void)
{
	const std::string Line="name: "+Repeat("Wi",60);
	DrawTyped(Line+"a",RED);
	const std::string Before=TakePicture();
	Erase();
	DrawTyped(Line+"b",RED);
	CHECK(TakePicture()!=Before);
}

//The game writes these over the match, the longest countdown included
static void TestGameTexts(void)
{
	for(const Language L: {Language::French,Language::English})
	{
		SetLanguage(L);
		char szSeconds[BMAX_PATH];
		snprintf(szSeconds,sizeof(szSeconds),LSZ_ldSECS,4294967L);
		for(const char* szText: {LSZ_PAUSE,LSZ_DEMO,(const char*)szSeconds,LSZ_WAITMPRESET,LSZ_WAITRR,LSZ_RRRECEIVED,LSZ_SENDBLOCS,
			LSZ_SYNC,LSZ_SYNC1,LSZ_SYNC2,LSZ_ONERECEIVE,LSZ_FILERECEIVE,LSZ_DP_HOSTQUIT,LSZ_ENDSFORALL,LSZ_DP_SUCCESSRECON})
		{
			CHECK(FitText(szText,PICTURE_WIDTH-2*MARGIN)==szText);
			Erase();
			DrawMessage(szText,240,RED);
			CHECK(IsInMiddle(FindDrawn()));
		}
	}
}

int main(int argc,char** argv)
{
	InitChecks(argc,argv);

	RUN(TestWholeText);
	RUN(TestCutText);
	RUN(TestNoRoom);
	RUN(TestWrappedText);
	RUN(TestWrappedLetters);
	RUN(TestNoFont);
	RUN(TestLongMessages);
	RUN(TestTowerOfAccents);
	RUN(TestTypedEnd);
	RUN(TestGameTexts);

	CloseDrawing();
	printf("%d failed\n",NbFailed);
	return NbFailed!=0;
}
