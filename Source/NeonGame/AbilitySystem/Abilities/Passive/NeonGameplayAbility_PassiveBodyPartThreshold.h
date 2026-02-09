// 被动技能：当 Hit DA 中启用「被动血量阈值」的部位其血量低于配置的百分比时触发主动 GA 并挂状态 Tag。
// 部位与阈值在 Hit DA 的 FBodyPartInfo/FCombinedBodyPartInfo 上配置（开关 + 触发阈值%）。

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/Passive/NeonGameplayAbility_PassiveBase.h"
#include "NeonGameplayAbility_PassiveBodyPartThreshold.generated.h"

class UHitReactionComponent;

/**
 * 被动：监听部位血量，任意在 Hit DA 中启用「被动血量阈值触发」的部位低于其阈值时触发主动 GA 并给 Owner 挂 Tag。
 * 部位名与阈值在 Hit DA 的 BodyPartInfo/CombinedBodyPartInfo 上配置（bEnablePassiveThreshold + PassiveThresholdPercent）。
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_PassiveBodyPartThreshold : public UNeonGameplayAbility_PassiveBase
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_PassiveBodyPartThreshold(const FObjectInitializer& ObjectInitializer);

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** 触发时用于查找并激活主动 GA 的标签集合 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassiveBodyPartThreshold")
	FGameplayTagContainer ActiveAbilityTags;

	/** 触发后添加到 ASC 的状态 Tag，供 TA 与行为树使用 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassiveBodyPartThreshold", meta = (Categories = "GameplayTag"))
	FGameplayTag StateTagToAdd;

	/** 为 true 时：当某部位血量回升到阈值以上后，再次低于阈值可再次触发；否则每个部位仅触发一次 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassiveBodyPartThreshold")
	bool bCanTriggerAgainAfterHeal = false;

	UFUNCTION()
	void OnBodyPartHealthChanged(const FName& BodyPartName, float OldValue, float NewValue);

private:
	void TryTriggerFromPartHealth(UHitReactionComponent* HitComp, const FName& BodyPartName, float CurrentHealth, float ThresholdPercent);
	void TriggerActiveAbilityAndAddTag();

	/** 已因「低于阈值」触发过的部位（当 bCanTriggerAgainAfterHeal 为 true 时，该部位回升到阈值以上会从此集合移除） */
	UPROPERTY(Transient)
	TSet<FName> TriggeredParts;
};
