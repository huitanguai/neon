// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ConditionalRelease.h"
#include "NeonScanComponent.h"
#include "ScanWidgetManagerComponent.h"
#include "NeonGameplayAbility_Scan.generated.h"

struct FTargetDistanceInfo;
class AScanPostProcessingActor;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Scan : public UNeonGameplayAbility_ConditionalRelease
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Scan();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	// 技能持续时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	float Duration = 10.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TObjectPtr<UXiaoYuAbilityConfig> AbilityConfig;
	
protected:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ability")
	void AddWidgetToTarget(AActor* Target);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ability")
	void RemoveWidgetFromTarget(AActor* Target);

	/**
	 * 更新Target身上的Widget
	 * @param TargetsToRemove 需要移除的目标
	 * @param TargetsToAdd 需要增加的目标
	 * @return 
	 */
	UFUNCTION(BlueprintCallable)
	void UpdateTargetWidgets(const TArray<AActor*>& TargetsToAdd, const TArray<AActor*>& TargetsToRemove);

	/**
	 * 更新Target身上的Widget
	 * @param TargetsToRemove 需要移除的目标
	 * @param TargetsToAdd 需要增加的目标
	 * @return 
	 */
	UFUNCTION(BlueprintCallable)
	void UpdateTargetWeaknessMaterial(const TArray<AActor*>& TargetsToAdd, const TArray<AActor*>& TargetsToRemove);
	
	/**
	 * 根据上一次老目标和当前新目标的值确定需要更新的Actor，受到MaxLockedTargets控制
	 * @param NewTargets 这次检测时的目标，可能比当前最大锁定数目多，需要在内部排序
	 * @param OutTargetsToRemove 需要移除的目标
	 * @param OutTargetsToAdd 需要增加的目标
	 */
	UFUNCTION(BlueprintCallable)
	void FindLockedTargetDifferences(const TArray<FTargetDistanceInfo>& NewTargets, TArray<AActor*>& OutTargetsToAdd, TArray<AActor*>& OutTargetsToRemove);

	// 所有扫描到的被筛选后的Actor，用来控制材质显示
	UFUNCTION(BlueprintCallable)
	void FindTargetDifferences(const TArray<FTargetDistanceInfo>& NewTargets, TArray<AActor*>& OutTargetsToAdd, TArray<AActor*>& OutTargetsToRemove);

	UFUNCTION(BlueprintCallable)
	void LaunchProjectiles(FGameplayTag ActivationTag, const TArray<AActor*> Targets);
	
	// void UpdateTargetWeaknessMaterial(const TArray<AActor*>& Targets, bool bShowWeakness);

	/**
	 * @param OldTargets The original target stored as member variable
	 */
	void FindTargetDifferencesInternal(const TArray<FTargetDistanceInfo>& NewTargets, TSet<TWeakObjectPtr<AActor>>& OldTargets, TArray<AActor*>& OutTargetsToAdd, TArray<AActor*>& OutTargetsToRemove);

	// TODO
	TObjectPtr<UScanWidgetManagerComponent> ScanWidgetManagerComponent;

	void Debug();
	
private:
	TSet<TWeakObjectPtr<AActor>> CurrentLockedTargets = TSet<TWeakObjectPtr<AActor>>();

	TSet<TWeakObjectPtr<AActor>> CurrentTargets = TSet<TWeakObjectPtr<AActor>>();

	FDelegateHandle OnTargetDataReadyCallbackDelegateHandle;

	bool IsScanActivated = false;
	
};
