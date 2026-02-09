// NeonScanComponent.h
// Overview:
// - UNeonScanComponent provides target-scanning and selection helpers that operate in screen-space.
// - It supports scanning within different screen shapes (circle/box), optional occlusion checks, and selecting top-K targets based on distance to screen center.
// - The component is intended to be used by abilities to determine valid target sets from visible AI actors.
//
// Notes:
// - All screen-space checks rely on the local player's APlayerController for projection and viewport metrics.
// - Distances used by selection are typically the 2D distance from the projected screen position to the screen center (in pixels).
// - Ratios (CurrentShrinkRatio, ScanCircleShrinkRatio, and FScanContext::Ratio) are expressed as a fraction of the viewport size/width/height depending on the shape.
// - Methods marked BlueprintCallable can be orchestrated from Blueprints, but heavy per-frame scanning should remain in C++ for performance.

#pragma once

#include "CoreMinimal.h"
#include "NeonScanData.h"
#include "AI/NeonAICommon.h"
#include "AI/Character/NeonAICharacter.h"
#include "Character/CharacterCompHookInterface.h"
#include "Components/ActorComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "NeonScanComponent.generated.h"

struct FNeonProjectileMessage;
class UIndicatorDescriptor;


class UXiaoYuAbilityConfig;

/**
 * Component that scans visible AI targets in screen-space and selects candidates based on proximity to screen center.
 *
 * Usage:
 * - Provide a list of candidate actors (usually AI enemies) and call FilterScanResults/FilterShrinkRadiusResults.
 * - Configure scan shape and ratios via FScanContext or the Blueprint-exposed ratios for simple cases.
 * - Optionally enable occlusion checks to exclude blocked targets from selection.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UNeonScanComponent : public UActorComponent, public ICharacterCompHookInterface
{
	GENERATED_BODY()

	public:	
		UNeonScanComponent();
	
protected:
	/**
	  * Returns the K elements with the smallest distance in Targets. Assumes distance is already computed.
	  * @param Targets    Input distances (Actor + distance metric).
	  * @param OutTargets Output array of up to K closest entries, sorted ascending by distance.
	  * @param K          Number of entries to return.
	  */
	 // void GetTopKTarget(const TArray<FTargetDistance>& Targets, TArray<FTargetDistance>& OutTargets, int32 K);

	 /** Ability system configuration asset used by scanning logic (ranges, trace channels, priorities). */
	 UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	 TObjectPtr<UXiaoYuAbilityConfig> AbilityConfig;

	 /**
	  * Utility gate to ensure client-only logic is not executed on dedicated servers.
	  * @return true if this runtime is not a dedicated server.
	  */
	 UFUNCTION(BlueprintCallable)
	 bool IsNotDedicatedServer();

	// Set distance to Target Distance
	template<typename DistanceCheckFunc>
	void IterateAndFilterTargets(TArray<FTargetDistance>& OutDistances, TSet<AActor*>* OptionalFullTargetsSet, const TArray<AActor*>& TargetActors,
	                             DistanceCheckFunc&& DistanceChecker);


	/**
	* Filters the provided TargetActors by screen-area and returns the closest ones to the screen center.
	* Does not apply a hard TopK internally; use GetTopKTarget or ProcessCandidateTargets for final selection.
	* @param OutTopK                         Output: valid targets sorted ascending by distance to screen center.
	* @param OutFullValidTargets			   Output: valid actors that did not fall within the screen-area ratio.
	* @param TargetActors                    Input actors to evaluate.
	*/
	UFUNCTION(BlueprintCallable)
	void FilterScanResults(TArray<AActor*>& OutTopK, TSet<AActor*>& OutFullValidTargets, const TArray<AActor*>& TargetActors);

	// 会处理区分大小怪逻辑
	UFUNCTION(BlueprintCallable)
	void FilterShrinkRadiusResults(TArray<AActor*>& OutTopK, const TArray<AActor*>& TargetActors,
	                               bool bNormalScanActivated);

	// @param OutFullValidTargets 可选输出，如果不需要收集全量目标可传 nullptr。
	// 输出的OutTopK是排序好了的
	void FilterScan_Internal(const FScanContext& Ctx, const TArray<AActor*>& TargetActors, TArray<AActor*>& OutTopK,
	                         TSet<AActor*>* OutFullValidTargets, bool bDoOcclusionCheck);

	UFUNCTION(BlueprintCallable)
	void ProcessCandidateTargets(TArray<FTargetDistance>& OutTargetDistances, int32 TopK,
	                             int32 CandidateK, bool bDoOcclusionCheck, APlayerController* PC);

	// Updated in AS
	UPROPERTY(BlueprintReadWrite)
	float CurrentShrinkRatio = 1.f;

	UPROPERTY(BlueprintReadWrite)
	float ScanCircleShrinkRatio = 0.3f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#pragma region WeakScan
public:
	UFUNCTION(BlueprintCallable)
	void AddWeakScanWidget();

#pragma endregion
	
