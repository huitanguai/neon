#include "NeonAIBTDecorator_IsInSightSense.h"

#include "AIController.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UNeonAIBTDecorator_IsInSightSense::UNeonAIBTDecorator_IsInSightSense()
{
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();
	NodeName = TEXT("IsInSight");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTDecorator_IsInSightSense, TargetActorKey), AActor::StaticClass());
	
}

void UNeonAIBTDecorator_IsInSightSense::PostLoad()
{
	Super::PostLoad();
	bNotifyTick = (FlowAbortMode != EBTFlowAbortMode::None);
}

void UNeonAIBTDecorator_IsInSightSense::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTDecorator_IsInSightSense::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
                                                         EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAibtDecorator_IsInSightSenseMemory>(NodeMemory, InitType);
}

void UNeonAIBTDecorator_IsInSightSense::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAibtDecorator_IsInSightSenseMemory>(NodeMemory, CleanupType);
}

uint16 UNeonAIBTDecorator_IsInSightSense::GetInstanceMemorySize() const
{
	return sizeof(FNeonAibtDecorator_IsInSightSenseMemory);
}

bool UNeonAIBTDecorator_IsInSightSense::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
	{
		if (AActor* TargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKey.SelectedKeyName)))
		{
			if (AAIController* Controller = OwnerComp.GetAIOwner())
			{
				return UNeonAIBlueprintLibrary::WasTargetInAISightSense(Controller, TargetActor, bUseTimeWindow ? TimeWindow : 0.f, bUseStimulusTime);
			}
		}
	}
	// Fallback to false if no valid target actor is found
	return false;
}

void UNeonAIBTDecorator_IsInSightSense::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FNeonAibtDecorator_IsInSightSenseMemory* MyMemory = CastInstanceNodeMemory<FNeonAibtDecorator_IsInSightSenseMemory>(NodeMemory);
	MyMemory->bLastRawResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
}

void UNeonAIBTDecorator_IsInSightSense::OnNodeDeactivation(FBehaviorTreeSearchData& SearchData,
	EBTNodeResult::Type NodeResult)
{
	Super::OnNodeDeactivation(SearchData, NodeResult);
}

void UNeonAIBTDecorator_IsInSightSense::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	if (FNeonAibtDecorator_IsInSightSenseMemory* MyMemory = CastInstanceNodeMemory<FNeonAibtDecorator_IsInSightSenseMemory>(NodeMemory))
	{
		const bool bResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
		if (bResult != MyMemory->bLastRawResult)
		{
			MyMemory->bLastRawResult = bResult;
			OwnerComp.RequestExecution(this);
		}
	}
}

FString UNeonAIBTDecorator_IsInSightSense::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s: is %s in perception sight")
		, *Super::GetStaticDescription(), *TargetActorKey.SelectedKeyName.ToString());
}
