#pragma once

#include "CoreMinimal.h"
#include "NeonGame/Buff/BuffItem/NeonBuffBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/UnrealType.h"

#include "NeonCommandCenterSubsystem.generated.h"

class ANeonCommandCenter;
class APlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCommandCenterActiveNative, ANeonCommandCenter*, CommandCenter, bool, bIsActive);

/**
 * Native implementation of the command center subsystem.
 */
UCLASS()
class NEONGAME_API UNeonCommandCenterSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UNeonCommandCenterSubsystem& Get(const UObject* WorldContextObject);

	// 获得一个新的CC，如果没有，会创建新的
	UFUNCTION(BlueprintAuthorityOnly, BlueprintCallable, Category="CommandCenter")
	ANeonCommandCenter* AcquireCommandCenter(APlayerState* PlayerState, TSubclassOf<ANeonCommandCenter> CommandCenterClass);

	// 获得当前已经存在的Active CC，没有则返回null
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	ANeonCommandCenter* GetActiveCommandCenter(AActor* Actor);

	// 获得当前已经存在的Active CC，没有则返回null
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	ANeonCommandCenter* GetActiveCommandCenterFromPlayerState(APlayerState* PlayerState);

	// 获得所有存在的CCs
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	TArray<ANeonCommandCenter*> GetAllActiveCommandCenters() const;

	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	void NotifyCommandCenterActive(ANeonCommandCenter* CommandCenter, bool bIsActive);

	// 维护玩家和CC关系
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	void UpdatePlayerCCRelation(ANeonCommandCenter* CommandCenter, AActor* Player, bool bAddRelation);

	// 更新 CC 的全局数值，但不动 PlayerCCMap 关系, 如果NewStacks为0，那就得移除PlayerCCMap当前记录
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	void UpdateCCStackValue(ANeonCommandCenter* CommandCenter, int32 NewStacks);

	// Client-side: maintain a read-only mirror of player->CC. Server version is added through SpawnActor
	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	void RegisterClientCommandCenter(APlayerState* PlayerState, ANeonCommandCenter* CommandCenter);

	UFUNCTION(BlueprintCallable, Category="CommandCenter")
	void UnregisterClientCommandCenter(ANeonCommandCenter* CommandCenter);

	// Command Center 可用性变化（bIsActive=true when usable; false when unavailable/despawned)
	UPROPERTY(BlueprintAssignable)
	FOnCommandCenterActiveNative OnCommandCenterActive;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void ResetState();
	ANeonCommandCenter* SpawnCommandCenter(APlayerState* PlayerState, TSubclassOf<ANeonCommandCenter> CommandCenterClass) const;

	void CheckAndApplyPlayerBuff(AActor* Player, ANeonCommandCenter* CommandCenter);
	ANeonCommandCenter* GetHighestStackCC(AActor* Player, int32& OutMaxStack) const;

	bool IsCommandCenterActive(const ANeonCommandCenter* CommandCenter) const;
	FBuffConfig GetBuffConfigFromCommandCenter(const ANeonCommandCenter* CommandCenter) const;
	APlayerState* GetOwningPlayerState(const ANeonCommandCenter* CommandCenter) const;
	void SetOwningPlayerState(ANeonCommandCenter* CommandCenter, APlayerState* PlayerState) const;

private:
	TMap<TWeakObjectPtr<AActor>, TSet<TWeakObjectPtr<ANeonCommandCenter>>> PlayerCCMap;
	TMap<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<ANeonCommandCenter>> PlayerStateCCMap;
	TMap<TWeakObjectPtr<ANeonCommandCenter>, int32> CurrentCCStacks;
};
