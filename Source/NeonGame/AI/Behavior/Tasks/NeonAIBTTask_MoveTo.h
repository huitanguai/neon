#pragma once

#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "NeonAIBTTask_MoveTo.generated.h"

class UGameplayTask;
class UNeonAIBehaviorSettings;
class AAIController;
class UNavigationQueryFilter;

struct FNeonBTMoveToTaskMemory
{
	FBTMoveToTaskMemory BaseMemory;
	FVector LastMoveGoalLocation = FVector::ZeroVector;
	FVector OffNavGoalOverride = FVector::ZeroVector;
	uint64 GoalFailureKey = 0;
	uint8 bUseOffNavMove : 1 = false;
	uint8 bCurrentMoveFromOffNavSlide : 1 = false;
	uint8 bHasOffNavGoalOverride : 1 = false;
	uint8 bTriedNavFailOffNavRetry : 1 = false;
	uint8 OffNavBlockedSlideAttemptCount = 0;
};

UCLASS(DisplayName = "Neon Move To", Category = "NeonAI")
class UNeonAIBTTask_MoveTo : public UBTTask_MoveTo
{
	GENERATED_BODY()

	UNeonAIBTTask_MoveTo();

	virtual EBTNodeResult::Type PerformMoveTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
	virtual void OnGameplayTaskDeactivated(UGameplayTask& Task) override;

	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;

public:
	// If true, the AI will stop when the movement to the next point is finished.
	UPROPERTY(EditAnywhere, Category = "VMM Stop Settings")
	uint8 bShouldStopOnMovementFinish : 1 = true;

	// 确保在移动完成后停止的延迟帧数
	UPROPERTY(EditAnywhere, Category = "VMM Stop Settings", meta = (EditCondition = "!bShouldStopOnMovementFinish", EditConditionHides))
	int32 GuaranteedStopDelayFrame = 5;

private:
	const UNeonAIBehaviorSettings* GetBehaviorSettings() const;
	bool TryProjectMoveGoal(AAIController* Controller, const FVector& GoalLocation, TSubclassOf<UNavigationQueryFilter> FilterClass, FVector& OutProjectedLocation) const;
	bool TryFindNearbyNavigableGoal(AAIController* Controller, const FVector& GoalLocation, TSubclassOf<UNavigationQueryFilter> FilterClass, FVector& OutGoalLocation) const;
	bool TryBuildOffNavSlideGoal(AAIController* Controller, const FVector& CurrentGoalLocation, TSubclassOf<UNavigationQueryFilter> FilterClass, const UNeonAIBehaviorSettings* Settings, FVector& OutSlideGoalLocation) const;
	void ApplyBlockDetectionProfile(AAIController* Controller, bool bUseOffNavProfile) const;
};
