#ifndef _PICTURE_H_
#define _PICTURE_H_
#include <string>
#include <vector>

struct Picture
{
	int Width,Height;
	std::vector<unsigned char> Colors; //Red, green and blue of each pixel, line by line
};

//Reads only the PNG files that WritePicture makes. Both throw std::runtime_error
struct Picture ReadPicture(const std::string& File);
void WritePicture(const struct Picture& P,const std::string& File);

//Names the first pixel that differs, line by line. Empty when they are the same
std::string FindDifference(const struct Picture& Actual,const struct Picture& Expected);
#endif
