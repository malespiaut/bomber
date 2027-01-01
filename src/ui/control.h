#ifndef _UI_CONTROL_H_
#define _UI_CONTROL_H_
#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "core/text.h"

//What a screen of the menus is made of: data only. ui/menu.h moves through it
const int CONTROL_HEIGHT=20;
const int ROW_HEIGHT=24; //From a control to the next one below
const int LINE_HEIGHT=16; //Of the lines of a list

enum class ControlType
{
	Text, //Only to read
	Button,
	CheckBox,
	Choice,
	Slider,
	List,
	TextField,
	NumberField
};

struct Area
{
	int Left,Top,Width,Height;
};

struct Control
{
	ControlType Type;
	struct Area Place;
	std::function<bool(void)> IsShown; //Always, without it. The selected control must stay in view
	int LabelWidth; //The value is on the right of it
	std::string Label;
	std::function<void(void)> Act; //Of a button. In a list or a field: of Enter, and of a double click
	std::vector<std::string> Lines; //Of a choice or a list

	//The value: a number from 0 for a check box, a choice or a list, a text for a text field
	std::function<int(void)> GetNumber;
	std::function<void(int)> SetNumber;
	std::function<std::string(void)> GetText; //Also what a Text shows: it can change
	std::function<void(const std::string&)> SetText;
	int Min,Max; //Of a slider
	size_t MaxBytes; //Of what is typed

	int FirstLine; //In view in a list

	//Of a text or the lines of a list: where each column ends, from the left of the control. They are in the same
	//place in both, so that a text can be the head of a table. A tab in a line starts the next column
	std::vector<int> Columns;
};

struct Slot
{
	int Left,Top,Width;
	int LabelWidth=0;
};

const int MAX_NUMBER=999999999; //In a field

//Value must live as long as the control. Another number than the type can hold becomes the nearest one
template<class T> void BindNumber(struct Control& C,T& Value)
{
	C.GetNumber=[&Value](void) {return (int)std::clamp<long long>(Value,-MAX_NUMBER,MAX_NUMBER);};
	C.SetNumber=[&Value](int Number) {Value=(T)std::clamp<long long>(Number,std::numeric_limits<T>::min(),std::numeric_limits<T>::max());};
}

struct Control MakeControl(ControlType Type,struct Slot S,const std::string& Label);
struct Control MakeText(struct Slot S,const std::string& Text);
struct Control MakeText(struct Slot S,std::function<std::string(void)> GetText);
struct Control MakeLongText(struct Slot S,int NbLines,const std::string& Text); //Goes on in the next line where it has no room
struct Control MakeButton(struct Slot S,const std::string& Label,std::function<void(void)> Act);

template<class T> struct Control MakeCheckBox(struct Slot S,const std::string& Label,T& Value)
{
	struct Control C=MakeControl(ControlType::CheckBox,S,Label);
	BindNumber(C,Value);
	return C;
}

template<class T> struct Control MakeChoice(struct Slot S,const std::string& Label,const std::vector<std::string>& Lines,T& Value)
{
	struct Control C=MakeControl(ControlType::Choice,S,Label);
	C.Lines=Lines;
	BindNumber(C,Value);
	return C;
}

template<class T> struct Control MakeSlider(struct Slot S,const std::string& Label,int Min,int Max,T& Value)
{
	struct Control C=MakeControl(ControlType::Slider,S,Label);
	C.Min=Min;
	C.Max=Max;
	BindNumber(C,Value);
	return C;
}

//NbShown: how many lines are in view. Another value than a line: none is selected
template<class T> struct Control MakeList(struct Slot S,int NbShown,const std::vector<std::string>& Lines,T& Value)
{
	const int EDGES=4;
	struct Control C=MakeControl(ControlType::List,S,"");
	C.Place.Height=NbShown*LINE_HEIGHT+EDGES;
	C.Lines=Lines;
	BindNumber(C,Value);
	return C;
}

template<size_t Size> struct Control MakeTextField(struct Slot S,const std::string& Label,char (&Value)[Size])
{
	struct Control C=MakeControl(ControlType::TextField,S,Label);
	C.MaxBytes=Size-1;
	C.GetText=[&Value](void) {return std::string(Value);};
	C.SetText=[&Value](const std::string& Text) {CopyText(Value,Size,Text.c_str());};
	return C;
}

template<class T> struct Control MakeNumberField(struct Slot S,const std::string& Label,T& Value)
{
	struct Control C=MakeControl(ControlType::NumberField,S,Label);
	C.MaxBytes=std::min<size_t>(std::numeric_limits<T>::digits10+1,std::to_string(MAX_NUMBER).size());
	BindNumber(C,Value);
	return C;
}

//Gives each value of the first controls to those of the second ones. Both have the same order
void CopyValues(const std::vector<Control>& From,const std::vector<Control>& To);

//Where its parts are: the menu and the drawing agree on them
struct Area TitleArea(void); //Of a screen
struct Area LabelArea(const struct Control& C); //Without width if it has none
struct Area ValueArea(const struct Control& C); //Of the text or the lines in it, or the whole slider
struct Area LessArea(const struct Control& C); //The arrow on the left of a choice or a number
struct Area MoreArea(const struct Control& C);
struct Area BarArea(const struct Control& C); //Of a list, when some of its lines are out of view
bool IsInside(struct Area A,int X,int Y);
bool IsInView(const struct Control& C);
std::vector<std::string> SplitCells(const std::string& Line);
struct Area CellArea(const struct Control& C,struct Area Line,int Number); //From 0 on the left
int CountShown(const struct Control& C); //Lines of a list or a text

//The thumb of a slider or a bar with this length, for a number from 0 to Max
const int THUMB_SIZE=10;
int ThumbPlace(int Length,int Number,int Max);
int ThumbNumber(int Length,int At,int Max); //The number whose thumb has its middle nearest to At
#endif
