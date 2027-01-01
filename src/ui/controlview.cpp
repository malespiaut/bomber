#include "ui/controlview.h"
#include "core/game.h"
#include "platform/drawing.h"
#include "ui/matchview.h"
#include "ui/textline.h"

const uint32_t BLACK=0x000000;
const uint32_t PLATE=0xb4b4b4; //What can be pushed: grey as the walls
const uint32_t PLATE_LIGHT=0xe6e6e6,PLATE_DARK=0x505050;
const uint32_t FIELD=0x500000; //What holds a value: dark blue
const uint32_t FIELD_LIGHT=0xdcdcdc,FIELD_DARK=0x280000;
const uint32_t FIELD_TEXT=0xffffff;

enum class Relief
{
	Raised,
	Sunken
};

const int TITLE_MARGIN=8;

enum class Side
{
	Left,
	Middle,
	Right
};

static void Fill(struct Area A,uint32_t Color)
{
	FillArea(A.Left,A.Top,A.Width,A.Height,Color);
}

static struct Area Shrink(struct Area A,int By)
{
	return {A.Left+By,A.Top+By,A.Width-2*By,A.Height-2*By};
}

//The light comes from the top left, as on the walls
static void DrawPlate(struct Area A,Relief R)
{
	const bool IsRaised=R==Relief::Raised;
	Fill(A,IsRaised?PLATE_DARK:FIELD_LIGHT);
	FillArea(A.Left,A.Top,A.Width-1,A.Height-1,IsRaised?PLATE_LIGHT:FIELD_DARK);
	Fill(Shrink(A,1),IsRaised?PLATE:FIELD);
}

static void Write(const std::string& Text,struct Area A,uint32_t Color,Side From)
{
	const std::string Line=FitText(Text,A.Width);
	const int Width=GetTextWidth(Line);
	const int Left=From==Side::Left?0:From==Side::Right?A.Width-Width:A.Width/2-Width/2;
	WriteText(Line,A.Left+Left+Width/2,A.Top+(A.Height-GetTextSize().Height)/2,Color);
}

//The first column starts on the left, and numbers stand below each other
static void WriteRow(const struct Control& C,const std::string& Text,struct Area A,uint32_t Color)
{
	if(C.Columns.empty())
	{
		Write(Text,A,Color,Side::Left);
		return;
	}
	const std::vector<std::string> Cells=SplitCells(Text);
	for(size_t c=0;(c<Cells.size())&&(c<C.Columns.size());c++)
	{
		Write(Cells[c],CellArea(C,A,c),Color,c==0?Side::Left:Side::Right);
	}
}

//A board with walls around it
static Game MakeScene(void)
{
	Game G={};
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			const bool IsEdge=(x==0)||(y==0)||(x==BOARD_WIDTH-1)||(y==BOARD_HEIGHT-1);
			G.Tiles[x][y].Type=IsEdge?TILE_WALL:TILE_FLOOR;
			G.Tiles[x][y].FloorPicture=(3*x+7*y)%16;
		}
	}
	return G;
}

void DrawBackground(const std::string& Title)
{
	static const Game SCENE=MakeScene();
	DrawBoard(SCENE);
	if(!Title.empty())
	{
		const struct Area A=TitleArea();
		DrawPlate({A.Left-TITLE_MARGIN,A.Top,A.Width+2*TITLE_MARGIN,A.Height},Relief::Sunken);
		Write(Title,A,SELECTED_COLOR,Side::Middle);
	}
}

//Step: 1 for an arrow to the right, -1 to the left
static void DrawArrow(struct Area A,int Step)
{
	const int HALF=4;
	if(A.Width==0)
	{
		return;
	}
	DrawPlate(A,Relief::Raised);
	const int Middle=A.Left+A.Width/2,Line=A.Top+A.Height/2;
	for(int c=0;c<=HALF;c++)
	{
		FillArea(Middle+Step*(HALF/2-c),Line-c,1,2*c+1,BLACK);
	}
}

static void DrawCheck(struct Area A,bool IsOn)
{
	const int EDGE=5,PEN=2;
	DrawPlate(A,Relief::Sunken);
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
	DrawPlate({A.Left,A.Top+(A.Height-GROOVE)/2,A.Width,GROOVE},Relief::Sunken);
	const int Thumb=ThumbPlace(A.Width,C.GetNumber()-C.Min,C.Max-C.Min);
	DrawPlate({A.Left+Thumb,A.Top,THUMB_SIZE,A.Height},Relief::Raised);
}

