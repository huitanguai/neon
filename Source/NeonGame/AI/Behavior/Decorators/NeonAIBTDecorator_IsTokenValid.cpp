#include "NeonAIBTDecorator_IsTokenValid.h"

#include "AI/NeonAICommon.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

UNeonAIBTDecorator_IsTokenValid::UNeonAIBTDecorator_IsTokenValid()
{
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();
	NodeName = TEXT("IsTokenValid");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTDecorator_IsTokenValid, TargetActorKey), AActor::StaticClass());
	bAllowAbortChildNodes = false;
}

void UNeonAIBTDecorator_IsTokenValid::PostLoad()
{
	Super::PostLoad();
	bNotifyTick = (FlowAbortMode != EBTFlowAbortMode::None);
}

void UNeonAIBTDecorator_IsTokenValid::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTDecorator_IsTokenValid::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTDecorator_IsTokenValidMemory>(NodeMemory, InitType);
}

void UNeonAIBTDecorator_IsTokenValid::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTDecorator_IsTokenValidMemory>(NodeMemory, CleanupType);
}

uint16 UNeonAIBTDecorator_IsTokenValid::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTDecorator_IsTokenValidMemory);
}

bool UNeonAIBTDecorator_IsTokenValid::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
	{
		if (AActor* TargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKey.SelectedKeyName)))
		{
			if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor))
			{
				return AIInteractionTargetComponent->CanUseTokens(CheckTokens);
			}
		}
	}
	return false;
}

void UNeonAIBTDecorator_IsTokenValid::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	if (FNeonAIBTDecorator_IsTokenValidMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsTokenValidMemory>(NodeMemory))
	{
		MyMemory->bLastRawResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
	}
}

void UNeonAIBTDecorator_IsTokenValid::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
}

void UNeonAIBTDecorator_IsTokenValid::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	if (FNeonAIBTDecorator_IsTokenValidMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsTokenValidMemory>(NodeMemory))
	{
		const bool bResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
		if (bResult != MyMemory->bLastRawResult)
		{
			MyMemory->bLastRawResult = bResult;
			OwnerComp.RequestExecution(this);
		}
	}
}
