
#include "NeonTeamAgentBase.h"
#include "LyraLogChannels.h"


ANeonTeamAgentBase::ANeonTeamAgentBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Not support replicated in this class
}

void ANeonTeamAgentBase::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	TeamID = NewTeamID;
}

FGenericTeamId ANeonTeamAgentBase::GetGenericTeamId() const
{
	return TeamID;
}

void ANeonTeamAgentBase::SetTeamId(int32 InTeamId)
{
	SetGenericTeamId(IntegerToGenericTeamId(InTeamId));
}