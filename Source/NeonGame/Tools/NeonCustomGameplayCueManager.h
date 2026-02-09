// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/LyraGameplayCueManager.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonCustomGameplayCueManager.generated.h"

class ANeonCharacterBase;
class ALyraCharacter;
class UNeonCustomGameplayCueRpcComponent;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCustomGameplayCueManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual TStatId GetStatId() const override;
	virtual void Tick(float DeltaTime) override;

	static UNeonCustomGameplayCueManager* Get(const UObject* WorldContext);

	// 基础GameplayCue接口
	void ExecuteGameplayCueForActor(AActor* Actor,
	                                const FGameplayTag& GameplayCueTag,
	                                const FGameplayCueParameters& Parameters);

	void AddGameplayCueToActor(AActor* Actor,
	                           const FGameplayTag& GameplayCueTag,
	                           const FGameplayCueParameters& Parameters);

	void RemoveGameplayCueFromActor(AActor* Actor,
	                                const FGameplayTag& GameplayCueTag);

	// 支持网络同步的接口
	void ExecuteGameplayCueForActorWithReplication(AActor* Actor,
	                                               const FGameplayTag& GameplayCueTag,
	                                               const FGameplayCueParameters& Parameters,
	                                               ANeonCharacterBase* NetCharacter);

	void AddGameplayCueToActorWithReplication(AActor* Actor,
	                                          const FGameplayTag& GameplayCueTag,
	                                          const FGameplayCueParameters& Parameters,
	                                          ANeonCharacterBase* NetCharacter);

	void RemoveGameplayCueFromActorWithReplication(AActor* Actor,
	                                               const FGameplayTag& GameplayCueTag, ANeonCharacterBase* NetCharacter);

	// 批处理接口
	void ExecuteGameplayCuesForActors(const TArray<AActor*>& Actors,
	                                  const FGameplayTag& GameplayCueTag,
	                                  const FGameplayCueParameters& Parameters);

	void ExecuteGameplayCuesForActorsWithReplication(const TArray<AActor*>& Actors,
	                                                 const FGameplayTag& GameplayCueTag,
	                                                 const FGameplayCueParameters& Parameters,
	                                                 ALyraCharacter* NetCharacter);

protected:
	// 活跃效果信息结构
	struct FActiveGameplayCueInfo
	{
		FGameplayCueParameters Parameters;
	};

	// 活跃效果映射
	TMap<TWeakObjectPtr<AActor>, TMap<FGameplayTag, FActiveGameplayCueInfo>> ActiveCues;

	// Actor销毁时的处理
	UFUNCTION()
	void OnActorDestroyed(AActor* DestroyedActor);

	// 清理计时器
	float CleanupTimer = 0.0f;
	float CleanupInterval = 30.0f; // 每30秒清理一次
	void CleanupInvalidActors();
};
