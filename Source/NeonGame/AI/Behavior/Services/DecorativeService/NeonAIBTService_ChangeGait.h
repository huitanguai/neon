#pragma once
#include "AI/Services/NeonBTService.h"

#include "NeonAIBTService_ChangeGait.generated.h"

struct FNeonAIBTService_ChangeGaitMemory
{
	FGameplayTag LastGait;

	void Reset()
	{
		LastGait = FGameplayTag();
	}
};

UCLASS(DisplayName="ChangeGait", Category="NeonAI" , HideCategories=(Advanced, Service))
class UNeonAIBTService_ChangeGait : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_ChangeGait();

	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	UPROPERTY(EditAnywhere, Category = Node, meta = (Categories = "Monster.Gait"))
	FGameplayTag GaitTag;
	
	UPROPERTY(EditAnywhere, Category = Node)
	uint8 bResetOnCease : 1 = true;
};
