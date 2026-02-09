#pragma once

#include "CoreMinimal.h"
#include "NeonAIAbilityMontageBase.h"
#include "NeonAIAbility_TriggerInvasion.generated.h"

UCLASS()
class UNeonAIAbility_TriggerInvasion : public UNeonAIAbilityMontageBase
{
	GENERATED_BODY()

	UNeonAIAbility_TriggerInvasion();
	
public:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual void OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData) override;
	
protected:
	bool TryTriggerInvasionEvent(bool bFirstTrigger, const FGameplayAbilityActorInfo* ActorInfo);
	
	virtual void OnAnimMontageFinishedAbnormally() override;

	virtual void OnReceivedInjuredEvent(FGameplayTag EventTag, FGameplayEventData EventData) override;
	
	// 入侵事件成功对应的标签
	UPROPERTY(EditAnywhere, Category=Invasion, meta=(Categories="Event.AI.Invasion"), DisplayName="监听的入侵过程标签")
	FGameplayTagContainer TriggerInvasionSuccessTags;

	// 成功时触发的入侵事件标签
	UPROPERTY(EditAnywhere, Category=Invasion, meta=(Categories="Event.AI.Invasion"), DisplayName="触发的入侵事件标签")
	FGameplayTag TriggerInvasionEventTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion"), false);

	// 触发时的特效标签
	UPROPERTY(EditAnywhere, Category=Invasion, meta=(Categories="GameplayCue.Invasion.Trigger"), DisplayName="触发时的特效标签")
	FGameplayTag TriggerInvasionCueTag;
	
	UPROPERTY(EditAnywhere, Category=Invasion, meta=(Categories="GameplayCue", EditCondition = "bKillSelfWhenTriggerSuccess"), DisplayName="自杀时的特效标签")
	FGameplayTag KillSelfCueTag;

	UPROPERTY(EditAnywhere, Category=Invasion, meta=(Categories="Damage", EditCondition = "bKillSelfWhenTriggerSuccess"), DisplayName="自杀时的伤害类型信息")
	FGameplayTag KillSelfDamageTypeTag;

	UPROPERTY(EditAnywhere, Category=Invasion, meta=(DisplayName="触发成功时是否立即结束技能"))
	uint8 bEndAbilityImmediatelyWhenTriggerSuccess : 1 = false;

	UPROPERTY(EditAnywhere, Category=Invasion, meta=(DisplayName="触发成功时是否自杀"))
	uint8 bKillSelfWhenTriggerSuccess : 1 = true;

	mutable int32 RemainTryTimes = -1;

	uint8 bTryInvasionSuccess : 1 = false;
};
