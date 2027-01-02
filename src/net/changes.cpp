#include "net/changes.h"
#include <cmath>
#include <cstring>
#include <utility>
#include "core/match.h"
#include "core/text.h"

const char* const TEAM_MARKS[NUM_TEAMS+1]={"","\1","\2"};

static BombRecord BombOf(const Game& G,int Owner,int Slot)
{
	const Bomb& B=G.Bombs[Owner][Slot];
	return {uint8_t(Owner),uint8_t(Slot),{B.X,B.Y},B.FirstPicture,B.LitAt,B.Reach,B.TriggerReach,B.MustExplode};
}

static BlastRecord BlastOf(const Game& G,int Owner,int Slot)
{
	const Blast& B=G.Blasts[Owner][Slot];
	return {uint8_t(Owner),uint8_t(Slot),{B.X,B.Y},B.Type,B.LitAt};
}

static PlayerRecord PlayerOf(const Game& G,const Seats& S,int Num)
{
	const Bomber& P=G.Bombers[Num];
	PlayerRecord R={};
	R.Number=Num;
	R.Id=S.Ids[Num];
	R.InGame=P.InGame!=0;
	R.IsDead=P.Look==LOOK_DEAD;
	R.IsBot=P.Keys>=FIRST_BOT_KEYS;
	R.HasRemote=P.HasRemote!=0;
	R.HasFakes=P.HasFakes!=0;
	R.IsReversed=P.Steering<0;
	R.Name=P.Name;
	R.Team=P.Team;
	R.At={uint16_t(lrintf(P.X)),uint16_t(lrintf(P.Y))};
	R.Jump=S.Jumps[Num];
	R.MaxBombs=P.MaxBombs;
	R.BombsLeft=P.BombsLeft;
	R.Reach=P.Reach;
	R.MinesLeft=P.MinesLeft;
	R.FuseType=P.FuseType;
	R.FuseAt=P.FuseAt;
	R.ReversedAt=P.ReversedAt;
	R.Kills=P.Kills;
	R.Suicides=P.Suicides;
	R.Rounds=P.Rounds;
	return R;
}

static MatchRecord MatchOf(const Game& G,const Seats& S)
{
	return {G.Round,G.StartedAt,G.WonAt,G.IsSudden,G.WallsAt,uint8_t(G.WallColumn),uint8_t(G.SecondsLeft),S.Roster};
}

static LeftScoreRecord ScoreOf(const Game& G,int Index)
{
	const SavedScore& S=G.Scores[Index];
	LeftScoreRecord R={uint8_t(Index),VOID_TEAM,S.Name,S.Kills,S.Suicides,S.Rounds};
	for(uint8_t t=RED_TEAM;t<=NUM_TEAMS;t++)
	{
		if(R.Name==TEAM_MARKS[t])
		{
			R.Team=t;
			R.Name.clear();
		}
	}
	return R;
}

//By what goes out: so no field can be forgotten
static bool IsSame(const Record& A,const Record& B)
{
	return WriteMessage(ChangesMessage{1,0,false,{},{A}})==WriteMessage(ChangesMessage{1,0,false,{},{B}});
}

static void CompareTiles(const Game& Known,const Game& Now,std::vector<Record>& Changes)
{
	for(uint8_t x=0;x<BOARD_WIDTH;x++)
	{
		for(uint8_t y=0;y<BOARD_HEIGHT;y++)
		{
			if(memcmp(&Known.Tiles[x][y],&Now.Tiles[x][y],sizeof(Tile))!=0)
			{
				Changes.push_back(TileRecord{{x,y},Now.Tiles[x][y]});
			}
		}
	}
}

//Of bombs or blasts. Describe: BombOf or BlastOf
template<class Gone,class T,size_t Size,class F> static void CompareSlots(const Game& Known,const Game& Now,T (Game::*All)[MAX_PLAYERS][Size],F Describe,std::vector<Record>& Changes)
{
	for(size_t p=0;p<MAX_PLAYERS;p++)
	{
		for(size_t s=0;s<Size;s++)
		{
			const bool WasThere=(Known.*All)[p][s].InUse!=0;
			const bool IsThere=(Now.*All)[p][s].InUse!=0;
			if(IsThere&&(!WasThere||!IsSame(Describe(Known,p,s),Describe(Now,p,s))))
			{
				Changes.push_back(Describe(Now,p,s));
			}
			if(WasThere&&!IsThere)
			{
				Changes.push_back(Gone{uint8_t(p),uint8_t(s)});
			}
		}
	}
}

