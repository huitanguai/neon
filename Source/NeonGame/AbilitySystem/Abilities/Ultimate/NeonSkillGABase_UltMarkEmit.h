// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonBeaconData.h"
#include "NeonSkillGABase_TargetMarking.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitTargetData_MultiMarkEmit.h"
#include "Engine/CollisionProfile.h"
#include "NeonSkillGABase_UltMarkEmit.generated.h"

class UNeonBeaconManagerConfig;
class AGameplayAbilityTargetActor;
class AGameplayAbilityTargetActor_SingleLineTrace;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonSkillGABase_UltMarkEmit : public UNeonSkillGABase_TargetMarking
{
	GENERATED_BODY()
	
public:
	UNeonSkillGABase_UltMarkEmit(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	void ResetExecutionState();
	
	virtual void OnMarkTargetDataValid(const FGameplayAbilityTargetDataHandle& Data) override;
	
	virtual void OnMarkTargetDataCompleted(const FGameplayAbilityTargetDataHandle& Data) override;
	
	/** 发送标记成功事件 LogicHelperControllerComponent中接收 */
	void SendMarkerEvent(APawn* Character, const FVector& InMarkerPoint, const FGameplayTag& MarkerEventTag);
	/** 播放标记动画 */
	void PlayMarkMontage();
	/** 播放发射动画 */
	void PlayEmitMontage();
	/** 生成警告提示区域 */
	void SpawnWarningSign();
	/** 发送大招发射事件 */
	void SendEmitEvent();
	
	UFUNCTION()
	void OnSkillEmitMontageCompleted();
	
public:
	/** 信标注册表ID */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category="Config|Mark")
	FDataRegistryId RegistryId;
	
	/** 信标选点通用配置 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	TObjectPtr<UNeonBeaconManagerConfig> BeaconMgrConfig;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category="Config|Mark")
	TObjectPtr<UAnimMontage> EmitAnimMontage;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	TObjectPtr<UAnimMontage> MarkAnimMontage;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	bool bDrawDebug;
	
protected:
	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> PlayMontageTask;
	
	FBeaconConfig BeaconConfig;
	
	TArray<FVector> TargetPoints;
	
	FTimerHandle MontageEmitTimerHandle;
};