#ifndef _REFERENCE_H_
#define _REFERENCE_H_
#include "acceptdriver.h"

struct ReferenceMatch
{
	struct Match Rules;
	int Seconds;
	std::vector<int> StepsMs; //Repeated until the end
};

struct ReferenceMatch FindMatch(const std::string& Name);

//Play the match or draw the picture NAME and write it to the file Written.
//Compare it with the file Expected, unless that is empty: print the first
//difference and return false, or delete Written and return true. What cannot be
//played, drawn or read throws std::runtime_error
bool DoMatch(const std::string& Name,const std::string& Expected,const std::string& Written);
bool DoPicture(const std::string& Name,const std::string& Expected,const std::string& Written);
#endif
