#include "net/messages.h"
#include <algorithm>
#include <cstring>
#include "core/bomb.h"
#include "core/text.h"
#include "net/bytes.h"

static const uint32_t MAGIC=0x424d4f42; //"BOMB"
static const size_t MAX_NAME=BMAX_NAME-1; //In bytes
static const size_t MAX_TEXT=BMAX_PATH-1;
static const size_t MAX_FILE_NAME=63;
static const int MAX_LEFT_SCORES=8;
static const int MAX_COUNTDOWN=5; //In seconds
static const uint32_t FIRST_GROUP_ADDRESS=0xe0000000; //224.0.0.0: it and those above are not one computer

bool IsSkinFileName(const std::string& Name)
{
	const size_t Dot=Name.rfind('.');
	const std::string Type=Dot==std::string::npos?"":Name.substr(Dot);
	return IsPathPart(Name)&&(Name.size()<=MAX_FILE_NAME)&&(IsSameName(Type,".bmp")||IsSameName(Type,".wav")||IsSameName(Type,".txt"));
}

static bool IsSkinOffer(const SkinMessage& M)
{
	if(M.Skin.empty())
	{
		return M.Files.empty();
	}
	if(!IsPathPart(M.Skin)||(M.Skin[0]=='~')) //The game uses ~ for a skin that is not complete
	{
		return false;
	}

	uint32_t Total=0; //Of 16 sizes that are in their range: it fits
	for(size_t f=0;f<M.Files.size();f++)
	{
		Total+=M.Files[f].Size;
		for(size_t Other=0;Other<f;Other++)
		{
			if(IsSameName(M.Files[f].Name,M.Files[Other].Name))
			{
				return false;
			}
		}
	}
	return Total<=MAX_SKIN_TOTAL;
}

static bool IsInLimits(const GameOptions& GO)
{
	GameOptions Limited;
	memcpy(&Limited,&GO,sizeof(GO)); //Also the unused bytes
	LimitGameOptions(&Limited);
	return memcmp(&Limited,&GO,sizeof(GO))==0;
}

//Each function describes one thing, to write or to read it: V is a Writer or a Reader. The order of
//the lines is the order of the bytes, and the two numbers are the smallest and the largest value

template<class Visitor> static void Visit(Visitor& V,Cell& C)
{
	V.U8(C.X,0,BOARD_WIDTH-1);
	V.U8(C.Y,0,BOARD_HEIGHT-1);
}

template<class Visitor> static void Visit(Visitor& V,PixelPlace& P)
{
	const int HALF=TILE_PIXELS/2; //Nobody passes the middle of the last cell
	V.U16(P.X,HALF,BOARD_WIDTH*TILE_PIXELS-HALF);
	V.U16(P.Y,HALF,BOARD_HEIGHT*TILE_PIXELS-HALF);
}

//In two bits: 0 none, 1 back, 2 forward
static uint8_t WayBits(int8_t Way)
{
	return Way<0?1:2*Way;
}

static int8_t WayOf(uint8_t Bits)
{
	return Bits==1?-1:Bits/2;
}

template<class Visitor> static void Visit(Visitor& V,Walk& W)
{
	uint8_t Byte=W.Look|(WayBits(W.X)<<4)|(WayBits(W.Y)<<6);
	V.U8(Byte);
	W.Look=Byte&15;
	W.X=WayOf((Byte>>4)&3);
	W.Y=WayOf(Byte>>6);
	V.Check((W.Look>=LOOK_LEFT)&&(W.Look<=LOOK_DOWN)&&(((Byte>>4)&3)!=3)&&((Byte>>6)!=3));
}

template<class Visitor> static void VisitPlayer(Visitor& V,uint8_t& Number)
{
	V.U8(Number);
	V.Check((Number<MAX_PLAYERS)||(Number==NOBODY_THERE));
}

template<class Visitor> static void Visit(Visitor& V,HelloMessage& M)
{
	uint32_t Magic=MAGIC;
	V.U32(Magic,MAGIC,MAGIC);
	V.U16(M.Version);
}

template<class Visitor> static void Visit(Visitor& V,RefusedMessage& M)
{
	V.U8(M.Reason);
	V.U16(M.Version);
}

