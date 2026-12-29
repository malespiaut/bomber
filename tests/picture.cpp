#include "picture.h"
#include "miniz.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

static const int NB_COLORS=3;

//Of the files made by miniz: signature, IHDR, then one IDAT
static const size_t WIDTH_AT=16;
static const size_t HEIGHT_AT=20;
static const size_t IDAT_SIZE_AT=33;
static const size_t IDAT_AT=41;

static size_t ReadNumber(const std::string& Data,size_t Place)
{
	size_t Number=0;
	for(int b=0;b<4;b++)
		Number=(Number<<8)|(unsigned char)Data[Place+b];
	return Number;
}

struct Picture ReadPicture(const std::string& File)
{
	std::ifstream In(File,std::ios::binary);
	if(!In)
		throw std::runtime_error("cannot read "+File+": record it first");
	const std::string Data{std::istreambuf_iterator<char>(In),{}};
	const std::runtime_error Damaged("not a picture of this program: "+File);
	if((Data.size()<IDAT_AT)||(memcmp(&Data[1],"PNG",3)!=0)||(memcmp(&Data[IDAT_AT-4],"IDAT",4)!=0))
		throw Damaged;
	const size_t Width=ReadNumber(Data,WIDTH_AT),Height=ReadNumber(Data,HEIGHT_AT),Size=ReadNumber(Data,IDAT_SIZE_AT);
	if((Width>0xffff)||(Height>0xffff)||(Size>Data.size()-IDAT_AT))
		throw Damaged;

	size_t RawSize=0;
	char* pRaw=(char*)tinfl_decompress_mem_to_heap(&Data[IDAT_AT],Size,&RawSize,TINFL_FLAG_PARSE_ZLIB_HEADER);
	const std::string Raw(pRaw!=NULL?pRaw:"",RawSize);
	mz_free(pRaw);
	const size_t LineSize=Width*NB_COLORS;
	if(Raw.size()!=(LineSize+1)*Height)
		throw Damaged;

	//Each line starts with the number of its filter
	struct Picture P={(int)Width,(int)Height,{}};
	for(size_t y=0;y<Height;y++)
	{
		const char* const pLine=&Raw[y*(LineSize+1)];
		if(pLine[0]!=0)
			throw Damaged;
		P.Colors.insert(P.Colors.end(),pLine+1,pLine+1+LineSize);
	}
	return P;
}

void WritePicture(const struct Picture& P,const std::string& File)
{
	const int BEST=10;
	size_t Size=0;
	void* pData=tdefl_write_image_to_png_file_in_memory_ex(&P.Colors[0],P.Width,P.Height,NB_COLORS,&Size,BEST,MZ_FALSE);
	std::ofstream Out(File,std::ios::binary);
	Out.write((const char*)pData,Size);
	mz_free(pData);
	Out.close();
	if((Size==0)||!Out)
		throw std::runtime_error("cannot write "+File);
}

static std::string ColorName(const unsigned char* pColor)
{
	char Name[8];
	snprintf(Name,sizeof(Name),"#%02x%02x%02x",pColor[0],pColor[1],pColor[2]);
	return Name;
}

std::string FindDifference(const struct Picture& Actual,const struct Picture& Expected)
{
	if((Actual.Width!=Expected.Width)||(Actual.Height!=Expected.Height))
		return "size "+std::to_string(Actual.Width)+"x"+std::to_string(Actual.Height)
			+", but the reference has "+std::to_string(Expected.Width)+"x"+std::to_string(Expected.Height);

	std::string First;
	int Nb=0;
	for(int n=0;n<Actual.Width*Actual.Height;n++)
	{
		const unsigned char* const pActual=&Actual.Colors[n*NB_COLORS];
		const unsigned char* const pExpected=&Expected.Colors[n*NB_COLORS];
		if(memcmp(pActual,pExpected,NB_COLORS)==0)
			continue;
		if(Nb++==0)
			First="first different pixel: x "+std::to_string(n%Actual.Width)+", y "+std::to_string(n/Actual.Width)
				+": "+ColorName(pActual)+", but the reference has "+ColorName(pExpected);
	}
	return Nb==0?"":First+"\n"+std::to_string(Nb)+" pixels differ";
}
