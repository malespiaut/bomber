//All of a match that its programs must agree on, as a text. It does not use the comparison of the
//game: a field that this one forgets is found
#ifndef _GAMETEXT_H_
#define _GAMETEXT_H_
#include <cstdarg>
#include <cstdio>
#include <string>
#include "core/game.h"

inline void AddLine(std::string& Text,const char* szFormat,...) __attribute__((format(printf,2,3)));
inline void AddLine(std::string& Text,const char* szFormat,...)
{
	char Line[256];
	va_list Values;
	va_start(Values,szFormat);
	vsnprintf(Line,sizeof(Line),szFormat,Values);
	va_end(Values);
	Text=Text+Line+"\n";
}

//Without the places of the players and the pictures, which go or follow in another way
inline std::string TextOf(const Game& G)
{
	std::string Text;
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			const Tile& T=G.Tiles[x][y];
			AddLine(Text,"cell %d,%d: %d bonus %d floor %d blocked %d",x,y,T.Type,T.Bonus,T.FloorPicture,T.Blocked);
		}
	}
	for(int p=0;p<G.NumPlayers;p++)
	{
		const Bomber& P=G.Bombers[p];
		AddLine(Text,"player %d: %s, team %d, in %d, dead %d, bot %d, colour %d",p,P.Name,P.Team,P.InGame,P.Look==LOOK_DEAD,P.Keys>=FIRST_BOT_KEYS,P.Color);
		AddLine(Text,"kit %d/%d reach %d mines %d fuse %d since %u",P.BombsLeft,P.MaxBombs,P.Reach,P.MinesLeft,P.FuseType,unsigned(P.FuseAt));
		AddLine(Text,"remote %d, fakes %d, steering %d since %u",P.HasRemote,P.HasFakes,P.Steering,unsigned(P.ReversedAt));
		AddLine(Text,"kills %d suicides %d rounds %u",P.Kills,P.Suicides,unsigned(P.Rounds));
	}
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		for(int b=0;b<MAX_BOMBS;b++)
		{
			const Bomb& B=G.Bombs[p][b];
			if(B.InUse)
			{
				AddLine(Text,"bomb %d/%d: %d,%d picture %d each %d ms, lit %u reach %d/%d explodes %d",p,b,B.X,B.Y,B.FirstPicture,B.PictureMs,unsigned(B.LitAt),B.Reach,B.TriggerReach,B.MustExplode);
			}
		}
		for(int b=0;b<MAX_BLASTS;b++)
		{
			const Blast& B=G.Blasts[p][b];
			if(B.InUse)
			{
				AddLine(Text,"blast %d/%d: %d,%d type %d each %u ms, lit %u",p,b,B.X,B.Y,B.Type,unsigned(B.PictureMs),unsigned(B.LitAt));
			}
		}
	}
	AddLine(Text,"round %u since %u won %u",unsigned(G.Round),unsigned(G.StartedAt),unsigned(G.WonAt));
	AddLine(Text,"sudden %d walls %u column %d, %d s left",G.IsSudden,unsigned(G.WallsAt),G.WallColumn,G.SecondsLeft);
	for(const SavedScore& S: G.Scores)
	{
		AddLine(Text,"left: %s %u %u %u",S.Name,unsigned(S.Kills),unsigned(S.Suicides),unsigned(S.Rounds));
	}
	return Text;
}
#endif
