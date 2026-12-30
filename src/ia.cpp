#include "general.h"
#include "bomber.h"
#include "core/botview.h"
#include "ia.h"
#include "iia.h"
#include "debug.h"

extern	struct	SETTINGS	Settings;
//What the bots do, for each set of keys
BOOL		UPlck[2*MAX_PLAYERS],DOWNlck[2*MAX_PLAYERS];
BOOL		LEFTlck[2*MAX_PLAYERS],RIGHTlck[2*MAX_PLAYERS];
BOOL		F1lck[2*MAX_PLAYERS],F2lck[2*MAX_PLAYERS];
BOOL		F3lck[2*MAX_PLAYERS];

DWORD LastIAMove;

BOOL	lUPlck[2*MAX_PLAYERS],lDOWNlck[2*MAX_PLAYERS];
BOOL	lLEFTlck[2*MAX_PLAYERS],lRIGHTlck[2*MAX_PLAYERS];
BOOL	lF1lck[2*MAX_PLAYERS],lF2lck[2*MAX_PLAYERS];
DWORD	timernkey[2*MAX_PLAYERS];

int LastXB[MAX_PLAYERS];
int LastYB[MAX_PLAYERS];
DWORD LastTickIA[MAX_PLAYERS];
BOOL bAleat[MAX_PLAYERS];
int LastXAleat[MAX_PLAYERS];
int LastYAleat[MAX_PLAYERS];
DWORD LastTickAleat[MAX_PLAYERS];
DWORD LastRealMove[MAX_PLAYERS];
DWORD BotLatency;

void ResetIA(void)
{
	int cnt;
	for(cnt=0;cnt<MAX_PLAYERS;cnt++)
	{
		LastXB[cnt]=0;
		LastYB[cnt]=0;
		LastTickIA[cnt]=0;
		bAleat[cnt]=FALSE;
		LastXAleat[cnt]=0;
		LastYAleat[cnt]=0;
		LastTickAleat[cnt]=0;
		LastRealMove[cnt]=0;
	}
	for(cnt=0;cnt<2*MAX_PLAYERS;cnt++)
	{
		lRIGHTlck[cnt]=RIGHTlck[cnt]=0;
		lLEFTlck[cnt]=LEFTlck[cnt]=0;
		lUPlck[cnt]=UPlck[cnt]=0;
		lDOWNlck[cnt]=DOWNlck[cnt]=0;
		lF1lck[cnt]=F1lck[cnt]=0;
		lF2lck[cnt]=F2lck[cnt]=0;
		timernkey[cnt]=0;
	}
	switch(Settings.GO.BOTLEVEL)
	{
	case 0:
		BotLatency=300;
		break;
	case 1:
		BotLatency=150;
		break;
	case 2:
		BotLatency=50;
		break;
	case 3:
		BotLatency=0;
		break;
	default:
		BotLatency=50;
		break;
	}
	return;
}

void MoveBot(int Num)
{
	const int Set=Bombers[Num].Keys;
	ControleIA(Num);
	struct Actions& Does=Bombers[Num].Does;
	Does.Up=UPlck[Set]!=0;
	Does.Down=DOWNlck[Set]!=0;
	Does.Left=LEFTlck[Set]!=0;
	Does.Right=RIGHTlck[Set]!=0;
	Does.Bomb=F1lck[Set]!=0;
	Does.Detonator=F2lck[Set]!=0;
	Does.Fake=F3lck[Set]!=0;
	return;
}

