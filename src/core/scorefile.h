#ifndef _CORE_SCOREFILE_H_
#define _CORE_SCOREFILE_H_
#include <cstdint>

//What Scores.dat keeps of a player
struct SavedScore
{
	char Name[32]; //Ends with 0
	uint32_t Kills;
	uint32_t Suicides;
	uint32_t Rounds;
};

//The same in the file. Encrypted: name, then kills, suicides and rounds with
//the lowest byte first. Then a checksum of these bytes, and 3 unused bytes
struct ScoreRecord
{
	uint8_t Bytes[48];
};

ScoreRecord EncodeScore(const SavedScore& Score);
bool DecodeScore(const ScoreRecord& Record,SavedScore& Score); //False if damaged
#endif
