#include "NeonSquadStateTreeConditions.h"

#include "AI/Squad/NeonSquadController.h"
#include "StateTreeExecutionContext.h"

bool FNeonSquadStateTreeCondition_HasValidLeader::TestCondition(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.SquadController)
	{
		InstanceData.SquadController = Cast<UNeonSquadController>(Context.GetOwner());
	}

	const bool bHasLeader = InstanceData.SquadController ? InstanceData.SquadController->HasValidLeader() : false;
	return InstanceData.bInvert ? !bHasLeader : bHasLeader;
}

bool FNeonSquadStateTreeCondition_CanUpdateFormation::TestCondition(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.SquadController)
	{
		InstanceData.SquadController = Cast<UNeonSquadController>(Context.GetOwner());
	}

	const bool bCanUpdate = InstanceData.SquadController ? InstanceData.SquadController->IsFormationUpdateAllowedLegacy() : false;
	return InstanceData.bInvert ? !bCanUpdate : bCanUpdate;
}