template<class Visitor> static void Visit(Visitor& V,JoinMessage& M)
{
	V.U8(M.Kind,0,uint32_t(JoinKind::ComeBack));
	const bool IsPlayer=M.Kind==JoinKind::Play;
	V.List(M.Players,IsPlayer?1:0,IsPlayer?MAX_PLAYERS:0,[&](NewPlayer& P)
	{
		V.Text(P.Name,MAX_NAME,1);
		V.U8(P.Team,VOID_TEAM,NUM_TEAMS);
		V.Flags(P.IsBot);
	});
}

template<class Visitor> static void Visit(Visitor& V,WelcomeMessage& M)
{
	V.U8(M.Id,1,UINT8_MAX);
	V.U8(M.HostId,1,UINT8_MAX);
	V.Flags(M.Migrates);
	V.Text(M.Game,MAX_NAME);
}

template<class Visitor> static void Visit(Visitor& V,RulesMessage& M)
{
	GameOptions& GO=M.Options;
	for(uint8_t& Chance: GO.BonusRepart)
	{
		V.U8(Chance);
	}
	for(uint8_t& Start: GO.StartPos)
	{
		V.U8(Start);
	}
	V.U8(GO.NBBOMB);
	V.U8(GO.NBBLAST);
	V.U8(GO.BLOC_COND);
	V.U8(GO.SIMULBOMB);
	V.U8(GO.NBMINE);
	V.U8(GO.MORTPNT);
	V.U8(GO.AKPNT);
	V.Flags(GO.RETNUCL,GO.DISPRETNUCL,GO.CANREV,GO.TEAMPLAY);
	V.U32(GO.REV_TOUT);
	V.U32(GO.MCH_TOUT);
	V.U32(GO.SDDEATH_TOUT);
	uint8_t BotLevel=GO.BOTLEVEL;
	V.U8(BotLevel);
	GO.BOTLEVEL=BotLevel;
	V.Check(IsInLimits(GO));
	V.Text(M.Map,MAX_TEXT);
	V.Check(M.Map.empty()||IsPathPart(M.Map)); //The next host opens it
}

template<class Visitor> static void Visit(Visitor& V,MatchEvent& E)
{
	V.U8(E.Type,uint32_t(MatchEventType::BombExploded),uint32_t(MatchEventType::SuddenDeath));
	VisitPlayer(V,E.Player);
	Visit(V,E.At);
	VisitPlayer(V,E.Other);
}

template<class Visitor> static void Visit(Visitor& V,TileRecord& R)
{
	Visit(V,R.At);
	V.U8(R.Now.Type,TILE_WALL,TILE_FLOOR);
	V.U8(R.Now.Bonus,0,NUM_BONUS);
	V.U8(R.Now.FloorPicture,0,15);
	V.U8(R.Now.Blocked,0,BLOCKED_BY_BOMB|BLOCKED_BY_BLAST);
}

template<class Visitor> static void Visit(Visitor& V,BombGoneRecord& R)
{
	V.U8(R.Owner,0,MAX_PLAYERS-1);
	V.U8(R.Slot,0,MAX_BOMBS-1);
}

template<class Visitor> static void Visit(Visitor& V,BombRecord& R)
{
	V.U8(R.Owner,0,MAX_PLAYERS-1);
	V.U8(R.Slot,0,MAX_BOMBS-1);
	Visit(V,R.At);
	V.U8(R.FirstPicture);
	V.Check((R.FirstPicture==PICTURE_LONG)||(R.FirstPicture==PICTURE_NORMAL)||(R.FirstPicture==PICTURE_SHORT)
		||(R.FirstPicture==PICTURE_REMOTE)||(R.FirstPicture==PICTURE_MINE));
	V.U32(R.LitAt);
	V.U8(R.Reach,0,MAX_REACH);
	V.U8(R.TriggerReach,0,MAX_REACH);
	V.U8(R.MustExplode,0,2);
}

template<class Visitor> static void Visit(Visitor& V,BlastGoneRecord& R)
{
	V.U8(R.Owner,0,MAX_PLAYERS-1);
	V.U8(R.Slot,0,MAX_BLASTS-1);
}

template<class Visitor> static void Visit(Visitor& V,BlastRecord& R)
{
	V.U8(R.Owner,0,MAX_PLAYERS-1);
	V.U8(R.Slot,0,MAX_BLASTS-1);
	Visit(V,R.At);
	V.U8(R.Type,TILE_CRATE,TILE_FLOOR);
	V.U32(R.LitAt);
}

