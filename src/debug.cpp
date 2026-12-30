#include "general.h"
#include "bomber.h"
#include "debug.h"
#include <stdlib.h>

extern	HWND	hWndWin;
extern	HWND	hWndCon;
extern	DWORD	TimerRef;
extern	struct	SETTINGS	Settings;
const DWORD	MAX_CONSOLE_TEXT=30000;
BOOL	bOut;
extern	BOOL	bConsole;

char* strtoupper(char* String)
{
	BOOL cvt=TRUE;
	int lng=strlen(String);
	for(int cnt=0;cnt<lng;cnt++)
	{
		if(String[cnt]=='\"') //ne converit pas le texte entre " "
			cvt=!cvt;
		if(cvt)
			String[cnt]=toupper(String[cnt]);
	}

	return String;
}
static std::string DebugPath(void)
{
	return Folders.Saves+"debug.txt";
}

void EndOutFile(void)
{
	if(!bOut)
		remove(DebugPath().c_str());
	return;
}

//sprintf that cuts the text to fit in Size bytes, NUL included
void _cdecl FormatText(char* Dest,int Size,const char* Format,...)
{
	va_list vl;
	va_start(vl,Format);
	_vsnprintf(Dest,Size-1,Format,vl);
	va_end(vl);
	Dest[Size-1]='\0';
	return;
}

static void AppendToConsole(const std::string& Text)
{
	const HWND hOut=GetDlgItem(hWndCon,IDC_CONOUT);
	std::string All(GetWindowTextLength(hOut)+1,'\0');
	if(All.size()>MAX_CONSOLE_TEXT)
		All.resize(1); //Drops the old text
	GetWindowText(hOut,&All[0],All.size());
	All.pop_back();
	All+=Text;
	SetWindowText(hOut,All.c_str());
	SendMessage(hOut,EM_SETSEL,All.size(),All.size());
	SendMessage(hOut,EM_SCROLLCARET,0,0);
	return;
}

//szTime: before the text, only in the file
static void WriteLine(const char* szTime,const char* szText)
{
	if(bConsole)
		AppendToConsole(std::string(szText)+"\r\n");
	FILE* File=fopen(DebugPath().c_str(),"a+");
	if(File!=NULL)
	{
		fprintf(File,"%s%s\n",szTime,szText);
		fclose(File);
	}
	bOut=TRUE;
	return;
}

void OutFile(const char* String)
{
	if(!Settings.DEBUG&&!bConsole)
		return;
	char szTime[16];
	sprintf(szTime,"%ld : ",TickCount()-TimerRef);
	WriteLine(szTime,String);
	return;
}

void _cdecl OutFileEx2(const char* String,...)
{
	char szText[BMAX_PATH];
	va_list vl;
	va_start(vl,String);
	_vsnprintf(szText,BMAX_PATH-1,String,vl);
	va_end(vl);
	szText[BMAX_PATH-1]='\0';
	OutFile(szText);
	return;
}

void OutFileInt(int Valeur)
{
	OutFileEx2("%ld",Valeur);
	return;
}

void OutFileLF(void)
{
	if(!Settings.DEBUG&&!bConsole)
		return;
	WriteLine("","");
	return;
}

void ClearOutFile(void)
{
	FILE	*Fichier;
	Fichier=fopen(DebugPath().c_str(),"w");
	if(Fichier!=NULL)
	{
		fclose(Fichier);
	}
	bOut=0;
	return;
}

void ErrorMsg(LPCSTR Prompt,LPCSTR Title)
{
	char TmpBuff[BMAX_PATH];
	MessageBox(hWndWin,Prompt,Title,MB_OK|MB_ICONEXCLAMATION|MB_SYSTEMMODAL);

	ShowWindow(hWndWin,SW_HIDE);
	FormatText(TmpBuff,BMAX_PATH,"%s: %s",Title,Prompt);
	OutFile(TmpBuff);

	CleanUp(0);
	FinalShutdown();
	exit(EXIT_FAILURE);
	return;
}

void WarningMsg(LPCSTR Prompt,LPCSTR Title)
{
	char TmpBuff[BMAX_PATH];
	MessageBox(hWndWin,Prompt,Title,MB_OK|MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
	FormatText(TmpBuff,BMAX_PATH,"%s: %s",Title,Prompt);
	OutFile(TmpBuff);
	return;
}
