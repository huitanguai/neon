#pragma once
#include "CoreMinimal.h"
#include "NeonAIAbilityBase.h"
#include "NeonAIAbilityMontageBase.h"
#include "Components/SkinnedMeshComponent.h"
#include "NeonAIAbilityMeleeBase.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
class UAbilityTask_PlayMontageAndWait;
/**
 * @brief 近战技能的基础类
 * @note 该类主要用于处理近战技能的动画和伤害计算，如果启用连击的话，必须设置Ability为实例化方式
 */
UCLASS()
class UNeonAIAbilityMeleeBase : public UNeonAIAbilityMontageBase
{
	GENERATED_BODY()

protected:
	UNeonAIAbilityMeleeBase();

public:
	//~ Begin UObject Interface
	virtual void PostLoad() override;
	//~ End UObject Interface
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool TargetCheckPass(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const
	                             FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	UFUNCTION(BlueprintCallable, Category="NeonAI|Ability|Melee")
	bool IsTargetInMeleeRange() const;

	virtual bool PlayAbilityMontage(const UAnimMontage* AbilityMontage, float PlayRate = 1.f, const FName& StartSection = NAME_None, bool bStopWhenAbilityEnds = true, float RootMotionTranslationScale = 1) override;

protected:
	virtual void OnAnimMontageFinishedNormally() override;

	virtual void OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData) override;

	UFUNCTION()
	void OnMeleeTraceStart(FNeonMeleeTraceInstanceHandle TraceHandle, bool InUseCustomHitDir, float InCustomHitDir);
	
protected:
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee", meta=(ClampMin=0.f, ClampMax=3000.f, UIMin=0.f, UIMax=1000.f, EditCondition="bCheckTargetActor", EditConditionHides))
	// float AttackRange_DistanceXY = 250.f;
	//
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee", meta=(ClampMin=0.f, ClampMax=3000.f, UIMin=0.f, UIMax=300.f, EditCondition="bCheckTargetActor", EditConditionHides))
	// float AttackRange_DistanceZ = 100.f;
	//
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee", meta=(ClampMin=0.f, ClampMax=360.f, UIMin=0.f, UIMax=180.f, EditCondition="bCheckTargetActor", EditConditionHides))
	// float AttackRange_Angle = 45.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee|Combo", meta=(ClampMin = 2, UIMin = 2, ClampMax = 10, UIMax = 10, EditCondition="bEnableCombo", EditConditionHides))
	int32 ComboCount = 2;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee|Combo", meta=(Categories="Event.Montage.Shared", EditCondition="bEnableCombo", EditConditionHides))
	FGameplayTagContainer ComboTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee|Combo")
	uint8 bEnableCombo : 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Melee")
	TSubclassOf<UGameplayEffect> MeleeGameplayEffect;
	
private:
	int32 RemainMeleeTimes = -1;

	// 已应用伤害的目标Actor
	TSet<TObjectKey<AActor>> AppliedDamageActors;

	bool bUseCustomHitDir = false;

	float CustomHitDir;
};
