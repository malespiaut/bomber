#ifndef _WINDOWTEXT_H_
#define _WINDOWTEXT_H_
#include <windows.h>
#include <string>

//Between the texts of the game, in UTF-8, and those of Windows.
//To remove with the dialogs and DirectPlay
std::wstring ToWide(const std::string& Text);
std::string FromWide(const wchar_t* szText);

void SetText(HWND hWindow,const char* szText);
int GetText(HWND hWindow,char* szTo,int Size); //Cuts what does not fit. Returns the length
int AddLine(HWND hDlg,int Id,UINT Message,const char* szText); //LB_ADDSTRING or CB_ADDSTRING
void GetLine(HWND hDlg,int IdList,int Line,char* szTo,int Size); //Empty if there is no such line

//Without a parent: in front of the window of the game and its other dialogs, which wait
int ShowMessage(HWND hParent,const char* szText,const char* szTitle,UINT Flags);
int OpenDialog(int Id,HWND hParent,DLGPROC pProc);

//DirectPlay and the command line only know the letters of the code page of Windows: the others become '?'
std::string ToAnsi(const char* szText);
std::string FromAnsi(const char* szText); //NULL: empty
#endif
