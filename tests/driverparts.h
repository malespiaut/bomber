#ifndef _DRIVERPARTS_H_
#define _DRIVERPARTS_H_
#include "acceptdriver.h"
#include "core/game.h"
#include "core/settings.h"

//Of the Windows game, or of coredriver.cpp
extern struct Game TheGame;
struct GameRules GetRules(void);

struct Bomber& GetBomber(int NumPlayer);
void SetOptions(const struct Match& M,struct GameOptions& GO); //GO: the default ones
void SetPlayers(const struct Match& M); //After AddPlayer
void PlaceAll(const struct Match& M); //After the start of the first round
#endif
