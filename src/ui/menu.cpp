#include "ui/menu.h"
#include "core/keyboard.h"
#include "lstrings.h"
#include "platform/drawing.h"
#include "ui/controlview.h"
#include <chrono>

static bool CanSelect(const struct Control& C)
{
	return (C.Type!=ControlType::Text)&&IsInView(C);
}

static bool IsField(const struct Control& C)
{
	return (C.Type==ControlType::TextField)||(C.Type==ControlType::NumberField);
}

void Menu::Open(struct Screen New)
{
	HasClosedWindow=false;
	Screens.push_back({New,-1,{},false,false,0});
	SelectNext(1);
}

void Menu::Close(void)
{
	Screens.pop_back();
}

//Of the last screen. NULL if there is none
struct Control* Menu::Selected(void)
{
	struct OpenScreen& S=Screens.back();
	return S.Selected>=0?&S.Data.Controls[S.Selected]:NULL;
}

//Again after each change: the value can be another one than was asked for
void Menu::ReadValue(void)
{
	const struct Control* const pControl=Selected();
	if((pControl!=NULL)&&IsField(*pControl))
	{
		Screens.back().Typed=StartTyping(pControl->Type==ControlType::TextField?pControl->GetText():std::to_string(pControl->GetNumber()));
	}
}

void Menu::CallChanged(void)
{
	const struct Screen& S=Screens.back().Data;
	if(S.Changed)
	{
		S.Changed();
	}
}

void Menu::SetNumber(struct Control& C,int Number)
{
	C.SetNumber(Number);
	CallChanged();
}

//A number counts when the player is done with it: 1 may be the start of 15
void Menu::Leave(void)
{
	struct Control* const pControl=Selected();
	if((pControl==NULL)||(pControl->Type!=ControlType::NumberField))
	{
		return;
	}
	const std::string Typed=Screens.back().Typed.Text;
	const bool HasDigits=Typed.find_first_of("0123456789")!=std::string::npos; //A sign can stay alone
	if(HasDigits&&(Typed!=std::to_string(pControl->GetNumber())))
	{
		SetNumber(*pControl,std::stoi(Typed));
	}
}

void Menu::Select(int Index)
{
	struct OpenScreen& S=Screens.back();
	if(Index==S.Selected)
	{
		return;
	}
	Leave();
	S.Selected=Index;
	S.IsControlHeld=S.IsBarHeld=false;
	ReadValue();
}

void Menu::SelectNext(int Step)
{
	const std::vector<Control>& Controls=Screens.back().Data.Controls;
	const int Count=Controls.size();
	int Index=Screens.back().Selected;
	for(int c=0;c<Count;c++)
	{
		Index=Index<0?(Step>0?0:Count-1):(Index+Step+Count)%Count;
		if(CanSelect(Controls[Index]))
		{
			Select(Index);
			return;
		}
	}
}

//Of a value that has an order. A choice starts again after its last line
void Menu::AddTo(struct Control& C,int Steps)
{
	Leave();
	const int Last=(int)C.Lines.size()-1,Now=C.GetNumber();
	switch(C.Type)
	{
	case ControlType::Choice:
		if(Last>=0)
		{
			SetNumber(C,(std::clamp(Now,0,Last)+Steps+Last+1)%(Last+1));
		}
		break;

	case ControlType::Slider:
		SetNumber(C,std::clamp(Now+Steps*std::max((C.Max-C.Min)/20,1),C.Min,C.Max));
		break;

	case ControlType::List:
		if(Last>=0)
		{
			SetNumber(C,std::clamp(Now+Steps,0,Last));
		}
		break;

	case ControlType::NumberField:
		SetNumber(C,std::clamp(Now+Steps,-MAX_NUMBER,MAX_NUMBER));
		break;

	default:
		break;
	}
}

void Menu::Type(std::function<void(struct TypedText&)> Edit)
{
	struct OpenScreen& S=Screens.back();
	struct Control* const pControl=Selected();
	if((pControl==NULL)||!IsField(*pControl))
	{
		return;
	}
	Edit(S.Typed);
	if((pControl->Type==ControlType::TextField)&&(pControl->GetText()!=S.Typed.Text))
	{
		pControl->SetText(S.Typed.Text);
		CallChanged();
	}
}

