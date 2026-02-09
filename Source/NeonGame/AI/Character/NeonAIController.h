// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ModularAIController.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "AI/NeonAIConfigAsset.h"
#include "NavigationSystemTypes.h"
#include "NeonAIController.generated.h"

class UNeonAIHatredComponent;
class UNeonAIStrategyComponent;
class UNeonAISpawnSubsystem;
class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonAIBehaviorChangeDelegate, ANeonAIController*, AIController, FGameplayTag, LastBehavior, FGameplayTag, NewBehavior);

/**
 * AI Controller
 */
UCLASS()
class NEONGAME_API ANeonAIController : public AModularAIController, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:
	ANeonAIController(const FObjectInitializer& ObjectInitializer);

private:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostRegisterAllComponents() override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void UpdateControlRotation(float DeltaTime, bool bUpdatePawn = true) override;
	virtual FGenericTeamId GetGenericTeamId() const override;

	// INeonObjectPoolInterface
	virtual bool CanBePooled_Implementation() override;
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType) override;
	
public:
	virtual void SetFocus(AActor* NewFocus, EAIFocusPriority::Type InPriority = EAIFocusPriority::Gameplay) override;
	virtual void SetFocalPoint(FVector NewFocus, EAIFocusPriority::Type InPriority = EAIFocusPriority::Gameplay) override;
	virtual void ClearFocus(EAIFocusPriority::Type InPriority) override;

	void SetEnableRotationUpdate(const bool bEnable) { bEnableControllerRotationUpdate = bEnable; }

	UFUNCTION(BlueprintCallable, Category="NeonAIController|Hatred")
	const UNeonAIHatredComponent* GetAIHatredComponent() const { return AIHatredComponent; }
	
	UNeonAIHatredComponent* GetAIHatredComponent() { return AIHatredComponent; }
	void SetAIHatredComponent(UNeonAIHatredComponent* InAIHatredComponent);

	UNeonAIStrategyComponent* GetAIStrategyComponent() const { return AIStrategyComponent; }
	void SetAIStrategyComponent(UNeonAIStrategyComponent& InAIStrategyComponent);

	void SetAISpawnSubsystem(UNeonAISpawnSubsystem* InAISpawnSubsystem);

	// 传播感知目标, SendOrRecv true是发送,false是接收
	void BroadcastPerceptedTarget(AActor* TargetActor, bool SendOrRecv, float DistanceLimit);

	// 尝试添加最近的玩家角色进入仇恨列表, SearchDistance小于0时将不限制搜索玩家的距离
	UFUNCTION(BlueprintCallable, Category="NeonAIController|Hatred")
	void TryAddClosestPlayerCharacterToHatred(float SearchDistance);

	UFUNCTION(BlueprintCallable, Category="NeonAIController|Hatred")
	void TryAddPlayerCharacterToHatred(float SearchDistance);

	FVector GetPawnLocation() const;

	void SetAIControllerConfig(const FNeonAIConfig& InConfig, bool bForce = false);

#pragma region Navigation

	/** @returns state of block detection */
	UFUNCTION(BlueprintCallable, Category="Navigation")
	bool IsMoveBlockDetectionActive() const;

	/** set block detection params */
	UFUNCTION(BlueprintCallable, Category="Navigation")
	void SetMoveBlockDetectionParams(float DistanceThreshold, float Interval, int32 NumSamples);

	virtual void FindPathForMoveRequest(const FAIMoveRequest& MoveRequest, FPathFindingQuery& Query, FNavPathSharedPtr& OutPath) const override;
	
#pragma endregion

#pragma region Focus

protected:
	// 注册FocusActor的委托
	void RegisterFocusActorDelegates(AActor* FocusActor);

	// 注销FocusActor的委托
	void UnregisterFocusActorDelegates(AActor* FocusActor);

	// 当GameplayFocusActor被销毁或死亡时调用
	UFUNCTION()
	void OnGameplayFocusActorDestroyed(AActor* DestroyedActor);

	// 当GameplayFocusCharacter死亡时调用
	UFUNCTION()
	void OnGameplayFocusCharacterDead(ACharacter* DeadCharacter);

	void OnGameplayFocusActorDestroyedOrDead(AActor* Actor);

#pragma endregion

#pragma region Behavior

public:
	UFUNCTION(BlueprintCallable)
	void SetBehaviorTag(FGameplayTag NewBehaviorTag);
	
	UFUNCTION(BlueprintCallable)
	FGameplayTag GetBehaviorTag() const { return CurrentBehaviorTag; }
	
	FNeonAIBehaviorChangeDelegate& GetBehaviorChangeDelegate() { return BehaviorChangeDelegate; }
	
protected:
	UPROPERTY(BlueprintAssignable, BlueprintReadWrite)
	FNeonAIBehaviorChangeDelegate BehaviorChangeDelegate;
	
	FGameplayTag CurrentBehaviorTag;

#pragma endregion 
	
protected:
	void ProcessAIControllerConfig();

	void TickHandleGM(float DeltaTime);
	
	UPROPERTY(EditDefaultsOnly, Category = "NeonAIConfig")
	FNeonAIConfig AIControllerConfig;

	UPROPERTY(VisibleDefaultsOnly, Category = AI)
	TObjectPtr<UNeonAIHatredComponent> AIHatredComponent;

	UPROPERTY(VisibleDefaultsOnly, Category = AI)
	TObjectPtr<UNeonAIStrategyComponent> AIStrategyComponent;

	UPROPERTY(Transient, SkipSerialization, BlueprintReadOnly, Category = AI)
	TObjectPtr<APawn> LocalPawn = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNeonAISpawnSubsystem> AISpawnSubsystem = nullptr;


private:
	uint8 bEnableControllerRotationUpdate : 1 = true;
	
	uint8 bGMForceStopedAILogic : 1 = false;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UActorComponent>> CacheTickableCompList;
};
