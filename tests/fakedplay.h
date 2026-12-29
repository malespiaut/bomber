#ifndef _FAKEDPLAY_H_
#define _FAKEDPLAY_H_
#include <deque>
#include <string>
#include <vector>

//A DirectPlay session in memory: the test queues what peers send and reads what the game sends
struct FakeMsg
{
	DPID idFrom;
	DPID idTo;
	DWORD dwFlags;
	std::string Data;
};

struct FakePlayer
{
	DPID dpid;
	DWORD dwFlags;
	const char* szName;
	std::string Data;
};

const int MAX_EMPTY_POLLS=100;

class FakeDPlay: public IDirectPlay4
{
public:
	std::deque<FakeMsg> Queue;
	std::vector<FakeMsg> Sent;
	std::vector<FakePlayer> Players;
	std::vector<DPID> Destroyed;
	std::string SessionName;
	DPSESSIONDESC2 Desc;
	DWORD dwQueued;
	DPID NextGroup;
	int EmptyPolls;
	void (*OnSend)(const FakeMsg&);

	void Clear(void)
	{
		Queue.clear();
		Sent.clear();
		Players.clear();
		Destroyed.clear();
		SessionName="Test";
		memset(&Desc,0,sizeof(Desc));
		Desc.dwSize=sizeof(Desc);
		dwQueued=0;
		NextGroup=1000;
		EmptyPolls=0;
		OnSend=NULL;
	}

	void Push(DPID idFrom,DPID idTo,const std::string& Data)
	{
		FakeMsg m={idFrom,idTo,0,Data};
		Queue.push_back(m);
	}

	//Number of messages of this type sent, relayed or not
	int CountSent(char Msg)
	{
		int n=0;
		for(size_t s=0;s<Sent.size();s++)
			if(Sent[s].Data[0]==Msg)
				n++;
		return n;
	}

	STDMETHOD_(HRESULT,QueryInterface)(REFIID,void**) {return E_NOINTERFACE;}
	STDMETHOD_(ULONG,AddRef)(void) {return 1;}
	STDMETHOD_(ULONG,Release)(void) {return 1;}

	STDMETHODIMP Receive(LPDPID pFrom,LPDPID pTo,DWORD dwFlags,LPVOID lpData,LPDWORD pSize)
	{
		for(size_t q=0;q<Queue.size();q++)
		{
			FakeMsg m=Queue[q];
			if((dwFlags&DPRECEIVE_FROMPLAYER)&&(m.idFrom!=*pFrom))
				continue;
			if((dwFlags&DPRECEIVE_TOPLAYER)&&(m.idTo!=*pTo))
				continue;
			EmptyPolls=0;
			if(m.Data.size()>*pSize)
			{
				*pSize=m.Data.size();
				return DPERR_BUFFERTOOSMALL;
			}
			memcpy(lpData,m.Data.data(),m.Data.size());
			*pSize=m.Data.size();
			*pFrom=m.idFrom;
			*pTo=m.idTo;
			Queue.erase(Queue.begin()+q);
			return DP_OK;
		}
		if(++EmptyPolls>MAX_EMPTY_POLLS)
		{
			printf("the game waits forever for a message\n");
			fflush(stdout);
			_exit(3);
		}
		return DPERR_NOMESSAGES;
	}

	STDMETHODIMP SendEx(DPID idFrom,DPID idTo,DWORD dwFlags,LPVOID lpData,DWORD dwSize,DWORD,DWORD,LPVOID,LPDWORD)
	{
		FakeMsg m={idFrom,idTo,dwFlags,std::string((char*)lpData,dwSize)};
		Sent.push_back(m);
		if(OnSend)
			OnSend(m);
		return DP_OK;
	}

	STDMETHODIMP SendChatMessage(DPID idFrom,DPID idTo,DWORD,LPDPCHAT)
	{
		return DP_OK;
	}

	STDMETHODIMP GetMessageQueue(DPID,DPID,DWORD,LPDWORD pCount,LPDWORD pBytes)
	{
		*pCount=dwQueued;
		*pBytes=0;
		return DP_OK;
	}

	STDMETHODIMP GetMessageCount(DPID,LPDWORD pCount)
	{
		*pCount=Queue.size();
		return DP_OK;
	}

	STDMETHODIMP CreateGroup(LPDPID pGroup,LPDPNAME,LPVOID,DWORD,DWORD)
	{
		*pGroup=NextGroup++;
		return DP_OK;
	}

	STDMETHODIMP DestroyPlayer(DPID idPlayer)
	{
		Destroyed.push_back(idPlayer);
		return DP_OK;
	}

	STDMETHODIMP EnumPlayers(LPGUID,LPDPENUMPLAYERSCALLBACK2 lpCallback,LPVOID lpContext,DWORD dwFlags)
	{
		for(size_t p=0;p<Players.size();p++)
		{
			if((dwFlags&DPENUMPLAYERS_REMOTE)&&(Players[p].dwFlags&DPPLAYER_LOCAL))
				continue;
			DPNAME Name;
			memset(&Name,0,sizeof(Name));
			Name.dwSize=sizeof(Name);
			Name.lpszShortNameA=(char*)Players[p].szName;
			if(!lpCallback(Players[p].dpid,DPPLAYERTYPE_PLAYER,&Name,0,lpContext))
				break;
		}
		return DP_OK;
	}

	STDMETHODIMP GetPlayerFlags(DPID idPlayer,LPDWORD pFlags)
	{
		for(size_t p=0;p<Players.size();p++)
			if(Players[p].dpid==idPlayer)
			{
				*pFlags=Players[p].dwFlags;
				return DP_OK;
			}
		return DPERR_INVALIDPLAYER;
	}