void ControleIA(int n)
{
	int i,j,k,l;
	int NrT=Bombers[n].Keys;

	int XB=int(lrintf(Bombers[n].X))/32;
	int YB=int(lrintf(Bombers[n].Y))/32;

	if(LEFTlck[NrT]||RIGHTlck[NrT]||UPlck[NrT]||DOWNlck[NrT])
	{
		if(F1lck[NrT]||F2lck[NrT])
			LastRealMove[n]=TickCount();

		if(F2lck[NrT])
			LastTickIA[n]-=TICK_IA;

		F1lck[NrT]=FALSE;
		F2lck[NrT]=FALSE;
		F3lck[NrT]=FALSE;
		if(TickCount()-LastTickIA[n]<TICK_IA)
		{
			if((abs((((int)lrintf(Bombers[n].X))&31)-16)>4)&&LEFTlck[NrT]) return;
			if((abs((((int)lrintf(Bombers[n].X))&31)-16)>4)&&RIGHTlck[NrT]) return;
			if((abs((((int)lrintf(Bombers[n].Y))&31)-16)>4)&&UPlck[NrT]) return;
			if((abs((((int)lrintf(Bombers[n].Y))&31)-16)>4)&&DOWNlck[NrT]) return;
			if((LastXB[n]==XB)&&(LastYB[n]==YB))
				return;
		}
	}
	else
		if(F1lck[NrT]||F2lck[NrT])
			LastRealMove[n]=TickCount();

	F1lck[NrT]=FALSE;
	F2lck[NrT]=FALSE;
	F3lck[NrT]=FALSE;

	if((TickCount()-LastRealMove[n]>TICK_IATOUT)&&(LastRealMove[n]!=0))
	{
		if(!Blocs[XB][YB].Blocked)
		{
			if(Bombers[n].BombsLeft>0)
				F1lck[NrT]=TRUE;
			else if(Bombers[n].HasFakes)
				F3lck[NrT]=TRUE;
			else
				F2lck[NrT]=TRUE;
		}
		else
			F2lck[NrT]=TRUE;
//			bDoHigh=TRUE;
//			F3lck[NrT]=TRUE;
		return;
	}

	LastXB[n]=XB;
	LastYB[n]=YB;

	LastTickIA[n]=TickCount();
	LEFTlck[NrT]=FALSE;
	RIGHTlck[NrT]=FALSE;
	UPlck[NrT]=FALSE;
	DOWNlck[NrT]=FALSE;

	const struct GameRules Rules=GetRules();
	struct BotView View=LookAround(TheGame,n,Rules);
	const int Remote=OldestRemoteBomb(TheGame,n);
	if((Remote>=0)&&IsBlastUseful(View,Remote))
	{
		F2lck[NrT]=TRUE;
		ImagineBlast(View,n,Remote);
	}
//	if(bDoHigh)
//		View.Cells[XB][YB].Danger=DNG_HIGH;

	int InteretMin=-4*BOMB_FEAR+View.Cells[XB][YB].Interest;
	k=XB;
	l=YB;
	for(i=0;i<20;i++)
		for(j=0;j<15;j++)
			if((View.Cells[i][j].Danger==0)&&((View.Cells[i][j].Interest>InteretMin)||((NextRandom(Dice)%2)&&(View.Cells[i][j].Interest==InteretMin)) ))
			{
				InteretMin=View.Cells[i][j].Interest;
				k=i;
				l=j;
			}

	int DirX=k-XB;
	int DirY=l-YB;
	if(abs(DirX)+abs(DirY)==1)
		if(AreWaysEqual(View))
			DirAleat(&DirX,&DirY);

	AppuieTouches(View,DirX,DirY,NrT);

	if(View.Cells[XB][YB].Danger!=NO_DANGER)
		UPlck[NrT]=DOWNlck[NrT]=LEFTlck[NrT]=RIGHTlck[NrT]=FALSE;

	if(View.Cells[XB][YB].Danger!=NO_DANGER)
	{
		if((UPlck[NrT]==0)&&(DOWNlck[NrT]==0)&&(LEFTlck[NrT]==0)&&(RIGHTlck[NrT]==0))
		{
			//if((DirX!=0)&&(DirY!=0))
			//{

				InteretMin=-4*BOMB_FEAR+View.Cells[XB][YB].Interest;
				k=XB;
				l=YB;
				if(AreWaysEqual(View))
				{
					DirAleat(&k,&l);
					k+=XB;
					l+=YB;
				}
				else
				{
					if(XB<19)
						if(((View.Cells[XB+1][YB].Interest>InteretMin)||((NextRandom(Dice)%2)&&(View.Cells[XB+1][YB].Interest==InteretMin)))&&CanEnter(View,1,0))
						{
							k=XB+1;
							l=YB;
							InteretMin=View.Cells[XB+1][YB].Interest;
						}

					if(YB>0)
						if(((View.Cells[XB][YB-1].Interest>InteretMin)||((NextRandom(Dice)%2)&&(View.Cells[XB][YB-1].Interest==InteretMin)))&&CanEnter(View,0,-1))
						{
							k=XB;
							l=YB-1;
							InteretMin=View.Cells[XB][YB-1].Interest;
						}

					if(XB>0)
						if(((View.Cells[XB-1][YB].Interest>InteretMin)||((NextRandom(Dice)%2)&&(View.Cells[XB-1][YB].Interest==InteretMin)))&&CanEnter(View,-1,0))
						{
							k=XB-1;
							l=YB;
							InteretMin=View.Cells[XB-1][YB].Interest;
						}

					if(YB<14)
						if(((View.Cells[XB][YB+1].Interest>InteretMin)||((NextRandom(Dice)%2)&&(View.Cells[XB][YB+1].Interest==InteretMin)))&&CanEnter(View,0,1))
						{
							k=XB;
							l=YB+1;
							InteretMin=View.Cells[XB][YB+1].Interest;
						}
				}
				
//				int d=View.Cells[k][l].Danger;
//				View.Cells[k][l].Danger=0;
				AppuieTouches(View,k-XB,l-YB,NrT);
//				View.Cells[k][l].Danger=d;
				
			//}
		}
	}
	
	if((UPlck[NrT]==0)&&(DOWNlck[NrT]==0)&&(LEFTlck[NrT]==0)&&(RIGHTlck[NrT]==0))
	{
		if((F1lck[NrT]==0)&&(F2lck[NrT]==0))
			if(IsBlocked(TheGame,XB,YB)||(NumCaisses()==0)||(TickCount()-LastIAMove>2500))
				BougeAleat(View,NrT);
			else
				bAleat[n]=FALSE;
	}
	else
		bAleat[n]=FALSE;

	if(!((UPlck[NrT]==0)&&(DOWNlck[NrT]==0)&&(LEFTlck[NrT]==0)&&(RIGHTlck[NrT]==0)))
		LastIAMove=TickCount();
	
	int dx=LEFTlck[NrT]?-1:RIGHTlck[NrT]?1:0;
	int dy=UPlck[NrT]?-1:DOWNlck[NrT]?1:0;
	if(IsBombUseful(View,dx,dy))
		F1lck[NrT]=TRUE;

	DelayedKeypress(NrT);

	return;
}

