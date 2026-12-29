#include "general.h"
#include "bomber.h"
#include "debug.h"
#include <ddraw.h>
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

void _cdecl OutFileEx2(const char *String,...)
{
	FILE	*Fichier;
	va_list vl;

	if(!Settings.DEBUG&&!bConsole)
		return;
	va_start(vl,String);

	if(bConsole)
	{
		char b[BMAX_PATH];
		_vsnprintf(b,BMAX_PATH-3,String,vl);
		b[BMAX_PATH-3]='\0';
		strcat(b,"\r\n");
		DWORD txtsze=0;
		char* ConText=NULL;
		txtsze=GetWindowTextLength(GetDlgItem(hWndCon,IDC_CONOUT));
		txtsze++;
		if(txtsze>MAX_CONSOLE_TEXT)
			txtsze=1; //Drops the old text
		DWORD len=strlen(b);
		ConText=new char[txtsze+len];
		memset(ConText,0,txtsze+len);
		GetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText,txtsze);
		strcat(ConText,b);
		SetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText);
		SAFE_DELETE_ARRAY(ConText);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SETSEL,txtsze+len,txtsze+len);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SCROLLCARET,0,0);
	}

	Fichier=fopen(DebugPath().c_str(),"a+");
	if(Fichier!=NULL)
	{
		fprintf(Fichier,"%ld : ",TickCount()-TimerRef);
		vfprintf(Fichier,String,vl);
		fprintf(Fichier,"\n");
		fclose(Fichier);
	}
	bOut=TRUE;
	return;
}

void OutFileInt(int Valeur)
{
	FILE	*Fichier;
	if(!Settings.DEBUG&&!bConsole)
		return;
	if(bConsole)
	{
		char b[BMAX_PATH];
		sprintf(b,"%ld\r\n",Valeur);
		DWORD txtsze=0;
		char* ConText=NULL;
		txtsze=GetWindowTextLength(GetDlgItem(hWndCon,IDC_CONOUT));
		txtsze++;
		if(txtsze>MAX_CONSOLE_TEXT)
			txtsze=1; //Drops the old text
		DWORD len=strlen(b);
		ConText=new char[txtsze+len];
		memset(ConText,0,txtsze+len);
		GetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText,txtsze);
		strcat(ConText,b);
		SetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText);
		SAFE_DELETE_ARRAY(ConText);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SETSEL,txtsze+len,txtsze+len);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SCROLLCARET,0,0);
	}

	Fichier=fopen(DebugPath().c_str(),"a+");
	if(Fichier!=NULL)
	{
		fprintf(Fichier,"%ld : %ld\n",TickCount()-TimerRef,Valeur);
		fclose(Fichier);
	}
	bOut=TRUE;
	return;
}

void OutFile(const char *String)
{
	FILE	*Fichier;
	if(!Settings.DEBUG&&!bConsole)
		return;
	if(bConsole)
	{
		DWORD txtsze=0;
		char* ConText=NULL;
		txtsze=GetWindowTextLength(GetDlgItem(hWndCon,IDC_CONOUT));
		txtsze++;
		if(txtsze>MAX_CONSOLE_TEXT)
			txtsze=1; //Drops the old text
		DWORD len=strlen(String)+strlen("\r\n");
		ConText=new char[txtsze+len];
		memset(ConText,0,txtsze+len);
		GetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText,txtsze);
		strcat(ConText,String);
		strcat(ConText,"\r\n");
		SetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText);
		SAFE_DELETE_ARRAY(ConText);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SETSEL,txtsze+len,txtsze+len);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SCROLLCARET,0,0);
	}

	Fichier=fopen(DebugPath().c_str(),"a+");
	if(Fichier!=NULL)
	{
		fprintf(Fichier,"%ld : %s\n",TickCount()-TimerRef,String);
		fclose(Fichier);
	}
	bOut=TRUE;
	return;
}

void OutFileLF(void)
{
	FILE	*Fichier;
	if(!Settings.DEBUG&&!bConsole)
		return;
	if(bConsole)
	{
		DWORD txtsze=0;
		char* ConText=NULL;
		txtsze=GetWindowTextLength(GetDlgItem(hWndCon,IDC_CONOUT));
		txtsze++;
		if(txtsze>MAX_CONSOLE_TEXT)
			txtsze=1; //Drops the old text
		DWORD len=strlen("\r\n");
		ConText=new char[txtsze+len];
		memset(ConText,0,txtsze+len);
		GetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText,txtsze);
		strcat(ConText,"\r\n");
		SetWindowText(GetDlgItem(hWndCon,IDC_CONOUT),ConText);
		SAFE_DELETE_ARRAY(ConText);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SETSEL,txtsze+len,txtsze+len);
		SendDlgItemMessage(hWndCon,IDC_CONOUT,EM_SCROLLCARET,0,0);
	}

	Fichier=fopen(DebugPath().c_str(),"a+");
	if(Fichier!=NULL)
	{
		fprintf(Fichier,"\n");
		fclose(Fichier);
	}
	bOut=TRUE;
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
	FlipToGDI();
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
	FlipToGDI();
	MessageBox(hWndWin,Prompt,Title,MB_OK|MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
	FormatText(TmpBuff,BMAX_PATH,"%s: %s",Title,Prompt);
	OutFile(TmpBuff);
	return;
}
