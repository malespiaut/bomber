#include "ui/joinscreen.h"
#include "lstrings.h"

static const int LEFT=48,TOP=180,WIDTH=544;

struct Screen MakeJoinScreen(Menu& M,char (&szAddress)[BMAX_PATH],std::function<void(void)> Join,std::function<std::string(void)> Status)
{
	const int LABEL=90;
	struct Screen S;
	S.Title=LSZ_JOINGAME;
	S.Controls={
		MakeTextField({LEFT,TOP,WIDTH,LABEL},LSZ_ADDRESS,szAddress),
		MakeText({LEFT,TOP+ROW_HEIGHT+4,WIDTH},LSZ_ADDRESSHELP),
		MakeText({LEFT,TOP+4*ROW_HEIGHT,WIDTH},Status),
		MakeButton(AnswerSlot(0),LSZ_JOIN,Join),
		MakeButton(AnswerSlot(1),LSZ_BACK,[&M](void) {M.Close();}),
	};
	S.Controls[0].Act=Join;
	return S;
}

struct Screen MakeGameNameScreen(Menu& M,char (&szName)[BMAX_NAME],bool& IsReady)
{
	const int LABEL=140;
	const auto Start=[&M,&IsReady](void)
	{
		IsReady=true;
		M.Close();
	};
	struct Screen S;
	S.Title=LSZ_CREATEGAME;
	S.Controls={
		MakeTextField({LEFT,TOP,WIDTH,LABEL},LSZ_GAMENAME,szName),
		MakeButton(AnswerSlot(0),LSZ_PLAY,Start),
		MakeButton(AnswerSlot(1),LSZ_BACK,[&M](void) {M.Close();}),
	};
	S.Controls[0].Act=Start;
	return S;
}