void Menu::Insert(const std::string& Text)
{
	const struct Control* const pControl=Selected();
	if(pControl==NULL)
	{
		return;
	}
	std::string Allowed=Text;
	if(pControl->Type==ControlType::NumberField)
	{
		Allowed.erase(std::remove_if(Allowed.begin(),Allowed.end(),[](char c) {return (c<'0')||(c>'9');}),Allowed.end());
	}
	const size_t MaxBytes=pControl->MaxBytes;
	Type([&](struct TypedText& T) {InsertText(T,Allowed,MaxBytes);});
}

//It can close the screen that holds it
void Menu::Act(struct Control& C)
{
	const std::function<void(void)> Copy=C.Act;
	Copy();
}

void Menu::UseEnter(void)
{
	struct Control* const pControl=Selected();
	if(pControl==NULL)
	{
		return;
	}
	if((pControl->Type==ControlType::CheckBox)||(pControl->Type==ControlType::Choice))
	{
		UseSpace();
		return;
	}
	Leave();
	ReadValue();
	if(pControl->Act)
	{
		Act(*pControl);
	}
	else
	{
		SelectNext(1);
	}
}

void Menu::UseSpace(void)
{
	struct Control* const pControl=Selected();
	if(pControl==NULL)
	{
		return;
	}
	switch(pControl->Type)
	{
	case ControlType::Button:
		Act(*pControl);
		break;

	case ControlType::CheckBox:
		SetNumber(*pControl,pControl->GetNumber()==0);
		break;

	case ControlType::Choice:
		AddTo(*pControl,1);
		break;

	default: //A field gets it as a letter
		break;
	}
}

void Menu::UseKey(MenuKey Key)
{
	struct Control* const pControl=Selected();
	if(pControl==NULL)
	{
		return;
	}
	const ControlType Kind=pControl->Type;
	const bool IsList=Kind==ControlType::List,IsText=Kind==ControlType::TextField;
	const bool HasSteps=(Kind==ControlType::Choice)||(Kind==ControlType::Slider)||(Kind==ControlType::NumberField);
	const int Page=CountShown(*pControl),All=pControl->Lines.size();
	const auto Move=[&](int Step)
	{
		if(HasSteps)
		{
			AddTo(*pControl,Step);
			ReadValue();
		}
		else if(IsText)
		{
			Type(Step<0?MoveLeft:MoveRight);
		}
		else
		{
			SelectNext(Step);
		}
	};
	const auto Jump=[&](int Lines)
	{
		if(IsList)
		{
			AddTo(*pControl,Lines);
		}
	};

	switch(Key)
	{
	case MenuKey::Next: SelectNext(1); break;
	case MenuKey::Previous: SelectNext(-1); break;
	case MenuKey::Up: IsList?Jump(-1):SelectNext(-1); break;
	case MenuKey::Down: IsList?Jump(1):SelectNext(1); break;
	case MenuKey::Left: Move(-1); break;
	case MenuKey::Right: Move(1); break;
	case MenuKey::PageUp: Jump(-Page); break;
	case MenuKey::PageDown: Jump(Page); break;
	case MenuKey::Home:
		Jump(-All);
		Type([](struct TypedText& T) {MoveTo(T,0);});
		break;
	case MenuKey::End:
		Jump(All);
		Type([](struct TypedText& T) {MoveTo(T,T.Text.size());});
		break;
	case MenuKey::Delete: Type(EraseAfter); break;
	case MenuKey::MarkAll: Type([](struct TypedText& T) {T=StartTyping(T.Text);}); break;
	case MenuKey::None: break;
	}
}

//The first click of a double click selects the line
void Menu::PressLine(struct Control& C,const WindowEvent& E)
{
	const int Row=std::clamp((E.Y-ValueArea(C).Top)/LINE_HEIGHT,0,CountShown(C)-1),Line=C.FirstLine+Row;
	if(Line>=(int)C.Lines.size())
	{
		return;
	}
	if(Line!=C.GetNumber())
	{
		SetNumber(C,Line);
	}
	else if((E.Number==2)&&C.Act)
	{
		Act(C);
	}
}

