#include "core/bonus.h"
#include "core/game.h"
#include "core/rules.h"

static const uint32_t BOT_REVERSED_MS=2000; //Bots do not suffer long
static const int NOBODY=-1;

void MoveToTile(Bomber& P,int X,int Y)
{
	P.X=X*TILE_PIXELS+TILE_PIXELS/2;
	P.Y=Y*TILE_PIXELS+TILE_PIXELS/2;
}

void SetFuse(Bomber& P,uint8_t FuseType,uint32_t Since)
{
	P.FuseType=FuseType;
	P.FuseAt=Since;
}

void ReverseKeys(Bomber& P,uint32_t Since,uint32_t Now,const GameRules& Rules)
{
	P.Steering=-1;
	P.ReversedAt=P.Keys<FIRST_BOT_KEYS?Since:BOT_REVERSED_MS+Now-Rules.ReversedMs;
}

void EndBonuses(Bomber& P,uint32_t Now,const GameRules& Rules)
{
	if((P.Steering==-1)&&(Now-P.ReversedAt>=Rules.ReversedMs))
	{
		P.Steering=1;
	}
	if((P.FuseType!=BOMB_NORMAL)&&(Now-P.FuseAt>=Rules.FuseMs))
	{
		P.FuseType=BOMB_NORMAL;
	}
}

void BlowUpNuclear(Game& G,const GameRules& Rules)
{
	for(auto& Column: G.Tiles)
	{
		for(Tile& T: Column)
		{
			const bool IsRemote=(T.Type==TILE_FLOOR)&&(T.Bonus==BONUS_REMOTE_BOMBS);
			if((T.Type==TILE_CRATE)||(IsRemote&&Rules.NuclearRemovesRemote))
			{
				T.Type=TILE_FLOOR;
				T.Bonus=0;
			}
		}
	}

	for(int p=0;p<G.NumPlayers;p++)
	{
		Bomber& P=G.Bombers[p];
		P.BombsLeft+=Rules.MostBombs-P.MaxBombs; //Without those on the board
		P.MaxBombs=Rules.MostBombs;
		P.Reach=MAX_REACH;
		if(Rules.NuclearTakesRemote)
		{
			P.HasRemote=0;
		}
	}
}

static bool IsVictim(const Game& G,int Num,int Other,const GameRules& Rules)
{
	const Bomber& P=G.Bombers[Other];
	return (Other!=Num)&&(P.Look!=LOOK_DEAD)&&!(Rules.IsTeamPlay&&IsSameTeam(G.Bombers[Num],P));
}

//By chance, among the living enemies
static int ChooseVictim(Game& G,int Num,const GameRules& Rules)
{
	bool HasVictim=false;
	for(int p=0;p<G.NumPlayers;p++)
	{
		HasVictim=HasVictim||IsVictim(G,Num,p,Rules);
	}
	if(!HasVictim)
	{
		return NOBODY;
	}

	int p;
	do
	{
		p=NextRandom(G.Dice)%G.NumPlayers;
	}
	while(!IsVictim(G,Num,p,Rules));
	return p;
}

static bool HasFreeCell(const Game& G)
{
	for(int x=0;x<BOARD_WIDTH;x++)
	{
		for(int y=0;y<BOARD_HEIGHT;y++)
		{
			if(!IsBlocked(G,x,y))
			{
				return true;
			}
		}
	}
	return false;
}

static void Teleport(Game& G,int Num,const GameRules& Rules)
{
	if(!HasFreeCell(G)) //Full of fake bombs: the search below would never end
	{
		return;
	}
	int p;
	do
	{
		p=NextRandom(G.Dice)%G.NumPlayers;
	}
	while(G.Bombers[p].Look==LOOK_DEAD);

	int X,Y;
	do
	{
		X=RandomBetween(G.Dice,0,BOARD_WIDTH-1);
		Y=RandomBetween(G.Dice,0,BOARD_HEIGHT-1);
	}
	while(IsBlocked(G,X,Y));

	if(!Rules.IsRemote[p]||Rules.DecidesForAll)
	{
		MoveToTile(G.Bombers[p],X,Y);
		G.Bombers[p].ToldAt-=Rules.TellMs; //The others must know now
	}
	G.Events.push_back({EventType::Teleported,Num,X,Y,0,p});
}

