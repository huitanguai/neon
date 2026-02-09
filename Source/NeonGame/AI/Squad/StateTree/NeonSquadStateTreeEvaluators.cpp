#include "NeonSquadStateTreeEvaluators.h"

#include "AI/Squad/NeonSquadController.h"
#include "StateTreeExecutionContext.h"
#include "GameFramework/Actor.h"

FNeonSquadStateTreeEvaluator_Runtime::FNeonSquadStateTreeEvaluator_Runtime()
{
}

void FNeonSquadStateTreeEvaluator_Runtime::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)DeltaTime;
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.SquadController)
	{
		InstanceData.SquadController = Cast<UNeonSquadController>(Context.GetOwner());
	}

	if (InstanceData.SquadController)
	{
		InstanceData.LeaderActor = InstanceData.SquadController->GetLeader();
		if (InstanceData.LeaderActor && InstanceData.LeaderActor->IsActorBeingDestroyed())
		{
			InstanceData.LeaderActor = nullptr;
		}

		const TArray<FNeonSquadMemberInfo>& Members = InstanceData.SquadController->GetMembers();
		InstanceData.LeaderBehaviorState = ENeonAIBehaviorState::Idle;
		InstanceData.LeaderBehaviorGroup = ENeonAIBehaviorStateGroup::Relax;
		bool bFoundLeader = false;

		for (const FNeonSquadMemberInfo& MemberInfo : Members)
		{
			if (!MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
			{
				continue;
			}

			const bool bIsLeader = MemberInfo.bIsLeader
				|| (InstanceData.LeaderActor && InstanceData.LeaderActor == MemberInfo.AgentActor);
			if (bIsLeader && !bFoundLeader)
			{
				InstanceData.LeaderActor = MemberInfo.AgentActor;
				InstanceData.LeaderBehaviorState = MemberInfo.CachedBehaviorState;
				InstanceData.LeaderBehaviorGroup = MemberInfo.CachedBehaviorStateGroup;
				bFoundLeader = true;
				break;
			}
		}
	}
	else
	{
		InstanceData.LeaderActor = nullptr;
		InstanceData.LeaderBehaviorState = ENeonAIBehaviorState::Idle;
		InstanceData.LeaderBehaviorGroup = ENeonAIBehaviorStateGroup::Relax;
	}
}