void Menu::PressMouse(const WindowEvent& E)
{
	struct OpenScreen& S=Screens.back();
	int Index=S.Data.Controls.size()-1;
	while((Index>=0)&&(!CanSelect(S.Data.Controls[Index])||!IsInside(S.Data.Controls[Index].Place,E.X,E.Y)))
	{
		Index--;
	}
	if(Index<0)
	{
		return;
	}
	const bool IsNew=Index!=S.Selected;
	Select(Index);

	struct Control& C=S.Data.Controls[Index];
	S.IsControlHeld=true; //Until the button goes up
	S.IsBarHeld=IsInside(BarArea(C),E.X,E.Y);
	switch(C.Type)
	{
	case ControlType::Button:
	case ControlType::CheckBox:
		UseSpace(); //The screen can be gone now
		return;

	case ControlType::Choice:
		AddTo(C,IsInside(LessArea(C),E.X,E.Y)?-1:1);
		break;

	case ControlType::NumberField:
		HoldMouse({WindowEventType::MouseHeld,"",0,E.X,E.Y});
		break;

	case ControlType::TextField:
	{
		const struct Area A=ValueArea(C);
		Type([&](struct TypedText& T)
		{
			if(IsNew)
			{
				MoveTo(T,0); //The start was in view when he clicked
			}
			MoveTo(T,FindCursor(T,A.Width,E.X-A.Left));
		});
		break;
	}

	case ControlType::Slider:
		HoldMouse({WindowEventType::MouseMoved,"",0,E.X,E.Y});
		break;

	case ControlType::List:
		if(S.IsBarHeld)
		{
			HoldMouse({WindowEventType::MouseMoved,"",0,E.X,E.Y});
		}
		else
		{
			PressLine(C,E);
		}
		break;

	default:
		break;
	}
}

//While the button is down: a slider and a bar follow the mouse, an arrow of a number repeats
void Menu::HoldMouse(const WindowEvent& E)
{
	struct OpenScreen& S=Screens.back();
	if(!S.IsControlHeld)
	{
		return;
	}
	struct Control& C=*Selected();
	const bool IsMoved=E.Type==WindowEventType::MouseMoved;
	if(IsMoved&&(C.Type==ControlType::Slider))
	{
		const struct Area A=ValueArea(C);
		SetNumber(C,C.Min+ThumbNumber(A.Width,E.X-A.Left,C.Max-C.Min));
	}
	if(IsMoved&&S.IsBarHeld)
	{
		const struct Area A=BarArea(C);
		SetNumber(C,ThumbNumber(A.Height,E.Y-A.Top,(int)C.Lines.size()-1));
	}
	if(!IsMoved&&(C.Type==ControlType::NumberField))
	{
		const int Step=IsInside(MoreArea(C),E.X,E.Y)-IsInside(LessArea(C),E.X,E.Y);
		if(Step!=0)
		{
			AddTo(C,Step);
			ReadValue();
		}
	}
}

void Menu::TurnWheel(const WindowEvent& E)
{
	struct OpenScreen& S=Screens.back();
	for(size_t c=0;c<S.Data.Controls.size();c++)
	{
		struct Control& C=S.Data.Controls[c];
		if((C.Type==ControlType::List)&&IsInView(C)&&IsInside(C.Place,E.X,E.Y))
		{
			Select(c);
			AddTo(C,E.Number);
			return;
		}
	}
}

static bool IsOfKeyboard(WindowEventType Type)
{
	switch(Type)
	{
	case WindowEventType::KeyPressed:
	case WindowEventType::KeyReleased:
	case WindowEventType::NumberKey:
	case WindowEventType::Letters:
	case WindowEventType::EraseKey:
	case WindowEventType::EnterKey:
	case WindowEventType::MenuKey:
	case WindowEventType::Pasted:
		return true;
	default:
		return false;
	}
}

//When the key goes up, all that it does is over: the screen below hears nothing of it
void Menu::WaitForKey(const WindowEvent& E)
{
	struct OpenScreen& S=Screens.back();
	if(E.Type==WindowEventType::KeyPressed)
	{
		S.TakenKey=E.Number;
		if(E.Number==PLACE_ESCAPE)
		{
			Close();
		}
	}
	else if((E.Type==WindowEventType::KeyReleased)&&(E.Number!=0)&&(E.Number==S.TakenKey))
	{
		S.TakenKey=0;
		const std::function<void(int)> Copy=S.Data.TakeKey; //It can close the screen that holds it
		Copy(E.Number);
	}
}

