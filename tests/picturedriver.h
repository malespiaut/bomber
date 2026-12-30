#ifndef _PICTUREDRIVER_H_
#define _PICTUREDRIVER_H_
#include "picture.h"

//Pictures of the game. OpenScreen is in acceptdriver.cpp and coredriver.cpp: call it
//once, after StartMatch
void OpenScreen(const std::string& Skin); //Empty for the default one
struct Picture TakeScreen(void); //What the player sees after RunFrame

struct Picture DrawAllSprites(void); //In their places of reference/README.md
struct Picture DrawLetters(void);
struct Picture DrawScorePanel(void); //Without its text
#endif
