#include "core/scorefile.h"
#include <cstring>

static const int NAME_SIZE=sizeof(SavedScore::Name);
static const int DATA_SIZE=NAME_SIZE+3*4;
static const int KEY_SIZE=16;

//Each byte also changes the key of the next ones
class Cipher
{
public:
	uint8_t Encode(uint8_t Plain)
	{
		const uint8_t Coded=Plain^NextMask();
		ChangeKey(Plain);
		return Coded;
	}

	uint8_t Decode(uint8_t Coded)
	{
		const uint8_t Plain=Coded^NextMask();
		ChangeKey(Plain);
		return Plain;
	}

private:
	uint8_t Key[KEY_SIZE+1]="BombSCRCryptKey!";
	uint16_t Sum=0;
	uint16_t Carry=0;

	uint8_t NextMask(void)
	{
		uint16_t Word=0;
		uint16_t Mask=0;
		for(int w=0;w<KEY_SIZE/2;w++)
		{
			Word^=Key[2*w]*256+Key[2*w+1];
			const uint16_t Product=Word*346;
			Sum=(Sum+w)*20021+Product+Carry;
			Carry=Product;
			Word=Word*20021+1;
			Mask^=Word^Sum;
		}
		return (Mask>>8)^(Mask&255);
	}

	void ChangeKey(uint8_t Plain)
	{
		for(int k=0;k<KEY_SIZE;k++)
			Key[k]^=Plain;
	}
};

static uint8_t Checksum(const uint8_t* Data)
{
	uint8_t Sum=127;
	for(int b=0;b<DATA_SIZE;b++)
		Sum=(Sum^Data[b])+b;
	return Sum;
}

static void PutNumber(uint8_t* Data,uint32_t Number)
{
	for(int b=0;b<4;b++)
		Data[b]=Number>>(8*b);
}

static uint32_t GetNumber(const uint8_t* Data)
{
	return Data[0]|(Data[1]<<8)|(Data[2]<<16)|((uint32_t)Data[3]<<24);
}

ScoreRecord EncodeScore(const SavedScore& Score)
{
	ScoreRecord Record={};
	uint8_t* Data=Record.Bytes;
	memcpy(Data,Score.Name,NAME_SIZE);
	PutNumber(Data+NAME_SIZE,Score.Kills);
	PutNumber(Data+NAME_SIZE+4,Score.Suicides);
	PutNumber(Data+NAME_SIZE+8,Score.Rounds);
	Data[DATA_SIZE]=Checksum(Data);

	Cipher C;
	for(int b=0;b<DATA_SIZE;b++)
		Data[b]=C.Encode(Data[b]);
	return Record;
}

bool DecodeScore(const ScoreRecord& Record,SavedScore& Score)
{
	uint8_t Data[DATA_SIZE];
	Cipher C;
	for(int b=0;b<DATA_SIZE;b++)
		Data[b]=C.Decode(Record.Bytes[b]);

	if(Checksum(Data)!=Record.Bytes[DATA_SIZE])
		return false;
	if(memchr(Data,0,NAME_SIZE)==NULL)
		return false;

	memcpy(Score.Name,Data,NAME_SIZE);
	Score.Kills=GetNumber(Data+NAME_SIZE);
	Score.Suicides=GetNumber(Data+NAME_SIZE+4);
	Score.Rounds=GetNumber(Data+NAME_SIZE+8);
	return true;
}
