#ifndef _PLATFORM_SOUND_H_
#define _PLATFORM_SOUND_H_
#include "core/board.h"
#include "platform/files.h"

enum class Sound
{
	Explosion,
	Bonus,
	Cow, //A bonus for others
	Death,
	Suicide,
	Teleport,
	Beep //The same for all players
};

const int NUM_SOUNDS=int(Sound::Beep)+1;
const int SOUNDS_OF_PLAYER=NUM_SOUNDS-1;

//Each player has his own: he does not cut the sounds of the others. Computers send
//these numbers to each other
inline int SoundNumber(Sound Which,int Player=0)
{
	return Which==Sound::Beep?MAX_PLAYERS*SOUNDS_OF_PLAYER:Player*SOUNDS_OF_PLAYER+int(Which);
}

enum class Placement
{
	None,
	Stereo
};

//Returns how many of the NUM_SOUNDS files can be heard: none without a sound card.
//Volume: from 0, as loud as the file, down to -10000, in hundredths of a decibel
int OpenSounds(const GameFolders& Folders,int Volume,Placement Places);
//Place: from -1, left, to 1, right. A sound that still plays goes on, at the average of its places.
//Does nothing for an unknown number, or a sound that can not be heard
void StartSound(int Number,double Place);
void CloseSounds(void);
#endif
