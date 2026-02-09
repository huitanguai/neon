#pragma once

#include "CoreMinimal.h"

#include "Abilities/Tasks/AbilityTask.h"
#include "Animation/AnimMontage.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimInstance.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonAbilityTask_PlayPredictionMontageWaitForEvent.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonPlayPredictionMontageWaitForEventDelegate, FGameplayTag, EventTag, FGameplayEventData, EventData);


// 此任务创建的蒙太奇只在本地执行, 通过RPC发送蒙太奇到服务器执行蒙太奇
UCLASS()
class NEONGAME_API UNeonAbilityTask_PlayPredictionMontageWaitForEvent : public UAbilityTask
{
	GENERATED_BODY()

public:
	UNeonAbilityTask_PlayPredictionMontageWaitForEvent(const FObjectInitializer& ObjectInitializer);

	~UNeonAbilityTask_PlayPredictionMontageWaitForEvent();

	virtual void Activate() override;
	virtual void ExternalCancel() override;
	virtual FString GetDebugString() const override;
	virtual void OnDestroy(bool AbilityEnded) override;

	/** The montage completely finished playing */
	UPROPERTY(BlueprintAssignable)
	FNeonPlayPredictionMontageWaitForEventDelegate OnCompleted;

	/** The montage started blending out */
	UPROPERTY(BlueprintAssignable)
	FNeonPlayPredictionMontageWaitForEventDelegate OnBlendOut;

	/** The montage was interrupted */
	UPROPERTY(BlueprintAssignable)
	FNeonPlayPredictionMontageWaitForEventDelegate OnInterrupted;

	/** The ability task was explicitly cancelled by another ability */
	UPROPERTY(BlueprintAssignable)
	FNeonPlayPredictionMontageWaitForEventDelegate OnCancelled;

	/** One of the triggering gameplay events happened */
	UPROPERTY(BlueprintAssignable)
	FNeonPlayPredictionMontageWaitForEventDelegate EventReceived;

	/**
	* Unbinds all animation delegate on this Ability Task (except OnCanceled)
	*/
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks")
    void UnbindAllDelegate();

	/**
	* Play a montage and wait for it end. If a gameplay event happens that matches EventTags (or EventTags is empty),
	* the EventReceived delegate will fire with a tag and event data.
	*
	* If StopWhenAbilityEnds is true, this montage will be aborted if the ability ends normally. It is always stopped
	* when the ability is explicitly cancelled.
	*
	* On normal execution, OnBlendOut is called when the montage is blending out, and OnCompleted when it is completely done playing
	* OnInterrupted is called if another montage overwrites this, and OnCancelled is called if the ability or task is cancelled
	*
	* @param TaskInstanceName Set to override the name of this task, for later querying
	* @param MontageToPlay The montage to play on the character
	* @param EventTags Any gameplay events matching this tag will activate the EventReceived callback. If empty, all events will trigger callback
	* @param Rate Change to play the montage faster or slower
	* @param StartSection Change to montage section to play during montage
	* @param bStopWhenAbilityEnds If true, this montage will be aborted if the ability ends normally. It is always stopped when the ability is explicitly cancelled
	* @param AnimRootMotionTranslationScale Change to modify size of root motion or set to 0 to block it entirely
	*/
	UFUNCTION(BlueprintCallable, Category= "Ability|GAS Companion|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
    static UNeonAbilityTask_PlayPredictionMontageWaitForEvent* PlayMontageAndWaitForEvent(
        UGameplayAbility* OwningAbility,
        FName TaskInstanceName,
        UAnimMontage* MontageToPlay,
        FGameplayTagContainer EventTags,
        float Rate = 1.f,
        FName StartSection = NAME_None,
        bool bStopWhenAbilityEnds = true,
        float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Ability|GAS Companion|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UNeonAbilityTask_PlayPredictionMontageWaitForEvent* CreatePlayPredictionMontageWaitForEvent(UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay);

	FPredictionMontageInfo& GetMontageInfo_Mutable()
	{
		return MontageInfo;
	}

	FORCEINLINE const FPredictionMontageInfo& GetMontageInfo() const
	{
		return MontageInfo;
	}
private:
	FPredictionMontageInfo MontageInfo;

	/** List of tags to match against gameplay events */
	UPROPERTY()
	FGameplayTag EventTags;
	/** Checks if the ability is playing a montage and stops that montage, returns true if a montage was stopped, false if not. */
public:
	bool StopPlayingMontage() const;

	void OnMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted) const;
	void OnAbilityCancelled() const;
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	
	FOnMontageBlendingOutStarted BlendingOutDelegate;
	FOnMontageEnded MontageEndedDelegate;
	FDelegateHandle CancelledHandle;
public:
	int InstanceID = 0;
	static int GenetateInstanceID;
};