#pragma region Connect
public:
	UFUNCTION(BlueprintCallable)
	FORCEINLINE TSet<AActor*> GetMarkedEnemies() { return MarkedEnemies; }
	
	// 被标记的敌人（会随着执行过程移除），在双端各自一份，Timer同步验证
	TSet<AActor*> MarkedEnemies;
	
	// 敌人命中次数
	UPROPERTY(BlueprintReadWrite)
	TMap<TObjectPtr<AActor>, int32> HitCounterMap;

	// 等待传播中的定时器 TODO Repair
	UPROPERTY()
	TMap<TWeakObjectPtr<AActor>, FTimerHandle> PendingConductions;

	/** 释放技能时，获得范围内所有敌方目标 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	TArray<AActor*> InitTargetEnemies(FVector AimLocation);

	/** 主逻辑：命中后进行传导，只在服务器 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void ConductDamage(AActor* SourceEnemy, float Radius = 500.f);

	/** 绑定Projectile Message Tag to Message Subsystem */
	UFUNCTION(BlueprintCallable)
	void ActivateConnect(FGameplayTag ProjectileMessageTag);
	
	void DeactivateConnect();

protected:
	/** 获取固定范围内的剩余标记敌人，按距离升序 */
	TArray<AActor*> GetMarkedEnemiesInRadius(AActor* Center, float Radius) const;

	/** 播放引爆标记特效 */
	UFUNCTION(BlueprintImplementableEvent)
	void TriggerMarkExplosion(AActor* Target);

	// 会直接筛选出和MarkedEnemies的交集，不再走集合
	UFUNCTION(BlueprintCallable)
	void IntersectMarkedEnemies(const TArray<AActor*>& InArray, TArray<AActor*>& Result);

	// TODO这得移到ScanWidgetManager里头
	void SetIndicator(ANeonCharacterBase* Target, ULyraIndicatorManagerComponent* Manager,
	                  USceneComponent* TargetComp,
	                  FName RandomBoneName);

	FGameplayMessageListenerHandle ProjectileMessageHandle;

// Indicator 只会在客户端存在
public:
	// 客户端结束时清理
	UFUNCTION(BlueprintCallable)
	void ClearAllIndicators();
	
protected:
	TMap<TWeakObjectPtr<ACharacter>, TArray<TWeakObjectPtr<UIndicatorDescriptor>>> IndicatorMap;

	// TODO 需要在Endplay结束时清理，本地和服务器分开维护
	UPROPERTY(BlueprintReadWrite)
	TMap<TObjectPtr<AActor>, FTimerHandle> ConnectTimerMap;
	
	// Creates the indicator, remove all widgets when the component destroyed
	UFUNCTION(BlueprintCallable)
	void AddIndicator(ANeonCharacterBase* Target);

	UFUNCTION(Client, Reliable)
	void ClientSyncMarkedEnemies(const TArray<AActor*>& Enemies);

	// Destroys the indicator for the given Target in Client.
	UFUNCTION(BlueprintCallable)
	void RemoveMarkedTarget(ACharacter* Target);
	
	void CheckHitCount();

	// 客户端不监听
	// 服务器监听：加入到MarkedEnemies，并且计时关闭
	UFUNCTION(BlueprintCallable)
	void OnReceiveConnectProjectileMessage(FGameplayTag Channel, const FNeonProjectileMessage& InMessage);

	// 监听MarkedEnemies的伤害信息
	UFUNCTION()
	void OnDamageAppliedCallback(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult);

	bool bIsConnected = false;

	bool bIsVoiceLinePlayed = false;

	// 服务器校验
	mutable int32 TotalHitCount = 0;
	mutable int32 CurrentHitCount = 0;

#pragma endregion

#pragma region ShrinkRadius
	virtual void OnCharacterDeathStart() override;
	virtual void OnCharacterDeathFinished() override {}
	virtual void OnCharacterRespawn() override {}

	UFUNCTION(BlueprintImplementableEvent)
	void CharacterDeathStart();
#pragma endregion
};

template <typename DistanceCheckFunc>
void UNeonScanComponent::IterateAndFilterTargets(TArray<FTargetDistance>& OutDistances, TSet<AActor*>* OptionalFullTargetsSet,
                                                 const TArray<AActor*>& TargetActors, DistanceCheckFunc&& DistanceChecker)
{
	OutDistances.Empty();
	
	if (OptionalFullTargetsSet)
		OptionalFullTargetsSet->Empty();

	for (AActor* Target : TargetActors)
	{
		if (!IsValid(Target) || !IsValid(AbilityConfig))
			continue;

		ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(Target);
		if (!IsValid(NeonAI) || !NeonAI->IsAlive())
			continue;

		// Check if the distance is valid. (Could be distance from Owner or distance from center)
		float DistanceValue = 0.f;
		if (!DistanceChecker(Target, DistanceValue))
			continue;

		OutDistances.Emplace(Target, DistanceValue);

		if (OptionalFullTargetsSet)
			OptionalFullTargetsSet->Add(Target);
	}
}