int NumCaisses(void)
{
	int count=0;
	for(int y=0;y<15;y++)
		for(int x=0;x<20;x++)
			if(Blocs[x][y].Type==TILE_CRATE)
				count++;

	return count;
}

void BougeAleat(const struct BotView& View,int NrT)
{
	const int n=View.Num,XB=View.X,YB=View.Y;
	/*
	for(int cx=0;cx<20;cx++)
		for(int cy=0;cy<15;cy++)
			if(Danger[cx][cy]==2) Danger[cx][cy]=1;
	*/

	int dx,dy;

	if(!bAleat[n]||((LastXAleat[n]==0)&&(LastYAleat[n]==0))||(TickCount()-LastTickAleat[n]>TICK_ALEAT))
	{
		LastTickAleat[n]=TickCount();
		dx=NextRandom(Dice)%3-1;
		dy=NextRandom(Dice)%3-1;
	}
	else
	{
		dx=LastXAleat[n];
		dy=LastYAleat[n];
	}

	if(XB==0)
		dx=abs(dx);
	if(YB==0)
		dy=abs(dy);
	if(XB==19)
		dx=-abs(dx);
	if(YB==14)
		dy=-abs(dy);

	if((dx!=0)&&!CanEnter(View,dx,0))
		dx=0;
	if((dy!=0)&&!CanEnter(View,0,dy))
		dy=0;
	LastXAleat[n]=dx;
	LastYAleat[n]=dy;
	AppuieTouches(View,dx,dy,NrT);
	bAleat[n]=TRUE;
	return;
}

