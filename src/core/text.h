#ifndef _CORE_TEXT_H_
#define _CORE_TEXT_H_
#include <cstddef>
#include <string>
#include <vector>

//The game keeps all texts in UTF-8: a letter can have several bytes
bool IsUtf8(const std::string& Text);
//For a text from an older version, which wrote the letters of Windows 1252. UTF-8 stays as it is
std::string ToUtf8(const std::string& Text);

bool IsSameName(const std::string& A,const std::string& B); //Of a file: A and a are the same for Windows
//One folder or file name, without anything that Windows treats specially
bool IsPathPart(const std::string& Part);

size_t CountLetters(const char* szText);
//Where a text can be cut: before each letter, and at its end. An accent stays with its letter
std::vector<size_t> LetterEdges(const std::string& Text);
void DropLastLetter(char* szText);
//After a cut at any byte: removes the letter that lost its end
void DropCutLetter(char* szText);
void CopyText(char* szTo,size_t Size,const char* szFrom); //Cuts what does not fit
#endif
