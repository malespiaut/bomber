#include "ui/controlview.h"
#include "platform/drawing.h"
#include "ui/textline.h"

const uint32_t BACKGROUND=0x8ca0a0;
const uint32_t BLACK=0x000000;
const uint32_t PLATE=0xc0c0c0; //What can be pushed
const uint32_t FIELD=0x500000; //What holds a value
const uint32_t FIELD_TEXT=0xffffff;
const int TITLE_TOP=8;

enum class Side
{
	Left,
	Middle
};

static void Fill(struct Area A,uint32_t Color)
{
	FillArea(A.Left,A.Top,A.Width,A.Height,Color);
}

static struct Area Shrink(struct Area A,int By)
{
	return {A.Left+By,A.Top+By,A.Width-2*By,A.Height-2*By};
}

static void Write(const std::string& Text,struct Area A,uint32_t Color,Side From)
{
	const std::string Line=FitText(Text,A.Width);
	const int Middle=A.Left+(From==Side::Left?GetTextWidth(Line)/2:A.Width/2);
	WriteText(Line,Middle,A.Top+(A.Height-GetTextSize().Height)/2,Color);
}

void DrawBackground(const std::string& Title)
{
	FillArea(0,0,PICTURE_WIDTH,PICTURE_HEIGHT,BACKGROUND);
	Write(Title,{0,TITLE_TOP,PICTURE_WIDTH,CONTROL_HEIGHT},BLACK,Side::Middle);
}

//Step: 1 for an arrow to the right, -1 to the left
static void DrawArrow(struct Area A,int Step)
{
	const int HALF=4;
	if(A.Width==0)
	{
		return;
	}
	Fill(A,PLATE);
	const int Middle=A.Left+A.Width/2,Line=A.Top+A.Height/2;
	for(int c=0;c<=HALF;c++)
	{
		FillArea(Middle+Step*(HALF/2-c),Line-c,1,2*c+1,BLACK);
	}
}

static void DrawCheck(struct Area A,bool IsOn)
{
	const int EDGE=5,PEN=2;
	Fill(A,FIELD);
	const struct Area Inside=Shrink(A,EDGE);
	for(int p=0;IsOn&&(p<Inside.Height);p++)
	{
		FillArea(Inside.Left+p,Inside.Top+p,PEN,1,FIELD_TEXT);
		FillArea(Inside.Left+Inside.Height-1-p,Inside.Top+p,PEN,1,FIELD_TEXT);
	}
}

static void DrawSlider(const struct Control& C)
{
	const int GROOVE=6;
	const struct Area A=ValueArea(C);
	FillArea(A.Left,A.Top+(A.Height-GROOVE)/2,A.Width,GROOVE,FIELD);
	const int Thumb=ThumbPlace(A.Width,C.GetNumber()-C.Min,C.Max-C.Min);
	FillArea(A.Left+Thumb,A.Top,THUMB_SIZE,A.Height,PLATE);
}

static void DrawList(const struct Control& C)
{
	const struct Area Text=ValueArea(C),Bar=BarArea(C);
	const int Selected=C.GetNumber(),NbShown=CountShown(C),NbLines=C.Lines.size();
	Fill(C.Place,FIELD);
	for(int l=0;(l<NbShown)&&(C.FirstLine+l<NbLines);l++)
	{
		const struct Area Line={Text.Left,Text.Top+l*LINE_HEIGHT,Text.Width,LINE_HEIGHT};
		const bool IsSelected=C.FirstLine+l==Selected;
		if(IsSelected)
		{
			Fill(Line,PLATE);
		}
		Write(C.Lines[C.FirstLine+l],Line,IsSelected?BLACK:FIELD_TEXT,Side::Left);
	}
	if(Bar.Width>0)
	{
		FillArea(Bar.Left,Bar.Top+ThumbPlace(Bar.Height,Selected,NbLines-1),Bar.Width,THUMB_SIZE,PLATE);
	}
}

static std::string ValueText(const struct Control& C)
{
	switch(C.Type)
	{
	case ControlType::TextField: return C.GetText();
	case ControlType::NumberField: return std::to_string(C.GetNumber());
	default: break;
	}
	const int Line=C.GetNumber();
	return (Line>=0)&&(Line<(int)C.Lines.size())?C.Lines[Line]:"";
}

//The box on the right of the label, without the value
static void DrawBox(const struct Control& C)
{
	Fill({C.Place.Left+C.LabelWidth,C.Place.Top,C.Place.Width-C.LabelWidth,C.Place.Height},FIELD);
	DrawArrow(LessArea(C),-1);
	DrawArrow(MoreArea(C),1);
}

void DrawControl(const struct Control& C)
{
	switch(C.Type)
	{
	case ControlType::Text:
		Write(C.GetText(),ValueArea(C),BLACK,Side::Left);
		return;

	case ControlType::Button:
		Fill(C.Place,PLATE);
		Write(C.Label,LabelArea(C),BLACK,Side::Middle);
		return;

	case ControlType::CheckBox:
		DrawCheck(ValueArea(C),C.GetNumber()!=0);
		break;

	case ControlType::Slider:
		DrawSlider(C);
		break;

	case ControlType::List:
		DrawList(C);
		return;

	default:
		DrawBox(C);
		Write(ValueText(C),ValueArea(C),FIELD_TEXT,C.Type==ControlType::TextField?Side::Left:Side::Middle);
		break;
	}
	Write(C.Label,LabelArea(C),BLACK,Side::Left);
}

static void DrawTypedText(const struct Control& C,const struct TypedText& Typed)
{
	const int PEN=1,EDGE=2;
	const struct Area A=ValueArea(C);
	const struct ShownText Shown=FindShown(Typed,A.Width);
	const std::string Text=Typed.Text.substr(Shown.First,Shown.Size);
	const int Width=GetTextWidth(Text);
	const int Left=C.Type==ControlType::TextField?A.Left:A.Left+(A.Width-Width)/2;
	const struct Area Line={Left,A.Top+EDGE,Width,A.Height-2*EDGE};
	DrawBox(C);
	if(Typed.IsAllMarked)
	{
		Fill(Line,PLATE);
	}
	Write(Text,Line,Typed.IsAllMarked?BLACK:FIELD_TEXT,Side::Left);
	const int Cursor=GetTextWidth(Typed.Text.substr(Shown.First,Typed.Cursor-Shown.First));
	FillArea(Left+Cursor,Line.Top,PEN,Line.Height,SELECTED_COLOR);
}

void DrawSelected(const struct Control& C,const struct TypedText& Typed)
{
	for(int e=1;e<=FRAME_WIDTH;e++)
	{
		const struct Area A=Shrink(C.Place,-e);
		FillArea(A.Left,A.Top,A.Width,1,SELECTED_COLOR);
		FillArea(A.Left,A.Top+A.Height-1,A.Width,1,SELECTED_COLOR);
		FillArea(A.Left,A.Top,1,A.Height,SELECTED_COLOR);
		FillArea(A.Left+A.Width-1,A.Top,1,A.Height,SELECTED_COLOR);
	}
	DrawControl(C);
	if((C.Type==ControlType::TextField)||(C.Type==ControlType::NumberField))
	{
		DrawTypedText(C,Typed);
	}
}
