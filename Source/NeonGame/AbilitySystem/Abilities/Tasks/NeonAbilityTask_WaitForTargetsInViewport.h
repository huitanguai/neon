// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Abilities/Tasks/AbilityTask.h"
#include "AI/NeonAICommon.h"
#include "Engine/CollisionProfile.h"
#include "NeonAbilityTask_WaitForTargetsInViewport.generated.h"


struct FOverlapResult;
class ANeonAICharacter;
struct FCollisionProfileName;

/**
 * 储存Target和Target到玩家摄像机位置的距离
 */
USTRUCT(BlueprintType)
struct FTargetDistanceInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> Target;

	UPROPERTY(BlueprintReadOnly)
	float Distance = 0;

	bool operator<(const FTargetDistanceInfo& Other) const {
		return Distance < Other.Distance;
	}

	bool operator==(const FTargetDistanceInfo& Other) const {
		return Target == Other.Target;
	}

	static bool CompareByPointer(const FTargetDistanceInfo& A, const FTargetDistanceInfo& B)
	{
		return reinterpret_cast<uint64>(A.Target.Get()) < 
			   reinterpret_cast<uint64>(B.Target.Get());
	}
};

/**
 * 扫描需要的参数，包括弱点扫描和精准制导的扫描需求。
 */
USTRUCT(BlueprintType)
struct FNeonAbilityScanConfig
{
	GENERATED_BODY()
	// 最大同时锁定的目标数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	int MaxLockedTargets = 3;

	// 目标识别使用的物体碰撞通道，默认为Pawn，有需要请修改为NeonAIPawn
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TEnumAsByte<ECollisionChannel> ObjectType = ECC_Pawn;

	// 扫描检测的最大距离（单位：厘米）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ScanRange = 1000.f;

	// 扫描检测执行的时间间隔（单位：秒）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ScanRate = 0.1f;

	// 仅允许最小此尺寸以上的怪物通过筛选
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonMonsterSizeType MinimumMonsterSize = ENeonMonsterSizeType::Small;
};

/**
 * 精准制导模式，扫描范围随着蓄力不断减少
 */
USTRUCT(BlueprintType)
struct FNeonShrinkingScanConfig
{
	GENERATED_BODY()
	// 屏幕内最大扫描半径比例 根据当前的屏幕窗口大小
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float MaxScanRatio = 1.f;

	// 扫描半径比例可以收缩到的最小比例
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float MinScanRatio = 0.2f;

	// 从最大半径逐渐收缩到最小半径所需时间（单位：秒）。达到最小半径后，仅锁定最靠近准星的目标。
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ScanRadiusReductionTime = 3.f;
};

/**
 * 当视野中的目标发生变化时广播此委托
 * 
 * @param AllTargets 当前视野中所有符合筛选条件的可见的目标信息数组（包含距离信息）
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTargetsInViewportChangedEvent, const TArray<FTargetDistanceInfo>&, AllTargets);

/**
 * 周期性的获得视野范围内最近的目标，通过 FCollisionProfileName 来决定目标类型
 */
UCLASS()
class NEONGAME_API UNeonAbilityTask_WaitForTargetsInViewport : public UAbilityTask
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FTargetsInViewportChangedEvent TargetsInViewportChangedEvent;
	
	virtual void Activate() override;

	/** 周期性的检测玩家视角周围指定半径内的敌人目标，并筛选出屏幕可见的敌人，通过 FCollisionProfileName 来筛选目标类型
	 * 
	 * @param OwningAbility 问题
	 * @param ScanConfig 需要新建一个Struct
	 * @param bShowDebug 生成DebugSphere
	 * @return
	 */
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE", AdvancedDisplay = 4))
	static UNeonAbilityTask_WaitForTargetsInViewport* WaitForTargetsInViewport(UGameplayAbility* OwningAbility, FNeonAbilityScanConfig ScanConfig,  bool bShowDebug = false);

protected:
	FNeonAbilityScanConfig ScanConfig = FNeonAbilityScanConfig();
	bool bShowDebug = false;
	TArray<FTargetDistanceInfo> CurrentTargets;

	// 
	/**
	 * Return all the targets that is eligible
	 * Subclass should override this function
	 * @param OutTargets 
	 * @param OverlapResults 
	 * @param CamLocation 
	 */
	virtual void FilterHitResults(TArray<FTargetDistanceInfo>& OutTargets, const TArray<FOverlapResult>& OverlapResults, const FVector& CamLocation);
	
	void QueryOverlapTargets(const FVector& Origin, TArray<FOverlapResult>& OutResults) const;
	void CheckTargetsArrayDifference(TArray<FTargetDistanceInfo>& NewTargets);

	virtual void OnDestroy(bool AbilityEnded) override;
	
	
private:
	// Overlap, cone component, trace, use partial sort
	virtual void FindNearbyTargetsByDistance();

	FTimerHandle TimerHandle;

	// Min render time TODO variable
	float MinRecentTime = 0.3f;
	


};