template<class Visitor> static void Visit(Visitor& V,PlayerRecord& R)
{
	V.U8(R.Number,0,MAX_PLAYERS-1);
	V.U8(R.Id,1,UINT8_MAX);
	V.Flags(R.InGame,R.IsDead,R.IsBot,R.HasRemote,R.HasFakes,R.IsReversed);
	V.Text(R.Name,MAX_NAME,1);
	V.U8(R.Team,VOID_TEAM,NUM_TEAMS);
	Visit(V,R.At);
	V.U8(R.Jump);
	V.U8(R.MaxBombs,0,MAX_BOMBS);
	V.U8(R.BombsLeft,0,MAX_BOMBS);
	V.U8(R.Reach,0,MAX_REACH);
	V.U8(R.MinesLeft,0,MAX_BOMBS);
	V.U8(R.FuseType);
	V.Check((R.FuseType==BOMB_NORMAL)||(R.FuseType==BOMB_LONG)||(R.FuseType==BOMB_SHORT));
	V.U32(R.FuseAt);
	V.U32(R.ReversedAt);
	V.U16(R.Kills);
	V.U16(R.Suicides);
	V.U32(R.Rounds);
}

template<class Visitor> static void Visit(Visitor& V,PlayerLeftRecord& R)
{
	V.U8(R.Number,0,MAX_PLAYERS-1);
}

template<class Visitor> static void Visit(Visitor& V,MatchRecord& R)
{
	V.U32(R.Round);
	V.U32(R.StartedAt);
	V.U32(R.WonAt);
	V.Flags(R.IsSudden);
	V.U32(R.WallsAt);
	V.U8(R.WallColumn,0,BOARD_WIDTH/2);
	V.U8(R.SecondsLeft,0,MAX_COUNTDOWN);
	V.U8(R.Roster);
}

template<class Visitor> static void Visit(Visitor& V,LeftScoreRecord& R)
{
	V.U8(R.Index,0,MAX_LEFT_SCORES-1);
	V.U8(R.Team,VOID_TEAM,NUM_TEAMS);
	V.Text(R.Name,MAX_NAME);
	V.Check((R.Team==VOID_TEAM)==!R.Name.empty());
	V.U32(R.Kills);
	V.U32(R.Suicides);
	V.U32(R.Rounds);
}

//One of the types of a variant: its place in the list, then its fields

template<class... Types> static void Visit(Writer& V,std::variant<Types...>& One)
{
	V.U8(One.index()+1);
	std::visit([&](auto& Item) {Visit(V,Item);},One);
}

template<size_t Index=0,class... Types> static void ReadType(Reader& V,std::variant<Types...>& One,size_t Wanted)
{
	if constexpr(Index<sizeof...(Types))
	{
		if(Index==Wanted)
		{
			Visit(V,One.template emplace<Index>());
			return;
		}
		ReadType<Index+1>(V,One,Wanted);
	}
}

template<class... Types> static void Visit(Reader& V,std::variant<Types...>& One)
{
	uint8_t Number=0;
	V.U8(Number,1,sizeof...(Types));
	if(V.IsGood())
	{
		ReadType(V,One,Number-1);
	}
}

template<class Visitor> static void Visit(Visitor& V,ChangesMessage& M)
{
	V.U32(M.Number,1);
	V.U32(M.Time);
	V.Flags(M.IsWhole);
	V.LongList(M.Events,MAX_MATCH_EVENTS,[&](MatchEvent& E) {Visit(V,E);});
	V.LongList(M.Records,UINT16_MAX,[&](Record& R) {Visit(V,R);});
}

template<class Visitor> static void Visit(Visitor& V,PlacesMessage& M)
{
	V.U32(M.Time);
	V.U32(M.LastChange);
	V.U8(M.Roster);
	V.U32(M.Ack);
	V.List(M.Players,0,MAX_PLAYERS,[&](PlayerPlace& P)
	{
		Visit(V,P.At);
		Visit(V,P.Goes);
		V.U16(P.DelayMs);
	});
}

