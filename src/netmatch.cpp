#include "netmatch.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <utility>
#include "core/text.h"
#include "lstrings.h"
#include "net/enettransport.h"

std::string EndText(const Client& C)
{
	char szText[BMAX_PATH];
	switch(C.End())
	{
	case EndReason::None: return "";
	case EndReason::NoAnswer: return LSZ_NOANSWER;
	case EndReason::OtherVersion:
		snprintf(szText,sizeof(szText),LSZ_OTHERVERSIONdd,C.HostVersion(),PROTOCOL_VERSION);
		return szText;
	case EndReason::Full: return LSZ_DP_FULL;
	case EndReason::NoSpectators: return LSZ_NOSPECTATORS;
	case EndReason::TooManySpectators: return LSZ_MANYSPECTATORS;
	case EndReason::NotKnown: return LSZ_LINELOST; //His line to the old host broke, not the game
	case EndReason::Refused: return LSZ_DP_CANTJOIN;
	case EndReason::HostLeft: return LSZ_HOSTLEFT;
	case EndReason::TooManyMessages: return LSZ_DP_EJECTED;
	case EndReason::LineLost: return LSZ_LINELOST;
	case EndReason::WrongMessage: return LSZ_WRONGMESSAGE;
	}
	return LSZ_DP_CANTJOIN;
}

std::string PortText(uint16_t Port)
{
	char szText[BMAX_PATH];
	snprintf(szText,sizeof(szText),LSZ_OTHERPORTd,Port);
	return Port==GAME_PORT?"":szText;
}

void Joining::Start(const std::string& Address,const std::vector<NewPlayer>& New)
{
	pClient.reset();
	pNet.reset();
	Players=New;
	IsTold=false;
	Wanted=ReadAddress(Address);
	Shown=Wanted?LSZ_LOOKSFOR:LSZ_BADADDRESS;
}

bool Joining::Prepare(void)
{
	if(!Wanted->Name.empty()&&!FindComputer(Wanted->Name,Wanted->At.Ip))
	{
		Shown=LSZ_NOCOMPUTER;
		return false;
	}
	OpenError Error;
	pNet=OpenEnet({0,0},Error);
	if(!pNet)
	{
		Shown=LSZ_NONETWORK;
		return false;
	}
	return true;
}

void Joining::Step(uint32_t Now)
{
	if(Wanted&&!IsTold)
	{
		IsTold=true;
		return;
	}
	if(Wanted&&!pNet)
	{
		if(!Prepare())
		{
			Wanted.reset();
		}
		return; //Now is from before the look. The host must not lose that time
	}
	if(Wanted)
	{
		pClient=std::make_unique<Client>(*pNet,Wanted->At,Players,Now);
		Wanted.reset();
		return;
	}
	if(!pClient||IsPlaying())
	{
		return;
	}
	pClient->Step(Now);
	if(pClient->End()!=EndReason::None)
	{
		Shown=EndText(*pClient);
	}
}

void NameTeams(std::vector<SavedScore>& Scores,const char* const (&Names)[NUM_TEAMS+1])
{
	for(SavedScore& S: Scores)
	{
		for(int t=RED_TEAM;t<=NUM_TEAMS;t++)
		{
			if(strcmp(S.Name,TEAM_MARKS[t])==0)
			{
				CopyText(S.Name,sizeof(S.Name),Names[t]);
				break;
			}
		}
	}
}

//As this computer writes it: for Windows, capitals make no other name
static std::optional<std::string> FindSkin(const GameFolders& Folders,const std::string& Name)
{
	if(Name.empty())
	{
		return Name;
	}
	for(const std::string& Skin: ListSkins(Folders))
	{
		if(IsSameName(Skin,Name))
		{
			return Skin;
		}
	}
	return std::nullopt;
}

SkinData ReadSkin(const GameFolders& Folders,const std::string& Name,Sending What)
{
	const SkinData Nothing={{Name,{}},{}};
	SkinData Skin=Nothing;
	if(Name.empty()||(What==Sending::Name))
	{
		return Nothing;
	}
	const std::string Folder=SkinFolder(Folders,Name);
	for(const std::string& File: ListFiles(Folder))
	{
		std::string Data;
		if(!IsSkinFileName(File)||!LoadFileData(Folder+File,Data,MAX_SKIN_FILE)||Data.empty())
		{
			continue;
		}
		Skin.Offer.Files.push_back({File,uint32_t(Data.size())});
		Skin.Files.push_back(std::move(Data));
		if(!ReadMessage(WriteMessage(Skin.Offer))) //It checks as the others will
		{
			return Nothing;
		}
	}
	return Skin;
}

