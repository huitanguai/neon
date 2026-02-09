// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitForTargetsInViewport.h"
#include "NeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius : public UNeonAbilityTask_WaitForTargetsInViewport
{
	GENERATED_BODY()
	
public:
	/** 周期性的检测玩家视角周围指定半径内的敌人目标，并筛选出屏幕可见的敌人，通过 FCollisionProfileName 来筛选目标类型
	 * 
	 * @param OwningAbility 问题
	 * @param ScanConfig 基础Scan功能
	 * @param ShrinkingScanConfig 范围减少的Scan功能
	 * @param bShowDebug 生成DebugSphere
	 * @return
	 */
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE", AdvancedDisplay = 4))
	static UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius* WaitForTargetsInViewport_ShrinkRadius(UGameplayAbility* OwningAbility, const FNeonAbilityScanConfig ScanConfig, const FNeonShrinkingScanConfig ShrinkingScanConfig, bool bShowDebug = false);

	virtual void Activate() override;

protected:
	virtual void FilterHitResults(TArray<FTargetDistanceInfo>& OutTargets, const TArray<FOverlapResult>& OverlapResults, const FVector& CamLocation) override;

private:
	// Depreciated
	float GetNormalizedDistanceToScreenCenter(const FVector& WorldLocation) const;
	/**
	* Checks if a world location is inside the selection box.
	* @param OutDistanceToCenter - If inside the box, set to distance to screen center. If not, set to -1.f.
	* @returns true if inside the box, false otherwise.
	*/
	bool CheckInsideBox(const FVector& WorldLocation, float& OutDistanceToCenter) const;

	
	virtual void OnDestroy(bool AbilityEnded) override;

	FNeonShrinkingScanConfig ShrinkingScanConfig;
	float CurrentBoxRatio;
	float DeltaCurrentBoxRatio;


};
