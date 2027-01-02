#include "net/address.h"

static const size_t LONGEST_NAME=253; //Of a computer
static const char DIGITS[]="0123456789";
static const uint32_t FIRST_GROUP=224; //Those above are not one computer

//Only digits, and not above Max
static std::optional<uint32_t> ReadNumber(const std::string& Text,uint32_t Max)
{
	const size_t MOST_DIGITS=5;
	if(Text.empty()||(Text.size()>MOST_DIGITS)||(Text.find_first_not_of(DIGITS)!=std::string::npos))
	{
		return std::nullopt;
	}
	const uint32_t Number=std::stoul(Text);
	return Number<=Max?std::optional<uint32_t>(Number):std::nullopt;
}

static std::optional<uint32_t> ReadIp(const std::string& Text)
{
	const int NUM_PARTS=4;
	uint32_t Ip=0;
	size_t At=0;
	for(int i=0;i<NUM_PARTS;i++)
	{
		const size_t Dot=Text.find('.',At);
		const bool IsLast=i==NUM_PARTS-1;
		const auto Part=ReadNumber(Text.substr(At,Dot-At),UINT8_MAX);
		if(!Part||(IsLast!=(Dot==std::string::npos)))
		{
			return std::nullopt;
		}
		Ip=(Ip<<8)|*Part;
		At=Dot+1;
	}
	const uint32_t First=Ip>>24;
	return (First!=0)&&(First<FIRST_GROUP)?std::optional<uint32_t>(Ip):std::nullopt;
}

static bool IsComputerName(const std::string& Name)
{
	const char LETTERS[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";
	return !Name.empty()&&(Name.size()<=LONGEST_NAME)&&(Name[0]!='.')&&(Name.find_first_not_of(LETTERS)==std::string::npos);
}

std::optional<TypedAddress> ReadAddress(const std::string& Text)
{
	const size_t First=Text.find_first_not_of(' ');
	if(First==std::string::npos)
	{
		return std::nullopt;
	}
	const std::string Trimmed=Text.substr(First,Text.find_last_not_of(' ')+1-First);
	const size_t Colon=Trimmed.find(':');
	const std::string Name=Trimmed.substr(0,Colon);
	const auto Port=Colon==std::string::npos?GAME_PORT:ReadNumber(Trimmed.substr(Colon+1),UINT16_MAX);
	if(!Port||(*Port==0))
	{
		return std::nullopt;
	}

	TypedAddress Read={"",{0,uint16_t(*Port)}};
	if(Name.find_first_not_of(std::string(DIGITS)+".")==std::string::npos)
	{
		const auto Ip=ReadIp(Name);
		Read.At.Ip=Ip.value_or(0);
		return Ip?std::optional<TypedAddress>(Read):std::nullopt;
	}
	Read.Name=Name;
	return IsComputerName(Name)?std::optional<TypedAddress>(Read):std::nullopt;
}
