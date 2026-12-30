#ifndef _CORE_KEYS_H_
#define _CORE_KEYS_H_
#include <cstdint>

struct Bomber;
struct Actions;

//Finds what the player does in this step. The bomb keys repeat while they are held, the detonator does not
void ReadKeys(Bomber& P,const Actions& Held,uint32_t Now);
#endif
