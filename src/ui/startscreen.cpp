#include "ui/startscreen.h"
#include "lstrings.h"
#include "platform/drawing.h"

//The logo has this colour around it
static void DrawSign(void)
{
	const uint32_t GROUND=0xc0c0c0,EDGE=0x505050;
	const int LEFT=230,TOP=52,WIDTH=180,HEIGHT=56,MARGIN=5;
	FillArea(LEFT-1,TOP-1,WIDTH+2,HEIGHT+2,EDGE);
	FillArea(LEFT,TOP,WIDTH,HEIGHT,GROUND);
	DrawLogo(PICTURE_WIDTH/2,TOP+MARGIN);
}

struct Screen MakeStartScreen(Menu& M,StartChoice& Choice,const std::string& Version,std::function<void(void)> OpenOptions,std::function<void(void)> ShowScores)
{
	const int LEFT=190,TOP=140,WIDTH=260,STEP=40;
	const auto Row=[&](int Number) {return Slot{LEFT,TOP+Number*STEP,WIDTH};};
	const auto Choose=[&M,&Choice](StartChoice New)
	{
		return [&M,&Choice,New](void)
		{
			Choice=New;
			M.Close();
		};
	};

	struct Screen S;
	S.Title="Bomber "+Version;
	S.Controls={
		MakeButton(Row(0),LSZ_LOCALGAME,Choose(StartChoice::LocalGame)),
		MakeButton(Row(1),LSZ_CREATEGAME,Choose(StartChoice::CreateGame)),
		MakeButton(Row(2),LSZ_JOINGAME,Choose(StartChoice::JoinGame)),
		MakeButton(Row(3),LSZ_DEMO,Choose(StartChoice::Demo)),
		MakeButton(Row(4),LSZ_OPTIONS,OpenOptions),
		MakeButton(Row(5),LSZ_SCORES,ShowScores),
		MakeButton(Row(6),LSZ_QUIT,Choose(StartChoice::Quit)),
	};
	S.Draw=DrawSign;
	S.Unused=Choose(StartChoice::Demo);
	return S;
}
