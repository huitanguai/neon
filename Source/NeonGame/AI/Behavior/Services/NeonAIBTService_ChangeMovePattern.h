#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_ChangeMovePattern.generated.h"

struct FNeonAIBTService_ChangeMovePatternMemory
{
	FNeonAIBTService_ChangeMovePatternMemory()
	{
		Reset();
	}
	FName LastMovementPattern;
	FGameplayTag LastGait;
	FGameplayTag LastPosture;
	FGameplayTag LastRotationMode;

	void Reset()
	{
		LastMovementPattern = NAME_None;
		LastGait = FGameplayTag::EmptyTag;
		LastPosture = FGameplayTag::EmptyTag;
		LastRotationMode = FGameplayTag::EmptyTag;
	}
};

UCLASS(DisplayName="ChangeMovePattern", Category="NeonAI", HideCategories=(Advanced, Service))
class UNeonAIBTService_ChangeMovePattern : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_ChangeMovePattern();
	
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "移动模式黑板键", meta = (EditCondition = "bModifyMovePattern && bUseMovementPatternKey", EditConditionHides))
	FBlackboardKeySelector MovePatternKey;
	
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "移动模式", meta = (EditCondition = "bModifyMovePattern && !bUseMovementPatternKey", EditConditionHides, GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	FName MovePattern;

	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "步态", meta = (Categories = "Monster.Gait", EditCondition = "!bModifyMovePattern", EditConditionHides))
	FGameplayTag GaitTag;
	
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "姿势", meta = (Categories = "Monster.Stance", EditCondition = "!bModifyMovePattern", EditConditionHides))
	FGameplayTag PostureTag;

	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "退出时是否重置到上一个移动模式")
	uint8 bResetToPreviousMovePattern : 1;

	// 是否直接修改MovePattern，还是单独修改特定Gait、Posture、RotationMode
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "是否直接修改移动模式")
	uint8 bModifyMovePattern : 1 = true;

	// 是否从BlackboardKey中获取MovePattern
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "是否从BlackboardKey中获取移动模式")
	uint8 bUseMovementPatternKey : 1 = false;
};
