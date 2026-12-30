#include "windowtext.h"
#include "core/text.h"
#include "platform/window.h"
#include <vector>

static std::wstring Widen(const std::string& Text,UINT CodePage)
{
	std::wstring Wide(Text.size(),L'\0'); //Never longer
	Wide.resize(MultiByteToWideChar(CodePage,0,Text.data(),Text.size(),&Wide[0],Wide.size()));
	return Wide;
}

static std::string Narrow(const std::wstring& Wide,UINT CodePage)
{
	std::string Text(4*Wide.size(),'\0');
	Text.resize(WideCharToMultiByte(CodePage,0,Wide.data(),Wide.size(),&Text[0],Text.size(),NULL,NULL));
	return Text;
}

std::wstring ToWide(const std::string& Text)
{
	return Widen(Text,CP_UTF8);
}

std::string FromWide(const wchar_t* szText)
{
	return Narrow(szText,CP_UTF8);
}

void SetText(HWND hWindow,const char* szText)
{
	SetWindowTextW(hWindow,ToWide(szText).c_str());
}

int GetText(HWND hWindow,char* szTo,int Size)
{
	std::vector<wchar_t> Wide(GetWindowTextLengthW(hWindow)+1);
	GetWindowTextW(hWindow,&Wide[0],Wide.size());
	CopyText(szTo,Size,FromWide(&Wide[0]).c_str());
	return strlen(szTo);
}

int AddLine(HWND hDlg,int Id,UINT Message,const char* szText)
{
	return SendDlgItemMessageW(hDlg,Id,Message,0,(LPARAM)ToWide(szText).c_str());
}

void GetLine(HWND hDlg,int IdList,int Line,char* szTo,int Size)
{
	szTo[0]='\0';
	const int Length=SendDlgItemMessageW(hDlg,IdList,LB_GETTEXTLEN,Line,0);
	if(Length==LB_ERR)
	{
		return;
	}
	std::vector<wchar_t> Wide(Length+1);
	SendDlgItemMessageW(hDlg,IdList,LB_GETTEXT,Line,(LPARAM)&Wide[0]);
	CopyText(szTo,Size,FromWide(&Wide[0]).c_str());
}

static HWND ParentOf(HWND hParent)
{
	return hParent!=NULL?hParent:GetLastActivePopup((HWND)GetWindowHandle());
}

int ShowMessage(HWND hParent,const char* szText,const char* szTitle,UINT Flags)
{
	return MessageBoxW(ParentOf(hParent),ToWide(szText).c_str(),ToWide(szTitle).c_str(),Flags);
}

int OpenDialog(int Id,HWND hParent,DLGPROC pProc)
{
	return DialogBoxParamW(NULL,MAKEINTRESOURCEW(Id),ParentOf(hParent),pProc,0);
}

std::string ToAnsi(const char* szText)
{
	return Narrow(ToWide(szText),CP_ACP);
}

std::string FromAnsi(const char* szText)
{
	return szText!=NULL?Narrow(Widen(szText,CP_ACP),CP_UTF8):"";
}
