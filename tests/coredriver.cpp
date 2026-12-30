//Drives the rules and the drawing alone, without the Windows game
#include "driverparts.h"
#include "core/crates.h"
#include "core/mapfile.h"
#include "core/match.h"
#include "picturedriver.h"
#include "platform/drawing.h"
#include "ui/matchview.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

struct Game TheGame;
static struct GameOptions Options;
static struct MapPlan Plan;
static struct StepInput Input;
static bool IsRoundOver;

struct GameRules GetRules(void)
{
	return RulesOf(Options);
}

//In the current folder, as the game does
static struct MapPlan LoadMap(const std::string& Map)
{
	std::ifstream File(Map.empty()?"bmap.txt":"maps/"+Map+"/bmap.txt",std::ios::binary);
	if(!File)
		throw std::runtime_error(Map.empty()?"the current folder does not hold the data of the game":"no map "+Map);
	const std::string Text((std::istreambuf_iterator<char>(File)),std::istreambuf_iterator<char>());
	struct MapPlan Read;
	if(!ReadMap(Text,Read))
		throw std::runtime_error("the map is damaged");
	return Read;
}

static void StartNextRound(void)
{
	LayMap(TheGame,Plan);
	AddCrates(TheGame,Options.StartPos,Options.BLOC_COND,Options.BonusRepart);
	StartRound(TheGame,GetRules());
	IsRoundOver=false;
}

void StartMatch(const struct Match& M)
{
	SetDefaultGameOptions(&Options);
	SetOptions(M,Options);
	Plan=LoadMap(M.Map);
	std::copy(std::begin(Plan.Starts),std::end(Plan.Starts),Options.StartPos);

	TheGame={};
	Input={};
	TheGame.Dice.State=M.Seed;
	TheGame.StepSeconds=0.01f; //Of the first step, as on a screen with 100 Hz
	for(int p=0;p<M.NbPlayers;p++)
		AddPlayer(TheGame,p,"",GetRules());
	SetPlayers(M);
	StartMatch(TheGame);
	StartNextRound();
	PlaceAll(M);
}

void SetKey(int NumPlayer,Key K,KeyState State)
{
	GetBomber(NumPlayer); //It must exist
	struct Actions& Held=Input.Held[NumPlayer-1];
	bool* const KEYS[]={&Held.Up,&Held.Down,&Held.Left,&Held.Right,&Held.Bomb,&Held.Detonator,&Held.Fake};
	*KEYS[(int)K]=State==KeyState::Held;
}

//The Windows game measures the time after it draws: each step lasts as long as the frame before
void RunFrame(int Ms)
{
	TheGame.Now+=Ms;
	if(IsRoundOver)
		StartNextRound();
	DrawBoard(TheGame);
	StepMatch(TheGame,Input,GetRules());
	DrawMoving(TheGame,{Options.TEAMPLAY!=0,false});
	for(const struct Event& E: TheGame.Events)
		IsRoundOver=IsRoundOver||(E.Type==EventType::RoundOver);
	TheGame.Events.clear();
	TheGame.StepSeconds=LimitStep(float(Ms)/1000);
}

void OpenScreen(const std::string& Skin)
{
	const std::string File=Skin.empty()?"sprites.bmp":"skins/"+Skin+"/sprites.bmp";
	if(!OpenDrawing()||!LoadFont("LiberationSans-Bold.ttf")||!LoadSpriteFile(File))
		throw std::runtime_error("no skin "+Skin);
}
