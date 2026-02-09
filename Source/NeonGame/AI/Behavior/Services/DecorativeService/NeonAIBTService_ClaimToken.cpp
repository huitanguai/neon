#include "NeonAIBTService_ClaimToken.h"

#include "AI/NeonAICommon.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

UNeonAIBTService_ClaimToken::UNeonAIBTService_ClaimToken()
{
	NodeName = TEXT("ClaimToken");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_ClaimToken, TargetActorKey), AActor::StaticClass());
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = false;
}

void UNeonAIBTService_ClaimToken::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_ClaimToken::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	if (FNeonAIBTService_ClaimTokenMemory* MyMemory = reinterpret_cast<FNeonAIBTService_ClaimTokenMemory*>(NodeMemory))
	{
		if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
		{
			if (AActor* TargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKey.SelectedKeyName)))
			{
				if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor))
				{
					AIInteractionTargetComponent->NotifyTokensUsed(ClaimTokens, MyMemory->ClaimedTags);
				}
			}
		}
	}
}

void UNeonAIBTService_ClaimToken::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	if (FNeonAIBTService_ClaimTokenMemory* MyMemory = reinterpret_cast<FNeonAIBTService_ClaimTokenMemory*>(NodeMemory))
	{
		if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
		{
			if (AActor* TargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKey.SelectedKeyName)))
			{
				if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor))
				{
					AIInteractionTargetComponent->NotifyTokensFinished(MyMemory->ClaimedTags);
				}
			}
		}
		MyMemory->Reset();
	}
}

uint16 UNeonAIBTService_ClaimToken::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_ClaimTokenMemory);
}

void UNeonAIBTService_ClaimToken::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_ClaimTokenMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_ClaimToken::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_ClaimTokenMemory>(NodeMemory, CleanupType);
}