static void ExplodeAll(Game& G)
{
	for(int p=0;p<G.NumPlayers;p++)
	{
		for(int b=0;b<G.NumBombs[p];b++)
		{
			if(G.Bombs[p][b].InUse)
			{
				ExplodeBomb(G,p,b);
			}
		}
	}
}

//The bonuses that hit an enemy. Nothing happens without one
static void HitVictim(Game& G,int Num,uint8_t Bonus,const GameRules& Rules)
{
	const int p=ChooseVictim(G,Num,Rules);
	if(p==NOBODY)
	{
		return;
	}

	EventType Type;
	if(Bonus==BONUS_REVERSED_KEYS)
	{
		ReverseKeys(G.Bombers[p],G.Now,G.Now,Rules);
		Type=EventType::KeysReversed;
	}
	else if(Bonus==BONUS_LONG_FUSE)
	{
		SetFuse(G.Bombers[p],BOMB_LONG,G.Now);
		Type=EventType::LongFuseGiven;
	}
	else
	{
		SetFuse(G.Bombers[p],BOMB_SHORT,G.Now);
		Type=EventType::ShortFuseGiven;
	}
	G.Events.push_back({Type,Num,0,0,0,p});
	G.Events.push_back({EventType::CowHeard,Num,0,0,0,NOBODY});
}

//The bonuses that only change the kit of the player
static bool ChangeKit(Bomber& P,uint8_t Bonus,const GameRules& Rules)
{
	switch(Bonus)
	{
	case BONUS_LONGER_BLAST:
		if(P.Reach<MAX_REACH)
		{
			P.Reach++;
		}
		return true;

	case BONUS_LONGEST_BLAST:
		P.Reach=MAX_REACH;
		return true;

	case BONUS_MORE_BOMBS:
		if(P.MaxBombs<Rules.MostBombs)
		{
			P.MaxBombs++;
			P.BombsLeft++;
		}
		return true;

	case BONUS_MORE_MINES:
		if(P.MinesLeft<Rules.MostBombs)
		{
			P.MinesLeft++;
		}
		return true;

	case BONUS_FAKE_BOMBS:
		P.HasFakes=1;
		return true;

	case BONUS_REMOTE_BOMBS:
		P.HasRemote=1;
		return true;

	case BONUS_NORMAL_FUSE:
		P.FuseType=BOMB_NORMAL;
		if(Rules.NormalFuseEndsReversed)
		{
			P.Steering=1;
		}
		return true;
	}
	return false;
}

static void UseBonus(Game& G,int Num,uint8_t Bonus,const GameRules& Rules)
{
	if(ChangeKit(G.Bombers[Num],Bonus,Rules))
	{
		G.Events.push_back({EventType::BonusHeard,Num,0,0,0,NOBODY});
		return;
	}

	switch(Bonus)
	{
	case BONUS_TELEPORT:
		Teleport(G,Num,Rules);
		G.Events.push_back({EventType::TeleportHeard,Num,0,0,0,NOBODY});
		break;

	case BONUS_SHORT_FUSE:
	case BONUS_LONG_FUSE:
	case BONUS_REVERSED_KEYS:
		HitVictim(G,Num,Bonus,Rules);
		break;

	case BONUS_BLOW_UP_ALL:
		ExplodeAll(G);
		G.Events.push_back({EventType::AllBlownUp,Num,0,0,0,NOBODY});
		G.Events.push_back({EventType::CowHeard,Num,0,0,0,NOBODY});
		break;

	case BONUS_NUCLEAR:
		G.Events.push_back({EventType::NuclearTaken,Num,0,0,0,NOBODY});
		BlowUpNuclear(G,Rules);
		G.Events.push_back({EventType::CowHeard,Num,0,0,0,NOBODY});
		break;
	}
}

void TakeBonus(Game& G,int Num,const GameRules& Rules)
{
	const int X=TileOf(G.Bombers[Num].X);
	const int Y=TileOf(G.Bombers[Num].Y);
	Tile& T=G.Tiles[X][Y];
	if((T.Type!=TILE_FLOOR)||(T.Bonus==0))
	{
		return;
	}
	UseBonus(G,Num,T.Bonus,Rules);
	T.Bonus=0;
	G.Events.push_back({EventType::BonusGone,Num,X,Y,0,NOBODY});
}
