#ifndef _UI_MAPPREVIEW_H_
#define _UI_MAPPREVIEW_H_
#include <cstdint>
#include "core/mapfile.h"

const int PREVIEW_CELL=12; //In pixels
const int PREVIEW_WIDTH=BOARD_WIDTH*PREVIEW_CELL;
const int PREVIEW_HEIGHT=BOARD_HEIGHT*PREVIEW_CELL;

const uint32_t PLAYER_COLORS[MAX_PLAYERS]={0x1414c8,0x14c814,0xc81414,0xc8c814}; //Red, green, blue, cyan

//A small picture of the map: its walls, and where each player starts
void DrawMapPreview(const struct MapPlan& Plan,int Left,int Top);
#endif
