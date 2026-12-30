#include "samplescreen.h"

struct Screen MakeSample(Language L,Menu& M,struct SampleValues& V)
{
	const auto Say=[L](const char* szFrench,const char* szEnglish) {return L==Language::French?szFrench:szEnglish;};
	const int LEFT=48,RIGHT=360,TOP=60,LABEL=130,BUTTON_TOP=400;
	const auto Row=[&](int Number) {return Slot{LEFT,TOP+Number*ROW_HEIGHT,264,LABEL};};
	const std::vector<std::string> LEVELS={Say("Novice","Rookie"),Say("Moyen","Medium"),Say("Avancé","Advanced"),"Expert"};
	const std::vector<std::string> SKINS={Say("Par défaut","Default"),"beach","burger_quiz","chantier","circus","driver","extraterrestre",
		"green_hill","marblemad","mario","oldman","sonic","street","winter",
		"a skin with a name that is much too long for its box"};

	struct Screen S;
	S.Title=Say("Réglages de la partie","Settings of the game");
	S.Controls={
		MakeTextField(Row(0),Say("Joueur 1","Player 1"),V.szName),
		MakeCheckBox(Row(1),Say("Joué par l'ordinateur","Played by the computer"),V.IsBot),
		MakeChoice(Row(3),Say("Niveau des IA","Level of the bots"),LEVELS,V.Level),
		MakeNumberField(Row(4),Say("Bombes au plus","Most bombs"),V.NbBombs),
		MakeSlider(Row(5),"Volume",8500,10000,V.Volume),
		MakeCheckBox(Row(6),Say("Enregistrer les scores","Save the scores"),V.SavesScores),
		MakeList({RIGHT,TOP+ROW_HEIGHT,232},8,SKINS,V.Skin),
		MakeButton({LEFT,BUTTON_TOP,200},Say("Commencer la partie","Start the game"),[&V](void) {V.NbStarts++;}),
		MakeButton({RIGHT,BUTTON_TOP,232},Say("Retour","Back"),[&M](void) {M.Close();}),
		MakeText({RIGHT,TOP,232},"Skin"),
	};
	S.Controls[SAMPLE_SKINS].Act=[&V](void) {V.NbChosen++;};
	S.Changed=[&V](void) {V.NbBombs=std::clamp<uint8_t>(V.NbBombs,1,50);};
	return S;
}