void Menu::Handle(const WindowEvent& E)
{
	if((E.Type==WindowEventType::KeyReleased)&&(E.Number==PLACE_SPACE))
	{
		IsSpaceUsed=false;
	}
	if(Screens.back().Data.TakeKey&&IsOfKeyboard(E.Type))
	{
		WaitForKey(E);
		return;
	}
	switch(E.Type)
	{
	case WindowEventType::Closed:
		HasClosedWindow=true;
		Screens.clear();
		break;

	case WindowEventType::KeyPressed:
		if(E.Number==PLACE_ESCAPE)
		{
			Close();
		}
		else if(E.Number==PLACE_SPACE)
		{
			IsSpaceUsed=(Selected()!=NULL)&&!IsField(*Selected());
			UseSpace();
		}
		break;

	case WindowEventType::EnterKey:
		if(!E.IsAltDown)
		{
			UseEnter();
		}
		else if(SwitchScreenMode)
		{
			SwitchScreenMode();
		}
		break;

	case WindowEventType::Letters:
		if(!IsSpaceUsed||(E.Text!=" "))
		{
			Insert(E.Text);
		}
		break;

	case WindowEventType::Pasted: Insert(E.Text); break;
	case WindowEventType::EraseKey: Type(EraseBefore); break;
	case WindowEventType::MenuKey: UseKey(E.Key); break;
	case WindowEventType::MousePressed: PressMouse(E); break;
	case WindowEventType::MouseMoved:
	case WindowEventType::MouseHeld: HoldMouse(E); break;
	case WindowEventType::MouseReleased: Screens.back().IsControlHeld=false; break;
	case WindowEventType::WheelTurned: TurnWheel(E); break;

	default:
		break;
	}
}

//The selected line of a list is always in view
static void ScrollList(struct Control& C)
{
	const int Shown=CountShown(C),Count=C.Lines.size(),Line=std::max(C.GetNumber(),0);
	C.FirstLine=std::clamp(C.FirstLine,Line-Shown+1,Line);
	C.FirstLine=std::clamp(C.FirstLine,0,std::max(Count-Shown,0));
}

void Menu::Draw(void)
{
	struct OpenScreen& S=Screens.back();
	DrawBackground(S.Data.Title);
	if(S.Data.Draw)
	{
		S.Data.Draw();
	}
	for(struct Control& C: S.Data.Controls)
	{
		if(!IsInView(C))
		{
			continue;
		}
		if(C.Type==ControlType::List)
		{
			ScrollList(C);
		}
		if(&C==Selected())
		{
			DrawSelected(C,S.Typed);
		}
		else
		{
			DrawControl(C);
		}
	}
}

void Menu::CountQuiet(int Ms)
{
	if(Screens.empty()||!Screens.back().Data.Unused)
	{
		return;
	}
	QuietMs+=Ms;
	if(QuietMs<UNUSED_MS)
	{
		return;
	}
	QuietMs=0;
	const std::function<void(void)> Copy=Screens.back().Data.Unused; //It can close the screen that holds it
	Copy();
}

bool Menu::IsWindowClosed(void) const
{
	return HasClosedWindow;
}

bool Menu::Step(const std::vector<WindowEvent>& Events,int Ms)
{
	if(!Events.empty())
	{
		QuietMs=0;
	}
	else
	{
		CountQuiet(Ms);
	}
	for(const WindowEvent& E: Events)
	{
		if(Screens.empty())
		{
			return false;
		}
		Handle(E);
	}
	if(Screens.empty())
	{
		return false;
	}
	Draw();
	return true;
}

struct Slot AnswerSlot(int Number)
{
	const int LEFT=48,TOP=414,WIDTH=150,STEP=197;
	return {LEFT+Number*STEP,TOP,WIDTH};
}

void AddAnswers(struct Screen& S,Menu& M,std::function<void(void)> Keep,std::function<void(void)> Reset)
{
	S.Controls.push_back(MakeButton(AnswerSlot(0),LSZ_OK,[&M,Keep](void)
	{
		Keep();
		M.Close();
	}));
	S.Controls.push_back(MakeButton(AnswerSlot(1),LSZ_CANCEL,[&M](void) {M.Close();}));
	S.Controls.push_back(MakeButton(AnswerSlot(2),LSZ_DEFAULT,Reset));
}

bool RunMenu(Menu& M,const std::function<void(void)>& Meanwhile)
{
	using Clock=std::chrono::steady_clock;
	const int LONGEST_WAIT_MS=25; //A button that stays down repeats
	int Ms=0;
	while(M.Step(ReadWindowEvents(),Ms))
	{
		SetPointer(Pointer::Shown); //Each time: a button can run another menu
		const Clock::time_point Start=Clock::now(); //After the step: another menu can be open in it for a long time
		ShowPicture();
		WaitForEvents(LONGEST_WAIT_MS);
		if(Meanwhile)
		{
			Meanwhile();
		}
		Ms=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-Start).count();
	}
	SetPointer(Pointer::HiddenInFullScreen);
	return !M.IsWindowClosed();
}