static void ComparePlayers(const Game& Known,const Seats& KnownSeats,const Game& Now,const Seats& NowSeats,std::vector<Record>& Changes)
{
	for(int p=0;p<Now.NumPlayers;p++)
	{
		const PlayerRecord New=PlayerOf(Now,NowSeats,p);
		PlayerRecord Old=PlayerOf(Known,KnownSeats,p);
		Old.At=New.At;
		if((p>=Known.NumPlayers)||!IsSame(Old,New))
		{
			Changes.push_back(New);
		}
	}
}

std::vector<Record> CompareGames(const Game& Known,const Seats& KnownSeats,const Game& Now,const Seats& NowSeats)
{
	std::vector<Record> Changes;
	CompareTiles(Known,Now,Changes);
	ComparePlayers(Known,KnownSeats,Now,NowSeats,Changes);
	CompareSlots<BombGoneRecord>(Known,Now,&Game::Bombs,BombOf,Changes);
	CompareSlots<BlastGoneRecord>(Known,Now,&Game::Blasts,BlastOf,Changes);
	if(!IsSame(MatchOf(Known,KnownSeats),MatchOf(Now,NowSeats)))
	{
		Changes.push_back(MatchOf(Now,NowSeats));
	}
	for(size_t s=0;s<Now.Scores.size();s++)
	{
		if((s>=Known.Scores.size())||!IsSame(ScoreOf(Known,s),ScoreOf(Now,s)))
		{
			Changes.push_back(ScoreOf(Now,s));
		}
	}
	return Changes;
}

struct EventPair
{
	EventType InGame;
	MatchEventType InMessage;
	int NumPlayers; //That it needs
};

static const EventPair EVENTS[]={
	{EventType::BombExploded,MatchEventType::BombExploded,1},
	{EventType::BonusHeard,MatchEventType::Bonus,1},
	{EventType::CowHeard,MatchEventType::Cow,1},
	{EventType::TeleportHeard,MatchEventType::Teleport,1},
	{EventType::DeathHeard,MatchEventType::Death,1},
	{EventType::BeepHeard,MatchEventType::Beep,0},
	{EventType::PlayerKilled,MatchEventType::Killed,2},
	{EventType::PlayerSuicide,MatchEventType::Suicide,1},
	{EventType::SuddenDeathStarted,MatchEventType::SuddenDeath,0},
};

std::optional<MatchEvent> MessageOf(const Event& E)
{
	for(const EventPair& Pair: EVENTS)
	{
		if(Pair.InGame==E.Type)
		{
			MatchEvent M={Pair.InMessage,NOBODY_THERE,{0,0},NOBODY_THERE};
			M.Player=Pair.NumPlayers>=1?E.Player:M.Player;
			M.Other=Pair.NumPlayers>=2?E.Other:M.Other;
			M.At={uint8_t(E.X),uint8_t(E.Y)};
			return M;
		}
	}
	return std::nullopt;
}

std::optional<Event> EventOf(const MatchEvent& M)
{
	const auto Number=[](uint8_t Player) {return Player==NOBODY_THERE?-1:int(Player);};
	for(const EventPair& Pair: EVENTS)
	{
		if(Pair.InMessage!=M.Type)
		{
			continue;
		}
		const int NumPlayers=(M.Player==NOBODY_THERE)?0:M.Other==NOBODY_THERE?1:2;
		if(NumPlayers<Pair.NumPlayers)
		{
			return std::nullopt;
		}
		return Event{Pair.InGame,Number(M.Player),M.At.X,M.At.Y,0,Number(M.Other)};
	}
	return std::nullopt;
}

void TakeOutPlayer(Game& G,Seats& S,int Num)
{
	RemovePlayer(G,Num);
	for(int p=Num;p<MAX_PLAYERS;p++)
	{
		const bool IsLast=p==MAX_PLAYERS-1;
		S.Ids[p]=IsLast?0:S.Ids[p+1];
		S.Jumps[p]=IsLast?0:S.Jumps[p+1];
	}
}

//Each one changes G and S, or gives false. What a record leaves out is set too

static bool Apply(Game& G,Seats&,const TileRecord& R)
{
	G.Tiles[R.At.X][R.At.Y]=R.Now;
	return true;
}

