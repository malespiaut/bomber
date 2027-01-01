#include "ui/questionscreen.h"
#include "lstrings.h"
#include "ui/textline.h"

const int LEFT=48,TOP=180,WIDTH=544;

struct Screen MakeQuestionScreen(Menu& M,const std::string& Question,const std::string& Name,const std::string& Action,std::function<void(void)> Yes)
{
	struct Screen S;
	S.Title=Action;
	S.Controls={
		MakeText({LEFT,TOP,WIDTH},Question),
		MakeText({LEFT,TOP+ROW_HEIGHT,WIDTH},FitText(Name,WIDTH)),
		MakeButton(AnswerSlot(0),LSZ_CANCEL,[&M](void) {M.Close();}),
		MakeButton(AnswerSlot(1),Action,[&M,Yes](void)
		{
			M.Close();
			Yes();
		}),
	};
	return S;
}

struct Screen MakeMessageScreen(Menu& M,const std::string& Title,const std::string& Text)
{
	const int NUM_LINES=4;
	struct Screen S;
	S.Title=Title;
	S.Controls={
		MakeLongText({LEFT,TOP,WIDTH},NUM_LINES,Text),
		MakeButton(AnswerSlot(0),LSZ_OK,[&M](void) {M.Close();}),
	};
	return S;
}
