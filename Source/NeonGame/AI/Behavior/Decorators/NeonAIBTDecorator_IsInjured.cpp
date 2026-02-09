#include "NeonAIBTDecorator_IsInjured.h"

#include "AIController.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"

UNeonAIBTDecorator_IsInjured::UNeonAIBTDecorator_IsInjured()
{
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();
	NodeName = TEXT("IsInjured");
}

void UNeonAIBTDecorator_IsInjured::PostLoad()
{
	Super::PostLoad();
	bNotifyTick = (FlowAbortMode != EBTFlowAbortMode::None);
}

bool UNeonAIBTDecorator_IsInjured::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
                                                              uint8* NodeMemory) const
{
	if (AAIController* Controller = OwnerComp.GetAIOwner())
	{
		if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Controller->GetPawn()))
		{
			return UNeonAIBlueprintLibrary::CheckNeonAIInjuredCondition(NeonAICharacter, QueryDefinition);
		}
	}
	return false;
}

void UNeonAIBTDecorator_IsInjured::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FNeonAIBTDecorator_IsInjuredMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsInjuredMemory>(NodeMemory);
	MyMemory->bLastRawResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
}

void UNeonAIBTDecorator_IsInjured::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
                                                    EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTDecorator_IsInjuredMemory>(NodeMemory, InitType);
}

void UNeonAIBTDecorator_IsInjured::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTDecorator_IsInjuredMemory>(NodeMemory, CleanupType);
}

uint16 UNeonAIBTDecorator_IsInjured::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTDecorator_IsInjuredMemory);
}

void UNeonAIBTDecorator_IsInjured::OnNodeDeactivation(FBehaviorTreeSearchData& SearchData,
	EBTNodeResult::Type NodeResult)
{
	Super::OnNodeDeactivation(SearchData, NodeResult);
}

void UNeonAIBTDecorator_IsInjured::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FNeonAIBTDecorator_IsInjuredMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsInjuredMemory>(NodeMemory);
	const bool bResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
	if (bResult != MyMemory->bLastRawResult)
	{
		MyMemory->bLastRawResult = bResult;
		OwnerComp.RequestExecution(this);
	}
}
