#ifndef _CORE_TEXT_H_
#define _CORE_TEXT_H_
#include <cstddef>
#include <string>

//The game keeps all texts in UTF-8: a letter can have several bytes
bool IsUtf8(const std::string& Text);
//For a text from an older version, which wrote the letters of Windows 1252. UTF-8 stays as it is
std::string ToUtf8(const std::string& Text);

size_t CountLetters(const char* szText);
void DropLastLetter(char* szText);
//After a cut at any byte: removes the letter that lost its end
void DropCutLetter(char* szText);
void CopyText(char* szTo,size_t Size,const char* szFrom); //Cuts what does not fit
#endif
