#include "ui/textline.h"
#include "core/text.h"
#include "platform/drawing.h"
#include <algorithm>
#include <vector>

const int MIDDLE=PICTURE_WIDTH/2;
const int WIDEST=PICTURE_WIDTH-2*4; //A margin on each side

std::string FitText(const std::string& Text,int Width,CutSide Side)
{
	const std::string MORE="…";
	const auto Fits=[&](const std::string& Line) {return GetTextWidth(Line)<=Width;};
	if(Fits(Text))
	{
		return Text;
	}

	const std::vector<size_t> Edges=LetterEdges(Text);
	if(Side==CutSide::Start)
	{
		const auto First=std::partition_point(Edges.begin(),Edges.end(),[&](size_t Edge) {return !Fits(MORE+Text.substr(Edge));});
		return First!=Edges.end()?MORE+Text.substr(*First):"";
	}
	const auto TooFar=std::partition_point(Edges.begin(),Edges.end(),[&](size_t Edge) {return Fits(Text.substr(0,Edge)+MORE);});
	return TooFar!=Edges.begin()?Text.substr(0,*(TooFar-1))+MORE:"";
}

void DrawMessage(const std::string& Text,int Top,uint32_t Color)
{
	const uint32_t LIGHT=0xc8c8c8;
	const std::string Line=FitText(Text,WIDEST);
	WriteText(Line,MIDDLE,Top,LIGHT);
	WriteText(Line,MIDDLE-1,Top,LIGHT);
	WriteText(Line,MIDDLE,Top-1,LIGHT);
	WriteText(Line,MIDDLE-1,Top-1,Color);
}

void DrawTyped(const std::string& Text,uint32_t Color)
{
	const uint32_t BLACK=0;
	const std::string Line=FitText(Text,WIDEST,CutSide::Start);
	const int Top=PICTURE_HEIGHT-GetTextSize().Height;
	WriteText(Line,MIDDLE+1,Top-1,Color);
	WriteText(Line,MIDDLE,Top,BLACK);
}
