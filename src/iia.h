#ifndef _iIA_H_
#define _iIA_H_
struct BotView;

int NumCaisses(void);
void AppuieTouches(const struct BotView& View,int DirX,int DirY,int NrT);
void BougeAleat(const struct BotView& View,int NrT);
void DirAleat(int* pdx,int* pdy);
void DelayedKeypress(int NrT);

const int TICK_IA=350;
const int TICK_ALEAT=500;
const int TICK_IATOUT=15000;
#endif
