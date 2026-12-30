#ifndef _UI_TYPEDTEXT_H_
#define _UI_TYPEDTEXT_H_
#include <cstddef>
#include <string>

//What the player types in a field, in UTF-8. The cursor is always at the edge of a letter
struct TypedText
{
	std::string Text;
	size_t Cursor; //In bytes
	bool IsAllMarked; //What comes next replaces it all
};

struct TypedText StartTyping(const std::string& Text); //All is marked
//Without control characters. Leaves out the letters that make the text longer than MaxBytes
void InsertText(struct TypedText& T,const std::string& New,size_t MaxBytes);
void EraseBefore(struct TypedText& T);
void EraseAfter(struct TypedText& T);

void MoveLeft(struct TypedText& T);
void MoveRight(struct TypedText& T);
void MoveTo(struct TypedText& T,size_t Cursor);

//The part of the text that is in view: it always holds the cursor
struct ShownText
{
	size_t First,Size; //In bytes
};
struct ShownText FindShown(const struct TypedText& T,int Width);
size_t FindCursor(const struct TypedText& T,int Width,int X); //X: from the left of the part in view
#endif