static bool Apply(Game& G,Seats&,const BombRecord& R)
{
	G.Bombs[R.Owner][R.Slot]={R.At.X,R.At.Y,R.FirstPicture,R.FirstPicture,R.LitAt,FUSE_PICTURE_MS,0,true,R.Reach,R.TriggerReach,R.MustExplode};
	return R.Owner<G.NumPlayers;
}

static bool Apply(Game& G,Seats&,const BombGoneRecord& R)
{
	G.Bombs[R.Owner][R.Slot].InUse=false;
	return true;
}

static bool Apply(Game& G,Seats&,const BlastRecord& R)
{
	const uint8_t FirstPicture=R.Type==TILE_CRATE?1:0;
	G.Blasts[R.Owner][R.Slot]={R.At.X,R.At.Y,FirstPicture,true,R.LitAt,BLAST_PICTURE_MS,R.Type};
	return R.Owner<G.NumPlayers;
}

static bool Apply(Game& G,Seats&,const BlastGoneRecord& R)
{
	G.Blasts[R.Owner][R.Slot].InUse=false;
	return true;
}

static bool Apply(Game& G,Seats& S,const PlayerRecord& R)
{
	if(R.Number>G.NumPlayers)
	{
		return false;
	}
	Bomber& P=G.Bombers[R.Number];
	const bool IsNew=R.Number==G.NumPlayers;
	if(IsNew)
	{
		P={};
		G.NumPlayers++;
	}
	if(IsNew||(R.Jump!=S.Jumps[R.Number]))
	{
		P.X=R.At.X;
		P.Y=R.At.Y;
	}
	S.Ids[R.Number]=R.Id;
	S.Jumps[R.Number]=R.Jump;

	P.InGame=R.InGame;
	if(R.IsDead)
	{
		P.Look=LOOK_DEAD;
	}
	else if(IsNew||(P.Look==LOOK_DEAD))
	{
		P.Look=LOOK_RIGHT;
		P.Sprite=0;
	}
	P.Color=R.Number;
	P.Keys=R.Number+(R.IsBot?FIRST_BOT_KEYS:0);
	P.HasRemote=R.HasRemote;
	P.HasFakes=R.HasFakes;
	P.Steering=R.IsReversed?-1:1;
	CopyText(P.Name,sizeof(P.Name),R.Name.c_str());
	P.Team=R.Team;
	P.MaxBombs=R.MaxBombs;
	P.BombsLeft=R.BombsLeft;
	P.Reach=R.Reach;
	P.MinesLeft=R.MinesLeft;
	P.FuseType=R.FuseType;
	P.FuseAt=R.FuseAt;
	P.ReversedAt=R.ReversedAt;
	P.Kills=R.Kills;
	P.Suicides=R.Suicides;
	P.Rounds=R.Rounds;
	return true;
}

static bool Apply(Game& G,Seats& S,const PlayerLeftRecord& R)
{
	if(R.Number>=G.NumPlayers)
	{
		return false;
	}
	TakeOutPlayer(G,S,R.Number);
	return true;
}

static bool Apply(Game& G,Seats& S,const MatchRecord& R)
{
	G.Round=R.Round;
	G.StartedAt=R.StartedAt;
	G.WonAt=R.WonAt;
	G.IsSudden=R.IsSudden;
	G.WallsAt=R.WallsAt;
	G.WallColumn=R.WallColumn;
	G.SecondsLeft=R.SecondsLeft;
	S.Roster=R.Roster;
	return true;
}

static bool Apply(Game& G,Seats&,const LeftScoreRecord& R)
{
	if(R.Index>G.Scores.size())
	{
		return false;
	}
	if(R.Index==G.Scores.size())
	{
		G.Scores.emplace_back();
	}
	SavedScore& S=G.Scores[R.Index];
	S={};
	CopyText(S.Name,sizeof(S.Name),R.Team==VOID_TEAM?R.Name.c_str():TEAM_MARKS[R.Team]);
	S.Kills=R.Kills;
	S.Suicides=R.Suicides;
	S.Rounds=R.Rounds;
	return true;
}

bool ApplyChanges(Game& Known,Seats& KnownSeats,const ChangesMessage& M)
{
	Game G=M.IsWhole?Game{}:Known;
	Seats S=M.IsWhole?Seats{}:KnownSeats;
	for(const Record& R: M.Records)
	{
		if(!std::visit([&](const auto& One) {return Apply(G,S,One);},R))
		{
			return false;
		}
	}
	G.Now=M.Time;
	CountBombs(G);
	CountBlasts(G);
	Known=std::move(G);
	KnownSeats=S;
	return true;
}
