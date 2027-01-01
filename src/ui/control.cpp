#include "ui/control.h"

const int MARGIN=4; //Beside a text
const int ARROW_WIDTH=16;
const int BAR_WIDTH=14;

struct Control MakeControl(ControlType Type,struct Slot S,const std::string& Label)
{
	struct Control C={};
	C.Type=Type;
	C.Place={S.Left,S.Top,S.Width,CONTROL_HEIGHT};
	C.LabelWidth=S.LabelWidth;
	C.Label=Label;
	return C;
}

struct Control MakeText(struct Slot S,const std::string& Text)
{
	return MakeText(S,[Text](void) {return Text;});
}

struct Control MakeText(struct Slot S,std::function<std::string(void)> GetText)
{
	struct Control C=MakeControl(ControlType::Text,S,"");
	C.GetText=GetText;
	return C;
}

struct Control MakeLongText(struct Slot S,int NbLines,const std::string& Text)
{
	struct Control C=MakeText(S,Text);
	C.Place.Height=NbLines*LINE_HEIGHT;
	return C;
}

struct Control MakeButton(struct Slot S,const std::string& Label,std::function<void(void)> Act)
{
	struct Control C=MakeControl(ControlType::Button,S,Label);
	C.Act=Act;
	return C;
}

void CopyValues(const std::vector<Control>& From,const std::vector<Control>& To)
{
	for(size_t c=0;c<From.size();c++)
	{
		if(From[c].GetNumber)
		{
			To[c].SetNumber(From[c].GetNumber());
		}
	}
}

static struct Area Narrow(struct Area A,int Left,int Right)
{
	return {A.Left+Left,A.Top,std::max(A.Width-Left-Right,0),A.Height};
}

static bool HasArrows(const struct Control& C)
{
	return (C.Type==ControlType::Choice)||(C.Type==ControlType::NumberField);
}

//All that is on the right of the label
static struct Area Box(const struct Control& C)
{
	return Narrow(C.Place,C.LabelWidth,0);
}

//On the wall at the top
struct Area TitleArea(void)
{
	return {128,5,384,22};
}

struct Area LabelArea(const struct Control& C)
{
	switch(C.Type)
	{
	case ControlType::Text: return {C.Place.Left,C.Place.Top,0,C.Place.Height};
	case ControlType::Button: return Narrow(C.Place,MARGIN,MARGIN);
	case ControlType::CheckBox: return Narrow(C.Place,C.Place.Height+MARGIN,0);
	default: return {C.Place.Left,C.Place.Top,std::max(C.LabelWidth-MARGIN,0),C.Place.Height};
	}
}

struct Area ValueArea(const struct Control& C)
{
	switch(C.Type)
	{
	case ControlType::CheckBox: return {C.Place.Left,C.Place.Top,C.Place.Height,C.Place.Height};
	case ControlType::Text: return C.Place;
	case ControlType::Slider: return Box(C);
	case ControlType::List:
	{
		const int Height=CountShown(C)*LINE_HEIGHT;
		const struct Area A=Narrow(C.Place,MARGIN,MARGIN+BarArea(C).Width);
		return {A.Left,A.Top+(A.Height-Height)/2,A.Width,Height};
	}
	default: break;
	}
	return HasArrows(C)?Narrow(Box(C),ARROW_WIDTH+MARGIN,ARROW_WIDTH+MARGIN):Narrow(Box(C),MARGIN,MARGIN);
}

struct Area LessArea(const struct Control& C)
{
	const struct Area B=Box(C);
	return {B.Left,B.Top,HasArrows(C)?ARROW_WIDTH:0,B.Height};
}

struct Area MoreArea(const struct Control& C)
{
	const struct Area B=Box(C);
	const int Width=HasArrows(C)?ARROW_WIDTH:0;
	return {B.Left+B.Width-Width,B.Top,Width,B.Height};
}

struct Area BarArea(const struct Control& C)
{
	const int Width=(int)C.Lines.size()>CountShown(C)?BAR_WIDTH:0;
	return Narrow(C.Place,C.Place.Width-Width,0);
}

bool IsInside(struct Area A,int X,int Y)
{
	return (X>=A.Left)&&(X<A.Left+A.Width)&&(Y>=A.Top)&&(Y<A.Top+A.Height);
}

bool IsInView(const struct Control& C)
{
	return !C.IsShown||C.IsShown();
}

std::vector<std::string> SplitCells(const std::string& Line)
{
	std::vector<std::string> Cells;
	for(size_t Start=0;Start<=Line.size();)
	{
		const size_t End=std::min(Line.find('\t',Start),Line.size());
		Cells.push_back(Line.substr(Start,End-Start));
		Start=End+1;
	}
	return Cells;
}

struct Area CellArea(const struct Control& C,struct Area Line,int Number)
{
	const int From=(Number>0?C.Columns[Number-1]:0)+MARGIN;
	return {C.Place.Left+From,Line.Top,C.Columns[Number]-From,Line.Height};
}

int CountShown(const struct Control& C)
{
	return C.Place.Height/LINE_HEIGHT;
}

int ThumbPlace(int Length,int Number,int Max)
{
	return Max>0?(Length-THUMB_SIZE)*std::clamp(Number,0,Max)/Max:0;
}

int ThumbNumber(int Length,int At,int Max)
{
	const int Room=Length-THUMB_SIZE;
	return std::clamp(((At-THUMB_SIZE/2)*Max+Room/2)/Room,0,Max);
}