template<class Visitor> static void Visit(Visitor& V,MovesMessage& M)
{
	V.U32(M.First,1);
	V.U8(M.NumPlayers,0,MAX_PLAYERS);
	V.List(M.Samples,0,MAX_SAMPLES,[&](Sample& S)
	{
		V.U32(S.SeenAt);
		S.Players.resize(M.NumPlayers);
		for(OwnPlace& P: S.Players)
		{
			Visit(V,P.At);
			V.U8(P.Jump);
			Visit(V,P.Goes);
			V.U8(P.Does,0,uint32_t(Deed::FakeBomb));
		}
	});
	for(size_t s=1;s<M.Samples.size();s++)
	{
		V.Check(int32_t(M.Samples[s].SeenAt-M.Samples[s-1].SeenAt)>=0);
	}
}

template<class Visitor> static void Visit(Visitor& V,ChatMessage& M)
{
	V.U8(M.From,0,MAX_PLAYERS-1);
	V.U8(M.To,0,uint32_t(ChatTo::Player));
	VisitPlayer(V,M.Player);
	V.Check((M.To==ChatTo::Player)==(M.Player!=NOBODY_THERE));
	V.U8(M.Roster);
	V.Text(M.Text,MAX_TEXT,1);
}

template<class Visitor> static void Visit(Visitor& V,SaidMessage& M)
{
	VisitPlayer(V,M.From);
	V.U8(M.To,0,uint32_t(ChatTo::Player));
	V.Text(M.Text,MAX_TEXT,1);
}

template<class Visitor> static void Visit(Visitor& V,HeirsMessage& M)
{
	V.List(M.Heirs,0,MAX_HEIRS,[&](Heir& H)
	{
		V.U8(H.Id,1,UINT8_MAX);
		V.U32(H.Address,0,FIRST_GROUP_ADDRESS-1);
		V.U16(H.Port,1,UINT16_MAX);
		V.Flags(H.CanHost);
	});
}

template<class Visitor> static void Visit(Visitor& V,LeavingMessage& M)
{
	V.U8(M.Reason,uint32_t(LeaveReason::HostLeaves),uint32_t(LeaveReason::TooManyMessages));
}

template<class Visitor> static void Visit(Visitor& V,SkinMessage& M)
{
	V.Text(M.Skin,MAX_TEXT);
	V.List(M.Files,0,MAX_SKIN_FILES,[&](SkinFile& F)
	{
		V.Text(F.Name,MAX_FILE_NAME);
		V.Check(IsSkinFileName(F.Name));
		V.U32(F.Size,1,MAX_SKIN_FILE);
	});
	V.Check(IsSkinOffer(M));
}

template<class Visitor> static void Visit(Visitor& V,GetBlockMessage& M)
{
	V.U8(M.File,0,MAX_SKIN_FILES-1);
	V.U32(M.From,0,MAX_SKIN_BLOCKS-1);
}

template<class Visitor> static void Visit(Visitor& V,BlockMessage& M)
{
	V.U8(M.File,0,MAX_SKIN_FILES-1);
	V.U32(M.Number,0,MAX_SKIN_BLOCKS-1);
	V.Bytes(M.Data,SKIN_BLOCK,1);
}

std::string CleanText(const std::string& Text,size_t MaxBytes)
{
	std::string Clean;
	const std::string All=ToUtf8(Text);
	const std::vector<size_t> Edges=LetterEdges(All);
	for(size_t e=1;e<Edges.size();e++)
	{
		const std::string Letter=All.substr(Edges[e-1],Edges[e]-Edges[e-1]);
		if(Clean.size()+Letter.size()>MaxBytes)
		{
			break;
		}
		if(!HasControl(Letter))
		{
			Clean+=Letter;
		}
	}
	return Clean;
}

std::vector<NewPlayer> CleanPlayers(std::vector<NewPlayer> Players)
{
	Players.resize(std::min<size_t>(Players.size(),MAX_PLAYERS));
	for(NewPlayer& P: Players)
	{
		P.Name=CleanText(P.Name);
		P.Name=P.Name.empty()?"?":P.Name;
		P.Team=ValidTeam(P.Team);
	}
	return Players;
}

std::string WriteMessage(Message M)
{
	Writer V;
	Visit(V,M);
	return V.Data;
}

std::optional<Message> ReadMessage(const std::string& Data)
{
	if(Data.size()>MAX_MESSAGE)
	{
		return std::nullopt;
	}
	Reader V(Data);
	Message M;
	Visit(V,M);
	if(!V.IsGood()||!V.IsAtEnd())
	{
		return std::nullopt;
	}
	return M;
}
