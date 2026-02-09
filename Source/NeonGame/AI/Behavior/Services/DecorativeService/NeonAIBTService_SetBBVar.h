#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "BehaviorTree/BTService.h"
#include "NeonAIBTService_SetBBVar.generated.h"

struct FNeonAIBTService_SetBBVarMemory
{
	FVector CachedVector = FAISystem::InvalidLocation;

	//FRotator CachedRotator = FAISystem::InvalidRotation;

	float CachedFloat = 0.0f;

	int CachedInt = 0;

	FGameplayTagContainer CachedGameplayTag = FGameplayTagContainer::EmptyContainer;

	TWeakObjectPtr<UObject> CachedObjectPtr = nullptr;

	bool CachedBool = false;

	void Reset()
	{
		CachedFloat = 0.0f;
		CachedInt = 0;
		CachedVector = FAISystem::InvalidLocation;
		//CachedRotator = FAISystem::InvalidRotation;
		CachedGameplayTag = FGameplayTagContainer::EmptyContainer;
		CachedObjectPtr.Reset();
		CachedBool = false;
	}
};

// 目前支持缓存float int object FVector GameplayTag
UCLASS(DisplayName="SetBBVar", Category="NeonAI", HideCategories=(Advanced, Service))
class UNeonAIBTService_SetBBVar : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_SetBBVar();
	
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	bool SetBlackBoardVal(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;
	bool RevertBlackBoardVal(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;

	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector TargetBBKey;

	UPROPERTY(EditAnywhere, meta=(EditCondition="!bSkipBecomeRelevant", EditConditionHides))
	FBlackboardKeySelector SourceBBKey;

	// Integer Value
	UPROPERTY(EditAnywhere, meta=(EditCondition="!bSkipBecomeRelevant", EditConditionHides))
	int DirectFloat = 0.f;

	// Vector or Float(X) value
	UPROPERTY(EditAnywhere, meta=(EditCondition="!bSkipBecomeRelevant", EditConditionHides))
	FVector DirectVector;

	UPROPERTY(EditAnywhere, meta=(EditCondition="!bSkipBecomeRelevant", EditConditionHides))
	bool bClearValue = false;
	
	UPROPERTY(EditAnywhere, meta=(EditCondition="!bRevertCachedValueWhenInactive && !bSkipCeaseRelevant", EditConditionHides), DisplayName="Clear Value On Cease Relevant")
	uint8 bClearValueWhenInactive : 1;

	UPROPERTY(EditAnywhere, meta=(EditCondition="!bClearValueWhenInactive && !bSkipCeaseRelevant", EditConditionHides), DisplayName="Revert Cached Value On Cease Relevant")
	uint8 bRevertCachedValueWhenInactive : 1;

	UPROPERTY(EditAnywhere)
	uint8 bSkipBecomeRelevant : 1 = false;

	UPROPERTY(EditAnywhere)
	uint8 bSkipCeaseRelevant : 1 = false;
};
