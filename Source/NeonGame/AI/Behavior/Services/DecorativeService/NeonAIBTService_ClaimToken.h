#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_ClaimToken.generated.h"

struct FNeonAIBTService_ClaimTokenMemory
{
	FGameplayTagContainer ClaimedTags;

	void Reset()
	{
		ClaimedTags.Reset();
	}
};

UCLASS(DisplayName="ClaimToken", Category="NeonAI", HideCategories=(Advanced, Service))
class UNeonAIBTService_ClaimToken : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_ClaimToken();
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector TargetActorKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	FGameplayTagContainer ClaimTokens;
};
