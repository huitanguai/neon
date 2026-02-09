#include "NeonAIBTDecorator_IsTargetChange.h"

#include "AIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Actor.h"

UNeonAIBTDecorator_IsTargetChange::UNeonAIBTDecorator_IsTargetChange()
{
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();
	NodeName = TEXT("IsTargetChange");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTDecorator_IsTargetChange, TargetActorKey), AActor::StaticClass());
}

void UNeonAIBTDecorator_IsTargetChange::PostLoad()
{
	Super::PostLoad();
	bNotifyTick = (FlowAbortMode != EBTFlowAbortMode::None);
}

void UNeonAIBTDecorator_IsTargetChange::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTDecorator_IsTargetChange::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTDecorator_IsTargetChangeMemory>(NodeMemory, InitType);
}

void UNeonAIBTDecorator_IsTargetChange::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTDecorator_IsTargetChangeMemory>(NodeMemory, CleanupType);
}

uint16 UNeonAIBTDecorator_IsTargetChange::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTDecorator_IsTargetChangeMemory);
}

bool UNeonAIBTDecorator_IsTargetChange::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	if (UNeonAIHatredComponent* HatredComponent = UE::NeonAI::GetHatredComponent(OwnerComp.GetAIOwner()))
	{
		if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
		{
			AActor* LastTargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKey.SelectedKeyName));
			AActor* CurrentTargetActor = HatredComponent->GetHighestHatredScoreTarget().TargetActor;
			return LastTargetActor != CurrentTargetActor;
		}
	}
	return false;
}

void UNeonAIBTDecorator_IsTargetChange::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// FNeonAIBTDecorator_IsTargetChangeMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsTargetChangeMemory>(NodeMemory);
	// MyMemory->bLastRawResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
}

void UNeonAIBTDecorator_IsTargetChange::OnNodeDeactivation(FBehaviorTreeSearchData& SearchData,
	EBTNodeResult::Type NodeResult)
{
	Super::OnNodeDeactivation(SearchData, NodeResult);
}

void UNeonAIBTDecorator_IsTargetChange::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	if (FNeonAIBTDecorator_IsTargetChangeMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsTargetChangeMemory>(NodeMemory))
	{
		const bool bResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
		if (bResult)
		{
			OwnerComp.RequestExecution(this);
		}
	}
}
