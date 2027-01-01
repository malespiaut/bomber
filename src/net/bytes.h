#ifndef _NET_BYTES_H_
#define _NET_BYTES_H_
#include <cstdint>
#include <string>
#include <vector>
#include "core/text.h"

//Writer and Reader have the same functions, so that one description of a message serves for both.
//A number has the lowest byte first

class Writer
{
public:
	std::string Data;

	template<class T> void U8(T Value,uint32_t=0,uint32_t=0) {Number(uint32_t(Value),1);}
	void U16(uint16_t Value,uint32_t=0,uint32_t=0) {Number(Value,2);}
	void U32(uint32_t Value,uint32_t=0,uint32_t=0) {Number(Value,4);}
	void Check(bool) {}

	//Each one is a bit of the same byte
	template<class... T> void Flags(T... Values)
	{
		uint32_t Byte=0;
		int Bit=0;
		((Byte|=uint32_t(Values!=0)<<Bit++),...);
		U8(Byte);
	}

	void Text(const std::string& Value,size_t,size_t=0)
	{
		U8(Value.size());
		Data+=Value;
	}

	void Bytes(const std::string& Value,size_t,size_t)
	{
		U16(Value.size());
		Data+=Value;
	}

	template<class T,class F> void List(std::vector<T>& Items,size_t,size_t,F Visit)
	{
		U8(Items.size());
		All(Items,Visit);
	}

	template<class T,class F> void LongList(std::vector<T>& Items,size_t,F Visit)
	{
		U16(Items.size());
		All(Items,Visit);
	}

private:
	void Number(uint32_t Value,int Size)
	{
		for(int b=0;b<Size;b++)
		{
			Data+=char(Value>>(8*b));
		}
	}

	template<class T,class F> static void All(std::vector<T>& Items,F Visit)
	{
		for(T& Item: Items)
		{
			Visit(Item);
		}
	}
};

//From another computer: each function also checks the value. After the first wrong one, all others
//give 0 or nothing, and no list grows any more
class Reader
{
public:
	explicit Reader(const std::string& Data): Data(Data) {}

	bool IsGood(void) const {return IsRight;}
	bool IsAtEnd(void) const {return At==Data.size();}

	void Check(bool IsValid)
	{
		IsRight=IsRight&&IsValid;
	}

	template<class T> void U8(T& Value,uint32_t Min=0,uint32_t Max=UINT8_MAX) {Value=T(Number(1,Min,Max));}
	void U16(uint16_t& Value,uint32_t Min=0,uint32_t Max=UINT16_MAX) {Value=Number(2,Min,Max);}
	void U32(uint32_t& Value,uint32_t Min=0,uint32_t Max=UINT32_MAX) {Value=Number(4,Min,Max);}

	template<class... T> void Flags(T&... Values)
	{
		const uint32_t Byte=Number(1,0,(1u<<sizeof...(Values))-1);
		int Bit=0;
		((Values=(Byte>>Bit++)&1),...);
	}

	void Text(std::string& Value,size_t Max,size_t Min=0)
	{
		Value=Take(Number(1,Min,Max));
		Check(IsUtf8(Value)&&!HasControl(Value));
	}

	void Bytes(std::string& Value,size_t Max,size_t Min)
	{
		Value=Take(Number(2,Min,Max));
	}

	template<class T,class F> void List(std::vector<T>& Items,size_t Min,size_t Max,F Visit)
	{
		Fill(Items,Number(1,Min,Max),Visit);
	}

	template<class T,class F> void LongList(std::vector<T>& Items,size_t Max,F Visit)
	{
		Fill(Items,Number(2,0,Max),Visit);
	}

private:
	const std::string& Data;
	size_t At=0;
	bool IsRight=true;

	std::string Take(size_t Size)
	{
		Check(Size<=Data.size()-At);
		if(!IsRight)
		{
			return "";
		}
		At+=Size;
		return Data.substr(At-Size,Size);
	}

	uint32_t Number(int Size,uint32_t Min,uint32_t Max)
	{
		uint32_t Value=0;
		const std::string Bytes=Take(Size);
		for(size_t b=0;b<Bytes.size();b++)
		{
			Value|=uint32_t(uint8_t(Bytes[b]))<<(8*b);
		}
		Check((Value>=Min)&&(Value<=Max));
		return IsRight?Value:0;
	}

	//The items appear one by one: a large count alone takes no memory
	template<class T,class F> void Fill(std::vector<T>& Items,uint32_t Count,F Visit)
	{
		for(uint32_t i=0;IsRight&&(i<Count);i++)
		{
			Items.emplace_back();
			Visit(Items.back());
		}
	}

	//They could move the text, or hide a part of it
	static bool HasControl(const std::string& Text)
	{
		for(size_t b=0;b<Text.size();b++)
		{
			const uint8_t Byte=Text[b];
			const bool IsHigh=(Byte==0xc2)&&(uint8_t(Text[b+1])<0xa0); //U+0080 to U+009F
			if((Byte<' ')||(Byte==0x7f)||IsHigh)
			{
				return true;
			}
		}
		return false;
	}
};
#endif