static void DrawList(const struct Control& C)
{
	const struct Area Text=ValueArea(C),Bar=BarArea(C);
	const int Selected=C.GetNumber(),NbShown=CountShown(C),NbLines=C.Lines.size();
	DrawPlate(C.Place,Relief::Sunken);
	for(int l=0;(l<NbShown)&&(C.FirstLine+l<NbLines);l++)
	{
		const struct Area Line={Text.Left,Text.Top+l*LINE_HEIGHT,Text.Width,LINE_HEIGHT};
		const bool IsSelected=C.FirstLine+l==Selected;
		if(IsSelected)
		{
			Fill(Line,PLATE);
		}
		WriteRow(C,C.Lines[C.FirstLine+l],Line,IsSelected?BLACK:FIELD_TEXT);
	}
	if(Bar.Width>0)
	{
		Fill(Shrink(Bar,1),PLATE_DARK);
		DrawPlate({Bar.Left,Bar.Top+ThumbPlace(Bar.Height,Selected,NbLines-1),Bar.Width,THUMB_SIZE},Relief::Raised);
	}
}

static void DrawTextLines(const struct Control& C)
{
	const struct Area A=ValueArea(C);
	const int NbShown=CountShown(C);
	if(NbShown==1)
	{
		WriteRow(C,C.GetText(),A,BLACK);
		return;
	}
	const std::vector<std::string> Lines=WrapText(C.GetText(),A.Width);
	for(int l=0;(l<NbShown)&&(l<(int)Lines.size());l++)
	{
		Write(Lines[l],{A.Left,A.Top+l*LINE_HEIGHT,A.Width,LINE_HEIGHT},BLACK,Side::Left);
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
	DrawPlate({C.Place.Left+C.LabelWidth,C.Place.Top,C.Place.Width-C.LabelWidth,C.Place.Height},Relief::Sunken);
	DrawArrow(LessArea(C),-1);
	DrawArrow(MoreArea(C),1);
}

void DrawControl(const struct Control& C)
{
	switch(C.Type)
	{
	case ControlType::Text:
		DrawTextLines(C);
		return;

	case ControlType::Button:
		DrawPlate(C.Place,Relief::Raised);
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

static void DrawFrame(struct Area A,uint32_t Color)
{
	FillArea(A.Left,A.Top,A.Width,1,Color);
	FillArea(A.Left,A.Top+A.Height-1,A.Width,1,Color);
	FillArea(A.Left,A.Top,1,A.Height,Color);
	FillArea(A.Left+A.Width-1,A.Top,1,A.Height,Color);
}

struct Area FrameArea(const struct Control& C)
{
	const int GAP=2; //Beside the control: a label starts at its edge
	const struct Area Around={C.Place.Left-GAP,C.Place.Top,C.Place.Width+2*GAP,C.Place.Height};
	return Shrink(Around,-FRAME_WIDTH);
}

struct Area MarkerArea(const struct Control& C)
{
	const struct Area Frame=FrameArea(C);
	const int Middle=Frame.Top+std::min(Frame.Height,ROW_HEIGHT)/2;
	return {Frame.Left-SPRITE_SIZE,Middle-SPRITE_SIZE/2,SPRITE_SIZE,SPRITE_SIZE};
}

//A player looks at the control
static void DrawMarker(struct Area A)
{
	Bomber P={};
	P.InGame=true;
	P.Look=LOOK_RIGHT;
	P.X=float(A.Left+SPRITE_SIZE/2);
	P.Y=float(A.Top+SPRITE_SIZE/2);
	DrawPlayer(P,{false,false});
}

void DrawSelected(const struct Control& C,const struct TypedText& Typed)
{
	const struct Area Edge=FrameArea(C);
	DrawFrame(Edge,BLACK); //Yellow alone is hard to see on the floor
	for(int e=1;e<FRAME_WIDTH;e++)
	{
		DrawFrame(Shrink(Edge,e),SELECTED_COLOR);
	}
	DrawMarker(MarkerArea(C));
	DrawControl(C);
	if((C.Type==ControlType::TextField)||(C.Type==ControlType::NumberField))
	{
		DrawTypedText(C,Typed);
	}
}
