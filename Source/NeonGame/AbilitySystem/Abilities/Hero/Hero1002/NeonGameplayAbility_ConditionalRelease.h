// Conditional release ability with gated execution and preview support.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/NeonAbilityPreviewTypes.h"
#include "NeonGameplayAbility_ConditionalRelease.generated.h"

class ANeonCharacterBase;
class ULyraEquipmentInstance;
class UAnimMontage;
class UWorld;
class UAbilityTask_WaitInputRelease;
class UNeonAbilityTask_PlayMontageWaitForEvent;
class UPreviewEffectComponent;

USTRUCT(BlueprintType)
struct FConditionalReleaseState
{
	GENERATED_BODY()

	// 输入释放之后才为true
	UPROPERTY(BlueprintReadWrite)
	bool bInputReceived = false;
	// 如果开始动画为空，那么这个会被设置为true
	UPROPERTY(BlueprintReadWrite)
	bool bAnimationNotified = false;
	UPROPERTY(BlueprintReadWrite)
	bool bConditionalExecuted = false;
	UPROPERTY(BlueprintReadWrite)
	bool bAfterExecuted = false;

	void Reset()
	{
		bInputReceived = false;
		bAnimationNotified = false;
		bConditionalExecuted = false;
		bAfterExecuted = false;
	}

	void MarkInputReceived() { bInputReceived = true; }
	void MarkAnimationNotified() { bAnimationNotified = true; }
	bool IsReady() const { return bInputReceived && bAnimationNotified; }

	bool TryMarkConditionalExecuted();
};

/**
 * Base ability for conditional releases requiring both input release and animation notify to fire.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_ConditionalRelease : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()
public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UFUNCTION(BlueprintCallable)
	void ReequipWeapon(bool bWasCancelled);

	UFUNCTION()
	void OnCurrentWeaponToBack(ANeonCharacterBase* Character, ULyraEquipmentInstance* EquipmentInstanceInstance);

	// Animation flow
	void PlayAnimation();

	// Preview setup hooks
	UFUNCTION()
	virtual bool GetPreviewAimLocation(FVector& OutAimLocation) const;

	// 技能AbilityMontage动画结束时触发
	UFUNCTION(BlueprintImplementableEvent)
	void OnAbilityAnimationEnded(const FGameplayTag EventTag = FGameplayTag(), const FGameplayEventData EventData = FGameplayEventData());

	// 先结束技能再调用
	UFUNCTION(BlueprintCallable)
	void PlayEndMontage();

	// Input / notify callbacks
	UFUNCTION()
	void InputReleaseCallBack(float TimerHeld);

	UFUNCTION()
	void OnEventReceivedCallback(const FGameplayTag EventTag, const FGameplayEventData EventData);

	// Execution gates
	UFUNCTION(BlueprintImplementableEvent)
	void ExecuteConditionalRelease();

	UFUNCTION(BlueprintImplementableEvent)
	void ExecuteInputRelease();

	void TryExecuteConditionalRelease();
	void CleanupTasksAndTimers();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag AnimationEventTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Montage.Trigger"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> AbilityMontage;

	// Optional montage for ending flow; falls back to AbilityMontage when unset
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> EndAbilityMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bUseEmptyHand = false;

	// 是否顺切空手
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bForceEmptyHand = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bUseTargetRotation = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bPreserveAbilityModeOnEnd = false;

	// Ignore 
	/*UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bPreserveAbilityModeOnEnd = false;*/

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTagContainer ConcurrentAbilityTags;
	
	UPROPERTY(BlueprintReadWrite)
	FConditionalReleaseState ReleaseState;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ConditionalRelease|Preview")
	FNeonAbilityPreviewParams PreviewParams;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "ConditionalRelease|Preview", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPreviewEffectComponent> PreviewEffectComponent;

protected:
	// 决定是否向服务器同步客户端数据
	virtual bool WantsTargetDataReplication() const { return false; }
	// 决定是否向服务器同步客户端数据
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_WantsTargetDataReplication();
	
	virtual void HandleServerTargetData(const FGameplayAbilityTargetDataHandle& InData, FGameplayTag ApplicationTag) {}
	virtual void OnTargetDataProcessed() {}
	
	UFUNCTION(BlueprintCallable)
	void SendClientTargetDataToServer(const FGameplayAbilityTargetDataHandle& TargetData);

	bool bIsEmptyHandBefore = false;
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> ConditionalReleaseTask;

private:
	void RegisterTargetDataCallbacks();
	void UnregisterTargetDataCallbacks();
	void OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& InData, FGameplayTag ApplicationTag);
	UNeonAbilityTask_PlayMontageWaitForEvent* CreateMontageTask(UAnimMontage* MontageToPlay, FName TaskInstanceName, FName StartSectionName, bool bStopWhenAbilityEnds);

	FDelegateHandle OnTargetDataReadyCallbackDelegateHandle;
};
