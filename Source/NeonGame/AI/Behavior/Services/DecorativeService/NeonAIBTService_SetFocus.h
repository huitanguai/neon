#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "AI/NeonAICommon.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_SetFocus.generated.h"

struct FNeonAIBTService_SetFocusMemory
{
	FVector CachedFocusLocation = FAISystem::InvalidLocation;

	TWeakObjectPtr<AActor> CachedFocusActor;

	uint8 bHasCachedFocus : 1;

	FDelegateHandle BBObserverDelegateHandle;

	void Reset()
	{
		CachedFocusActor.Reset();
		CachedFocusLocation = FAISystem::InvalidLocation;
		bHasCachedFocus = false;
		BBObserverDelegateHandle.Reset();
	}
};

UCLASS(DisplayName="SetFocus", Category="NeonAI", HideCategories=(Advanced, Service))
class UNeonAIBTService_SetFocus : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_SetFocus();
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	EBlackboardNotificationResult OnBlackboardValueChange(const UBlackboardComponent& Blackboard, FBlackboard::FKey ChangedKeyID);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector FocusTargetKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	ENeonAIFocusPriority FocusPriority;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	uint8 bUpdateControllerLocationImmediately : 1 = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	uint8 bObserveFocalPoint : 1 = true;
};
