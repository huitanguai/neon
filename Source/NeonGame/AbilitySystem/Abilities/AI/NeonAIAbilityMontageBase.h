#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonAIAbilityBase.h"
#include "NeonAIAbilityMontageBase.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;

UCLASS()
class UNeonAIAbilityMontageBase : public UNeonAIAbilityBase
{
	GENERATED_BODY()
	
public:
	UNeonAIAbilityMontageBase();

	//~ Begin UObject Interface
	virtual void PostInitProperties() override;
	//~ End UObject Interface

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION(BlueprintCallable)
	virtual bool PlayAbilityMontage(const UAnimMontage* AbilityMontage, float PlayRate = 1.f, const FName& StartSection = NAME_None, bool bStopWhenAbilityEnds = true, float RootMotionTranslationScale = 1.f);

	UFUNCTION(BlueprintCallable)
	virtual bool ChooseMontageToPlay(const FNeonAIAbilityMontageChooseInputParams& InputParams, FNeonAIAbilityMontageChooseOutputParams& OutputParams) const;
	
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_ChooseMontageToPlay(const FNeonAIAbilityMontageChooseInputParams& InputParams, FNeonAIAbilityMontageChooseOutputParams& OutputParams) const;
	
	bool CheckActiveMontageSlotsPass(const FGameplayAbilityActorInfo* ActorInfo) const;
	
	virtual int CheckNeonAIConditionPassIndex(const TArray<FNeonAIAbilityAnimMontageConfig>& MontageConfigs, int32 SearchStartIndex, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const;

	int GetMontageConfigsNum() const;
	
#pragma region Montage Delegates
	
	UFUNCTION()
	void OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnAnimMontageTaskBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnAnimMontageTaskInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);
	
	UFUNCTION()
	void OnAnimMontageTaskCancelled(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	virtual void OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	// Completed
	virtual void OnAnimMontageFinishedNormally();

	// Interrupted
	virtual void OnAnimMontageFinishedAbnormally();

	// BlendOut
	virtual void OnAnimMontageFinishedBlendOut();

	virtual void OnReceivedInjuredEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	virtual void OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	virtual void OnReceivedAttackStartEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnReceivedInjuredEvent(FGameplayTag EventTag, FGameplayEventData EventData);
	
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnAnimMontageFinishedNormally();

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnAnimMontageFinishedAbnormally();

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnAnimMontageFinishedBlendOut();
	
#pragma endregion 
	
	// 冻结控制器旋转更新
	UFUNCTION(BlueprintCallable)
	void TryFrozenControllerRotationUpdate();

	// 恢复控制器旋转更新
	UFUNCTION(BlueprintCallable)
	void ResumeControllerRotationUpdate();

	UFUNCTION(BlueprintCallable)
	void EnableServerCharacterMeshRefreshBones();

	UFUNCTION(BlueprintCallable)
	void DisableServerCharacterMeshRefreshBones();

	virtual bool ChooseMontageToPlayInternal(const FNeonAIAbilityMontageChooseInputParams& InputParams, FNeonAIAbilityMontageChooseOutputParams& OutputParams) const;

private:
	virtual bool PlayAbilityMontageInternal(const UAnimMontage*  AbilityMontage, float PlayRate = 1.f, const FName& StartSection = NAME_None, bool bStopWhenAbilityEnds = true, float RootMotionTranslationScale = 1.f);

protected:
	// 配置的槽位如果有正在激活的蒙太奇将会阻挡当前技能的激活
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage", meta=(GetOptions = "/Script/NeonGame.NeonAIAbilitySettings.GetCommonAnimationSlotOptions"))
	TArray<FName> BlockAbilityWhenActiveMontageSlots;

	// 从哪些来源中选择蒙太奇
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage", meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonAIAbilityAnimMontageChooseSource"))
	uint8 AbilityMontageChooseSource;

	// 从AbilityConfig中选择的蒙太奇配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage", meta = (EditCondition = "bShowAbilityMontageConfigs", EditConditionHides))
	TArray<FNeonAIAbilityAnimMontageConfig> AbilityMontages;

	// 动画蒙太奇播放期间观测的事件类型
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage", meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonAIAbilityEventType", EditCondition="true"))
	int32 ObservedEventTypes;

	// 动画蒙太奇播放期间观测的事件Tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage")
	FGameplayTagContainer ObservedEventTags;

	// 是否随机选择蒙太奇
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage")
	uint8 bRandomChooseMontage : 1;

	// 是否在判断是否能激活技能时选择播放的动作，选择不到到动作则不能激活技能
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage")
	uint8 bChooseMontagePreActivation : 1;

	// 是否在蒙太奇播放过程中冻结控制器旋转更新
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, DisplayName = "bFrozenControllerRotationUpdate", Category="Montage")
	uint8 bDisableVMMTurnInPlace : 1 = false;

	// 是否在技能激活期间允许服务器蒙太奇动画骨骼更新
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Montage")
	uint8 bServerMeshRefreshBones : 1 = false;

	// 是否显示技能中的蒙太奇配置
	UPROPERTY()
	uint8 bShowAbilityMontageConfigs : 1 = true;

	// 是否在Ability激活时自动播放蒙太奇
	UPROPERTY(BlueprintReadWrite, Category="Montage")
	uint8 bAutoPlayMontageWhenAbilityActivated : 1 = true;

protected:
	UPROPERTY(Transient, BlueprintReadWrite)
	mutable int32 LastChosenMontageIndex = INDEX_NONE;
	UPROPERTY(Transient, BlueprintReadWrite)
	mutable ENeonAIAbilityAnimMontageChooseSource LastChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::None;
	UPROPERTY(Transient, BlueprintReadWrite)
	mutable TWeakObjectPtr<const UAnimMontage> LastChosenMontage;
	
	UPROPERTY(Transient, BlueprintReadWrite)
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> MontageTask;

	UPROPERTY(Transient, BlueprintReadWrite)
	uint8 bEndAbilityOnMontageFinishedNormally : 1 = true;
	UPROPERTY(Transient, BlueprintReadWrite)
	uint8 bEndAbilityOnMontageFinishedAbnormally : 1 = true;
	UPROPERTY(Transient, BlueprintReadWrite)
	uint8 bEndAbilityOnMontageFinishedBlendOut : 1 = true;
	
	uint8 bHasBlueprintChooseMontageToPlay : 1;
	uint8 bHasBlueprintOnAnimMontageFinishedNormally : 1;
	uint8 bHasBlueprintOnAnimMontageFinishedAbnormally : 1;
	uint8 bHasBlueprintOnAnimMontageFinishedBlendOut : 1;
	uint8 bHasBlueprintOnReceivedInjuredEvent : 1;
	uint8 bHasBlueprintOnReceivedAttackHitEvent : 1;
	uint8 bHasBlueprintOnReceivedGameplayEvent : 1;

private:
	FRotator CachedControllerRotation;

	EVisibilityBasedAnimTickOption CachedVisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;;

	uint8 bHasChangeAnimTickOption : 1 = false;

	uint8 bHasCachedAttackLocation : 1 = false;
};