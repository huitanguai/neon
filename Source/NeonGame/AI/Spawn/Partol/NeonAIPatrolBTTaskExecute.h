

#pragma once

#include "CoreMinimal.h"
#include "AI/Tasks/NeonBTTask_BlueprintBase.h"
#include "FlexPatrol/Public/FlexPatrolComponent.h"
#include "Components/ActorComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NeonAIPatrolBTTaskExecute.generated.h"

//ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), HideCategories = (Tags, Sockets, ComponentTick, ComponentReplication, Activation, Cooking, Events, AssetUserData, Collision)
UCLASS(BlueprintType)
class NEONGAME_API UScriptNeonAIPatrolBTTaskExecute : public UNeonBTTask_BlueprintBase
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UScriptNeonAIPatrolBTTaskExecute();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Settings")
	void TogglePatrolMovement(bool bEnable);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Settings")
	bool IsPatrolActive() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Settings")
	void SetTargetZone(class AFlexPatrolZone* Zone);

	//+++
	UFUNCTION(BlueprintCallable, Category = "FlexPatrol")
	void SetFirstZone(class AFlexPatrolZone* NewFirstZone);

	UFUNCTION(BlueprintCallable, Category = "FlexPatrol")
	class AFlexPatrolZone* GetFirstZone() const;
	//---
protected:
	// Check to enable patrol movement at game start
	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bActivateAtStart = false;

	// Check to enable patrol movement at game start
	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bUsePathfinding = true;

	// Initial patrol zone where the patrol starts.
	UPROPERTY(EditAnywhere, Category = "Settings")
	TObjectPtr<class AFlexPatrolZone> FirstZone;

	// Acceptance radius for determining if the patrol has reached a goal.
	UPROPERTY(EditAnywhere, meta = (ClampMin = "5.0", ForceUnit = "cm"), Category = "Settings")
	float AcceptanceRadius = 25.f;

	// UPROPERTY(EditAnywhere, meta = (ClampMin = "5.0", ForceUnit = "cm"), Category = "Settings")
	// float CheckNextPatrolPointRadius = 100.f;

	// Navigation filter class used to customize pathfinding.
	UPROPERTY(EditAnywhere, Category = "Settings")
	TSubclassOf<class UNavigationQueryFilter> NavFilterClass;

	// Parameters used for searching patrol zones.
	UPROPERTY(EditAnywhere, Category = "Settings")
	FPatrolSeachParams SeachParams;

	// If true, the AI will stop when the movement to the next point is finished.
	UPROPERTY(EditAnywhere, Category = "Settings")
	uint8 bShouldStopOnMovementFinish : 1 = false;

	// 寻路过程中判断是否接近目标点时是否包含智能体半径
	UPROPERTY(EditAnywhere, Category = "Settings")
	uint8 bReachTestIncludeAgentRadius : 1 = true;

	UPROPERTY(EditAnywhere, Category = "Settings")
	uint8 bDefaultFindClosestPoint : 1 = false;

protected:
	// Called when the game starts
	//virtual void BeginPlay() override;
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
	
	virtual void OnMessage(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, FName Message, int32 RequestID, bool bSuccess) override;

	virtual void OnRegister(UBehaviorTreeComponent& OwnerComp);
	virtual void OnUnregister(UBehaviorTreeComponent& OwnerComp);

public:	
	// Called every frame
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<class UFlexPatrolSubsystem> FlexPatrolSubsystem;

	UPROPERTY()
	TObjectPtr<class APawn> OwnerPawn;

	UPROPERTY()
	TObjectPtr<class AAIController> OwnerController;

	UPROPERTY()
	TWeakObjectPtr<class AFlexPatrolZone> SelectedZone;

	UPROPERTY()
	TArray<TObjectPtr<class UFlexPatrolNavigationAction>> InstanceNavigationActions;

	UPROPERTY()
	TArray<TObjectPtr<class UFlexPatrolZoneAction>> InstanceZoneActions;

	bool bActiveRoaming = false;
	float NextZoneWaitTime = 0.f;
	int32 NextZoneDirection = 1;
	bool bIsExecutingZoneActions = false;
	TArray<FVector> GoalPath;

	FVector LastPathTargetLocation = FVector::ZeroVector;

private:
	void UpdatePatrolling();
	bool GetOrFindZone();
	void ExecuteNavigationActions();
	void FinishNavigationActions();
	void ExecuteZoneActions();
	void UpdateActionTick(float DeltaTime);
	void ProcessZoneActions();
	void DestroyActions();

	// 是否有ZoneAction需要执行在静止状态下
	bool HasZoneActionNeedExecuteInStillState() const;

	UFUNCTION()
	void OnControllerChanged(class APawn* Pawn, class AController* OldController, class AController* NewController);

	// debugging
	void UpdateDebugging();
};
