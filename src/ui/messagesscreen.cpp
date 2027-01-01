#include "ui/messagesscreen.h"
#include <memory>
#include "lstrings.h"

struct Screen MakeMessagesScreen(Menu& M,struct TextMessages& Messages,const struct TextMessages& Defaults)
{
	const int LEFT=48,TOP=64,WIDTH=544,LABEL=30,FIRST_TOP=108,ROW=32;
	const auto pNew=std::make_shared<struct TextMessages>(Messages);
	struct Screen S;
	S.Title=LSZ_MESSAGES;
	S.Controls={MakeText({LEFT,TOP,WIDTH},LSZ_MESSAGESHELP)};
	int Number=0;
	for(const auto pText: {&pNew->F1TxtMsg,&pNew->F2TxtMsg,&pNew->F3TxtMsg,&pNew->F4TxtMsg,&pNew->F5TxtMsg,&pNew->F6TxtMsg,&pNew->F7TxtMsg,&pNew->F8TxtMsg})
	{
		S.Controls.push_back(MakeTextField({LEFT,FIRST_TOP+Number*ROW,WIDTH,LABEL},"F"+std::to_string(Number+1),*pText));
		Number++;
	}
	AddAnswers(S,M,[pNew,&Messages](void) {Messages=*pNew;},[pNew,Defaults](void) {*pNew=Defaults;});
	return S;
}
