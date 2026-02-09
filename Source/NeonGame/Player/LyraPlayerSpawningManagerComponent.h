// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameStateComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "LyraPlayerSpawningManagerComponent.generated.h"

class AController;
class APlayerController;
class APlayerState;
class APlayerStart;
class ALyraPlayerStart;
class AActor;

/**
 * @class ULyraPlayerSpawningManagerComponent
 */
UCLASS()
class NEONGAME_API ULyraPlayerSpawningManagerComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	ULyraPlayerSpawningManagerComponent(const FObjectInitializer& ObjectInitializer);

	/** UActorComponent */
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** ~UActorComponent */
	
	bool ControllerCanRestart(AController* Player);


	//所有玩家死亡后的回调
	UFUNCTION()
	void OnAllTeamMemberDeathEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload);

	// 收集死亡的玩家
	void AddToDeathPlayerUIDs(int64 UID);

	//清理收集死亡的玩家
	void RemoveFromDeathPlayerUIDs(int64 UID);

protected:
	// Utility
	APlayerStart* GetFirstRandomUnoccupiedPlayerStart(AController* Controller, const TArray<ALyraPlayerStart*>& FoundStartPoints) const;
	APlayerStart* GetRandomTeamUnoccupiedPlayerStart(AController* Controller, const TArray<ALyraPlayerStart*>& FoundStartPoints, int32 TeamID);
	virtual AActor* OnChoosePlayerStart(AController* Player, TArray<ALyraPlayerStart*>& PlayerStarts) { return nullptr; }
	virtual void OnFinishRestartPlayer(AController* Player, const FRotator& StartRotation) { }

	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName=OnFinishRestartPlayer))
	void K2_OnFinishRestartPlayer(AController* Player, const FRotator& StartRotation);

private:

	/** We proxy these calls from ALyraGameMode, to this component so that each experience can more easily customize the respawn system they want. */
	AActor* ChoosePlayerStart(AController* Player);
	void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation);
	APlayerStart* GetNearestPlayerStart(const FVector &ReferencePosition) const;
	friend class ALyraGameMode;
	/** ~ALyraGameMode */

	/** 查找合适目标点, 作为复活点依据 */
	AActor* CustomFindPlayerStart(AController* Player);

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ALyraPlayerStart>> CachedPlayerStarts;

	FGameplayMessageListenerHandle AllTeamMemberDeathEventHandle;

	//按死亡顺序存储死亡玩家
	TArray<int64> DeathPlayerUIDs;

private:
	void OnLevelAdded(ULevel* InLevel, UWorld* InWorld);
	void HandleOnActorSpawned(AActor* SpawnedActor);

#if WITH_EDITOR
	APlayerStart* FindPlayFromHereStart(AController* Player);
#endif
	// 存储玩家Team和出生点分组之间的关系
	TMap<int32, int32> PlayerTeamToPlayerStartGroup;
};