void AppuieTouches(const struct BotView& View,int DirX,int DirY,int NrT)
{
	const int n=View.Num,XB=View.X,YB=View.Y;
	const int LimitEcart=4;
	if ((XB>0)&&(XB<19)&&(YB>0)&&(YB<14))
	{
		if(DirX>0)
			if((DirY<0)&&(Bombers[n].X-XB*32<LimitEcart)&&View.Cells[XB][YB-1].HasBomb)
				DirY=0;

		if(DirX>0)
			if((DirY>0)&&(Bombers[n].X-XB*32<LimitEcart)&&View.Cells[XB][YB+1].HasBomb)
				DirY=0;

		if(DirX<0)
			if((DirY<0)&&(Bombers[n].X-XB*32>-LimitEcart)&&View.Cells[XB][YB-1].HasBomb)
				DirY=0;

		if(DirX<0)
			if((DirY>0)&&(Bombers[n].X-XB*32>-LimitEcart)&&View.Cells[XB][YB+1].HasBomb)
				DirY=0;


		if(DirY>0)
			if((DirX<0)&&(Bombers[n].Y-YB*32<LimitEcart)&&View.Cells[XB-1][YB].HasBomb)
				DirX=0;

		if(DirY>0)
			if((DirX>0)&&(Bombers[n].Y-YB*32<LimitEcart)&&View.Cells[XB+1][YB].HasBomb)
				DirX=0;

		if(DirY<0)
			if((DirX<0)&&(Bombers[n].Y-YB*32>-LimitEcart)&&View.Cells[XB-1][YB].HasBomb)
				DirX=0;

		if(DirY<0)
			if((DirX>0)&&(Bombers[n].Y-YB*32>-LimitEcart)&&View.Cells[XB+1][YB].HasBomb)
				DirX=0;
	}

		if(DirX>0)
			if(CanEnter(View,1,0))
				RIGHTlck[NrT]=TRUE;

		if(DirX<0)
			if(CanEnter(View,-1,0))
				LEFTlck[NrT]=TRUE;

		if(DirY>0)
			if(CanEnter(View,0,1))
				DOWNlck[NrT]=TRUE;

		if(DirY<0)
			if(CanEnter(View,0,-1))
				UPlck[NrT]=TRUE;

		if(NextRandom(Dice)%2)
		{
			if ((LEFTlck[NrT]==TRUE)||(RIGHTlck[NrT]==TRUE))
				UPlck[NrT]=DOWNlck[NrT]=0;
		}
		else
		{
			if ((UPlck[NrT]==TRUE)||(DOWNlck[NrT]==TRUE))
				LEFTlck[NrT]=RIGHTlck[NrT]=0;
		}
return;
}

void DelayedKeypress(int NrT)
{
	if(BotLatency==0)
		return;
	if((RIGHTlck[NrT]!=lRIGHTlck[NrT])
		||(LEFTlck[NrT]!=lLEFTlck[NrT])
		||(UPlck[NrT]!=lUPlck[NrT])
		||(DOWNlck[NrT]!=lDOWNlck[NrT])
		||(F1lck[NrT]!=lF1lck[NrT])
		||(F2lck[NrT]!=lF2lck[NrT]))
	{
		if(timernkey[NrT]==0)
		{
			timernkey[NrT]=TickCount()+BotLatency+int(lrint(pow(NextRandom(Dice)%BotLatency,2)/BotLatency));
			RIGHTlck[NrT]=0;
			LEFTlck[NrT]=0;
			UPlck[NrT]=0;
			DOWNlck[NrT]=0;
			F1lck[NrT]=0;
			F2lck[NrT]=0;
		}
		else
			if(TickCount()<timernkey[NrT])
			{
				RIGHTlck[NrT]=0;
				LEFTlck[NrT]=0;
				UPlck[NrT]=0;
				DOWNlck[NrT]=0;
				F1lck[NrT]=0;
				F2lck[NrT]=0;
			}
			else
			{
				lRIGHTlck[NrT]=RIGHTlck[NrT]; //keypress ici
				lLEFTlck[NrT]=LEFTlck[NrT];
				lUPlck[NrT]=UPlck[NrT];
				lDOWNlck[NrT]=DOWNlck[NrT];
				lF1lck[NrT]=F1lck[NrT];
				lF2lck[NrT]=F2lck[NrT];
				timernkey[NrT]=0;
			}
	}
	else
		timernkey[NrT]=0;
	return;
}

void DirAleat(int* pdx,int* pdy)
{
	if(NextRandom(Dice)%2)
	{
		*pdx=(int)_copysign(1,NextRandom(Dice)%4-1.5);
		*pdy=0;
	}
	else
	{
		*pdx=0;
		*pdy=(int)_copysign(1,NextRandom(Dice)%4-1.5);
	}
	return;
}