bool SaveSkin(const GameFolders& Folders,const SkinData& Skin)
{
	const std::string ALL=Folders.Data+"skins/",New=ALL+RECEIVED_SKIN,Last=ALL+Skin.Offer.Skin;
	RemoveFolder(New);
	bool IsSaved=MakeFolder(New); //Else it could be a link to elsewhere
	for(size_t f=0;f<Skin.Files.size();f++)
	{
		IsSaved=IsSaved&&SaveFileData(New+"/"+Skin.Offer.Files[f].Name,Skin.Files[f]);
	}
	IsSaved=IsSaved&&!FindSkin(Folders,Skin.Offer.Skin)&&IsNameFree(Last)&&RenameFile(New,Last); //Windows would replace a file
	if(!IsSaved)
	{
		RemoveFolder(New);
	}
	return IsSaved;
}

std::string NetMatch::Open(void)
{
	OpenError Error;
	pNet=OpenFreePort({0,GAME_PORT},NUM_GAME_PORTS,Error);
	return pNet?"":LSZ_NONETWORK;
}

void NetMatch::Begin(Game& G,const HostSetup& Setup)
{
	pHost=std::make_unique<Host>(*pNet,G,Setup);
	Guests.clear();
	News.clear();
	Chat.clear();
	SeeGuests(G);
	News.clear(); //Those of this computer were here first
}

void NetMatch::Follow(Joining&& J)
{
	pNet=std::move(J.pNet);
	pClient=std::move(J.pClient);
	IsSkinSeen=false;
	Guests.clear();
	News.clear();
	Chat.clear();
}

void NetMatch::Stop(uint32_t Now)
{
	using Clock=std::chrono::steady_clock;
	const Clock::time_point Start=Clock::now();
	if(pClient)
	{
		pClient->Leave();
	}
	if(pHost)
	{
		pHost->Close();
	}
	while(pHost&&!pHost->IsClosed())
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
		pHost->Step(Now+std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-Start).count());
	}
	pClient.reset();
	pHost.reset();
	pNet.reset();
}

bool NetMatch::HasOthers(void) const
{
	return std::any_of(Guests.begin(),Guests.end(),[&](const Guest& One) {return One.Id!=Guests[0].Id;});
}

int NetMatch::DelayOf(int Player) const
{
	return pClient?pClient->DelayOf(Player):pHost?pHost->DelayOf(Player):0;
}

const RulesMessage& NetMatch::Rules(void) const
{
	return pClient?pClient->Rules():pHost->AllRules();
}

void NetMatch::SetRules(const GameOptions& Options,const std::string& Map)
{
	if(pHost)
	{
		pHost->SetRules(Options,Map);
	}
}

//By the number of his program: it is never used again at once
void NetMatch::SeeGuests(const Game& G)
{
	const Seats& S=AllSeats();
	std::vector<Guest> Now;
	for(int p=0;p<G.NumPlayers;p++)
	{
		const Bomber& P=G.Bombers[p];
		Now.push_back({S.Ids[p],P.Name,P.Kills,P.Suicides,P.Team,P.Color,P.Keys>=FIRST_BOT_KEYS});
	}
	const auto Tell=[&](const std::vector<Guest>& All,const std::vector<Guest>& Others,const auto& TextOf)
	{
		for(const Guest& One: All)
		{
			if(std::none_of(Others.begin(),Others.end(),[&](const Guest& Other) {return Other.Id==One.Id;}))
			{
				char szText[BMAX_PATH];
				TextOf(szText,One);
				News.push_back(szText);
			}
		}
	};
	if(!Guests.empty())
	{
		Tell(Guests,Now,[](char (&szText)[BMAX_PATH],const Guest& One) {snprintf(szText,BMAX_PATH,LSZ_DP_sGOESWdANDd,One.Name.c_str(),One.Kills,One.Suicides);});
		Tell(Now,Guests,[](char (&szText)[BMAX_PATH],const Guest& One) {snprintf(szText,BMAX_PATH,LSZ_DP_sENTERED,One.Name.c_str());});
	}
	Guests=std::move(Now);
}

std::vector<std::string> NetMatch::TakeNews(void)
{
	return std::exchange(News,{});
}

std::optional<std::string> NetMatch::NewSkin(const GameFolders& Folders,bool MayReceive)
{
	if(!pClient||!pClient->Skin())
	{
		return std::nullopt;
	}
	const std::string& Name=pClient->Skin()->Skin;
	if(!IsSkinSeen)
	{
		IsSkinSeen=true;
		const std::optional<std::string> Own=FindSkin(Folders,Name);
		if(!Own&&MayReceive&&CanBeSkin(Name))
		{
			pClient->GetSkin();
		}
		return Own;
	}
	const std::optional<SkinData> New=IsQuiet?pClient->TakeSkin():std::nullopt;
	return New&&SaveSkin(Folders,*New)?FindSkin(Folders,Name):std::nullopt;
}

int NetMatch::NumberOf(uint8_t Id,int Nth) const
{
	for(size_t g=0;g<Guests.size();g++)
	{
		if((Guests[g].Id==Id)&&(Nth--==0))
		{
			return g;
		}
	}
	return -1;
}