	STDMETHODIMP GetPlayerData(DPID idPlayer,LPVOID lpData,LPDWORD pSize,DWORD)
	{
		for(size_t p=0;p<Players.size();p++)
			if(Players[p].dpid==idPlayer)
			{
				DWORD dwSize=Players[p].Data.size();
				if(dwSize>*pSize)
				{
					*pSize=dwSize;
					return DPERR_BUFFERTOOSMALL;
				}
				memcpy(lpData,Players[p].Data.data(),dwSize);
				*pSize=dwSize;
				return DP_OK;
			}
		return DPERR_INVALIDPLAYER;
	}

	//Supports nothing
	STDMETHODIMP GetCaps(LPDPCAPS pCaps,DWORD)
	{
		memset(pCaps,0,sizeof(*pCaps));
		pCaps->dwSize=sizeof(*pCaps);
		return DP_OK;
	}

	STDMETHODIMP GetSessionDesc(LPVOID lpData,LPDWORD pSize)
	{
		DWORD dwSize=sizeof(Desc)+SessionName.size()+1;
		if((lpData==NULL)||(*pSize<dwSize))
		{
			*pSize=dwSize;
			return DPERR_BUFFERTOOSMALL;
		}
		char* szName=(char*)lpData+sizeof(Desc);
		strcpy(szName,SessionName.c_str());
		*(DPSESSIONDESC2*)lpData=Desc;
		((DPSESSIONDESC2*)lpData)->lpszSessionNameA=szName;
		return DP_OK;
	}

	STDMETHODIMP SetSessionDesc(LPDPSESSIONDESC2 pDesc,DWORD)
	{
		Desc=*pDesc;
		SessionName=pDesc->lpszSessionNameA;
		return DP_OK;
	}

	//Not used by the tests
	STDMETHODIMP AddPlayerToGroup(DPID, DPID) {return DP_OK;}
	STDMETHODIMP Close() {return DP_OK;}
	STDMETHODIMP CreatePlayer(LPDPID, LPDPNAME, HANDLE, LPVOID, DWORD, DWORD) {return DP_OK;}
	STDMETHODIMP DeletePlayerFromGroup(DPID, DPID) {return DP_OK;}
	STDMETHODIMP DestroyGroup(DPID) {return DP_OK;}
	STDMETHODIMP EnumGroupPlayers(DPID, LPGUID, LPDPENUMPLAYERSCALLBACK2, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP EnumGroups(LPGUID, LPDPENUMPLAYERSCALLBACK2, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP EnumSessions(LPDPSESSIONDESC2, DWORD, LPDPENUMSESSIONSCALLBACK2, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP GetGroupData(DPID, LPVOID, LPDWORD, DWORD) {return DP_OK;}
	STDMETHODIMP GetGroupName(DPID, LPVOID, LPDWORD) {return DP_OK;}
	STDMETHODIMP GetPlayerAddress(DPID, LPVOID, LPDWORD) {return DP_OK;}
	STDMETHODIMP GetPlayerCaps(DPID, LPDPCAPS, DWORD) {return DP_OK;}
	STDMETHODIMP GetPlayerName(DPID, LPVOID, LPDWORD) {return DP_OK;}
	STDMETHODIMP Initialize(LPGUID) {return DP_OK;}
	STDMETHODIMP Open(LPDPSESSIONDESC2, DWORD) {return DP_OK;}
	STDMETHODIMP Send(DPID, DPID, DWORD, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP SetGroupData(DPID, LPVOID, DWORD, DWORD) {return DP_OK;}
	STDMETHODIMP SetGroupName(DPID, LPDPNAME, DWORD) {return DP_OK;}
	STDMETHODIMP SetPlayerData(DPID, LPVOID, DWORD, DWORD) {return DP_OK;}
	STDMETHODIMP SetPlayerName(DPID, LPDPNAME, DWORD) {return DP_OK;}
	STDMETHODIMP AddGroupToGroup(DPID, DPID) {return DP_OK;}
	STDMETHODIMP CreateGroupInGroup(DPID, LPDPID, LPDPNAME, LPVOID, DWORD, DWORD) {return DP_OK;}
	STDMETHODIMP DeleteGroupFromGroup(DPID, DPID) {return DP_OK;}
	STDMETHODIMP EnumConnections(LPCGUID, LPDPENUMCONNECTIONSCALLBACK, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP EnumGroupsInGroup(DPID, LPGUID, LPDPENUMPLAYERSCALLBACK2, LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP GetGroupConnectionSettings(DWORD, DPID, LPVOID, LPDWORD) {return DP_OK;}
	STDMETHODIMP InitializeConnection(LPVOID, DWORD) {return DP_OK;}
	STDMETHODIMP SecureOpen(LPCDPSESSIONDESC2, DWORD, LPCDPSECURITYDESC, LPCDPCREDENTIALS) {return DP_OK;}
	STDMETHODIMP SetGroupConnectionSettings(DWORD, DPID, LPDPLCONNECTION) {return DP_OK;}
	STDMETHODIMP StartSession(DWORD, DPID) {return DP_OK;}
	STDMETHODIMP GetGroupFlags(DPID, LPDWORD) {return DP_OK;}
	STDMETHODIMP GetGroupParent(DPID, LPDPID) {return DP_OK;}
	STDMETHODIMP GetPlayerAccount(DPID, DWORD, LPVOID, LPDWORD) {return DP_OK;}
	STDMETHODIMP GetGroupOwner(DPID, LPDPID) {return DP_OK;}
	STDMETHODIMP SetGroupOwner(DPID, DPID) {return DP_OK;}
	STDMETHODIMP CancelMessage(DWORD, DWORD) {return DP_OK;}
	STDMETHODIMP CancelPriority(DWORD, DWORD, DWORD) {return DP_OK;}
};
#endif
