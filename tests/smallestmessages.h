//One of each message, in their order, with the smallest values that can be
#ifndef _SMALLESTMESSAGES_H_
#define _SMALLESTMESSAGES_H_
#include "net/messages.h"

inline GameOptions Smallest(void)
{
	GameOptions GO={};
	GO.NBBLAST=1;
	return GO;
}

inline std::vector<Message> SmallestMessages(void)
{
	return {HelloMessage{0},RefusedMessage{RefuseReason(0),0},JoinMessage{JoinKind::Watch,{}},WelcomeMessage{1,1,false,""},
		RulesMessage{Smallest(),""},ChangesMessage{1,0,false,{},{}},PlacesMessage{0,0,0,0,{}},MovesMessage{1,0,{}},
		ChatMessage{0,ChatTo::All,NOBODY_THERE,0,"a"},SaidMessage{0,ChatTo::All,"a"},HeirsMessage{},
		LeavingMessage{LeaveReason::HostLeaves},SkinMessage{},GetBlockMessage{0,0},BlockMessage{0,0,"a"}};
}
#endif