ChatWay NetMatch::NextWay(const ChatWay& Way) const
{
	const int Own=NumberOf(OwnId(),Way.From);
	const uint8_t Team=Own<0?VOID_TEAM:Guests[Own].Team;
	const auto IsMate=[&](const Guest& One) {return (One.Id!=OwnId())&&(One.Team==Team);};
	std::vector<ChatWay> All={{Way.From,ChatTo::All,0,0,""}};
	if((Team!=VOID_TEAM)&&std::any_of(Guests.begin(),Guests.end(),IsMate))
	{
		All.push_back({Way.From,ChatTo::Team,0,0,""});
	}
	for(size_t g=0;g<Guests.size();g++)
	{
		const uint8_t Id=Guests[g].Id;
		if((Id!=OwnId())&&!Guests[g].IsBot)
		{
			const int Nth=std::count_if(Guests.begin(),Guests.begin()+g,[&](const Guest& One) {return One.Id==Id;});
			All.push_back({Way.From,ChatTo::Player,Id,Nth,Guests[g].Name});
		}
	}
	const auto IsSame=[&](const ChatWay& One) {return (One.To==Way.To)&&(One.Id==Way.Id)&&(One.Nth==Way.Nth);};
	const size_t Now=std::find_if(All.begin(),All.end(),IsSame)-All.begin();
	return All[Now+1<All.size()?Now+1:0];
}

//Name (to whom): text
static std::string ChatStart(const std::string& Name,const std::string& To)
{
	return Name+(To.empty()?"":" ("+To+")")+": ";
}

static std::string ReceiverText(const ChatWay& Way)
{
	char szText[BMAX_PATH];
	snprintf(szText,sizeof(szText),LSZ_TOs,Way.Name.c_str());
	return Way.To==ChatTo::All?LSZ_TOALL:Way.To==ChatTo::Team?LSZ_TOTEAM:szText;
}

ChatLine NetMatch::StartOf(const ChatWay& Way) const
{
	const int Own=NumberOf(OwnId(),Way.From);
	const Guest Writer=Own<0?Guest{}:Guests[Own];
	return {ChatStart(Writer.Name,ReceiverText(Way)),Writer.Color};
}

std::string NetMatch::Say(uint32_t Now,const ChatWay& Way,const std::string& Text)
{
	const int Own=NumberOf(OwnId(),Way.From);
	const int To=Way.To==ChatTo::Player?NumberOf(Way.Id,Way.Nth):NOBODY_THERE;
	const std::string Clean=CleanText(Text,BMAX_PATH-1);
	if((Own<0)||Clean.empty())
	{
		return "";
	}
	if(To<0)
	{
		char szText[BMAX_PATH];
		snprintf(szText,sizeof(szText),LSZ_NOTHEREs,Way.Name.c_str());
		return szText;
	}
	if(!Limit.Take(Now))
	{
		return LSZ_TOOMUCHCHAT;
	}
	const ChatMessage M={uint8_t(Way.From),Way.To,uint8_t(To),AllSeats().Roster,Clean};
	pClient?pClient->Say(M):pHost->Say(M);
	Chat.push_back({ChatStart(Guests[Own].Name,Way.To==ChatTo::All?"":ReceiverText(Way))+Clean,Guests[Own].Color});
	return "";
}

std::vector<ChatLine> NetMatch::TakeChat(void)
{
	for(const HeardText& T: pClient?pClient->TakeHeard():pHost?pHost->TakeHeard():std::vector<HeardText>())
	{
		const char* const szTo=T.To==ChatTo::All?"":T.To==ChatTo::Team?LSZ_TOTEAM:LSZ_TOYOU;
		Chat.push_back({ChatStart(T.From.empty()?LSZ_HOST:T.From,szTo)+T.Text,T.Color});
	}
	return std::exchange(Chat,{});
}

void NetMatch::Step(uint32_t Now,Game& G,const StepInput& Keys)
{
	if(pHost)
	{
		pHost->Step(Now,Keys);
	}
	if(pClient)
	{
		pClient->Step(Now,G.StepSeconds,Keys);
		if(!pClient->IsPlaying()&&(pClient->End()!=EndReason::HostLeft)) //Who leaves tells the last scores
		{
			return; //The last picture stays
		}
		const Random Dice=G.Dice;
		G=pClient->Picture();
		G.Dice=Dice;
		const auto Walks=[&](const Bomber& P)
		{
			return (AllSeats().Ids[&P-G.Bombers]==OwnId())&&(P.Keys<FIRST_BOT_KEYS)&&(P.Look!=LOOK_DEAD);
		};
		IsQuiet=(G.Round!=LastRound)||std::none_of(G.Bombers,G.Bombers+G.NumPlayers,Walks);
		LastRound=G.Round;
	}
	SeeGuests(G);
}
