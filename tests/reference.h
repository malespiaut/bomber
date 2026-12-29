#ifndef _REFERENCE_H_
#define _REFERENCE_H_
#include <string>

//Plays the match NAME and writes it to the file Written. Compares it with the
//file Expected, unless that is empty: prints the first difference and returns
//false, or deletes Written and returns true. What cannot be played or read
//throws std::runtime_error
bool DoMatch(const std::string& Name,const std::string& Expected,const std::string& Written);
#endif
