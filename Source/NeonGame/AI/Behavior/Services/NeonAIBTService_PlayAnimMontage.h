#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "Animation/AnimMontage.h"
#include "NeonAIBTService_PlayAnimMontage.generated.h"

USTRUCT(Blueprintable)
struct FNeonAIBTService_PlayAnimMontageMemory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 SelectedMontageIndex = -1;
	UPROPERTY(BlueprintReadOnly)
	float ExpectedAnimEndTime = 0.f;
	
	void Reset()
	{
		SelectedMontageIndex = -1;
		ExpectedAnimEndTime = 0.f;
	}
};

UCLASS(DisplayName = "PlayAnimMontage", Category="NeonAI")
class UNeonAIBTService_PlayAnimMontage : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_PlayAnimMontage();
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	
	// virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData);
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	void TryPlayAnimMontage(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, bool bForcePlay = false);
	bool IsInMontagePlayPeriod(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;
	UFUNCTION(BlueprintNativeEvent)
	bool CanPlayAnimMontage(UBehaviorTreeComponent* OwnerComp, const FNeonAIBTService_PlayAnimMontageMemory& MemoryStruct) const;
	
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Play Anim Actor"))
	// FBlackboardKeySelector BlackboardKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim)
	TArray<TObjectPtr<UAnimMontage>> Montages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim, meta=(UIMin = 0.1, UIMax = 10, ClampMin = 0.1, ClampMax = 10))
	float PlayRate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim)
	FName StartSectionName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim)
	uint8 bServerInclude : 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim)
	uint8 bEnterCoolDownWhenMontageEnds : 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Anim)
	uint8 bAutoPlayAnimWhenRelevant : 1;
};
