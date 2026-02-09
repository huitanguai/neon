// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Abilities/LyraGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AngelscriptAbilitySystemComponent.h"
#include "LyraAbilityTagRelationshipMapping.h"
#include "NativeGameplayTags.h"
#include "RootMotion/VMM_Types.h"
#include "Character/NeonCharacterDefines.h"
#include "LyraAbilitySystemComponent.generated.h"

class AActor;
class UGameplayAbility;
class ULyraAbilityTagRelationshipMapping;
class UObject;
class UAnimMontage;
struct FFrame;
struct FGameplayAbilityTargetDataHandle;

USTRUCT(BlueprintType)
struct FInputEventAbility
{
	GENERATED_USTRUCT_BODY()

	FGameplayTag GameplayTag;
	FGameplayAbilitySpecHandle SpecHandle;

	bool operator==(const FInputEventAbility& Other) const
	{
		return GameplayTag == Other.GameplayTag;
	}
};

// Cooldown reduction
UENUM(BlueprintType)
enum class EGameplayCooldownReductionType : uint8
{
	AbsoluteSeconds UMETA(DisplayName="Absolute Seconds"),                 // Subtract X seconds
	PercentOfTotal UMETA(DisplayName="Percent of Total Duration"),         // Subtract % of total duration
	PercentOfRemaining UMETA(DisplayName="Percent of Remaining Time")      // Subtract % of current remaining time
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAbilityKeyInputEvent,const FGameplayTag&,KeyTag,EAbilityGenericReplicatedEvent::Type,InputEvent,const FPredictionKey&,PredictionKey);

USTRUCT(BlueprintType)
struct FAbilityKeyInputEvent
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite)
	FGameplayTag InputKeyTag;
	UPROPERTY(BlueprintReadWrite)
	TEnumAsByte<EAbilityGenericReplicatedEvent::Type> InputEvent;
	UPROPERTY()
	FPredictionKey PredictionKey;
	UPROPERTY()
	FOnAbilityKeyInputEvent InputDelegate;
	
	void TriggerInputEvent() const
	{
		InputDelegate.Broadcast(InputKeyTag,InputEvent,PredictionKey);
	}
};


USTRUCT()
struct FAbilityKeyInputArray
{
	GENERATED_BODY()
public:
	FOnAbilityKeyInputEvent& GetOrCreatInputEventDelegate(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent)
	{
		for (auto Item = KeyEvents.CreateIterator(); Item; ++Item)
		{
			if (Item->InputKeyTag == KeyTag && Item->InputEvent == InputEvent)
			{
				return  Item->InputDelegate;
				
			}
		}
		FAbilityKeyInputEvent NewData{KeyTag,InputEvent,{}};
		return	KeyEvents.Add_GetRef(NewData).InputDelegate;
	}
	
	bool TriggerInputEvent(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent,const FPredictionKey& PredictionKey)
	{
		for (auto Item = KeyEvents.CreateIterator(); Item; ++Item)
		{
			if (Item->InputKeyTag == KeyTag && Item->InputEvent == InputEvent)
			{
				Item->PredictionKey = PredictionKey;
				Item->TriggerInputEvent();
				return true;
			}
		}
		return false;
	}
	
protected:
	UPROPERTY()
	TArray<FAbilityKeyInputEvent> KeyEvents;
};





NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_AbilityInputBlocked);

/**
 * ULyraAbilitySystemComponent
 *
 *	Base ability system component class used by this project.
 */
UCLASS()
class NEONGAME_API ULyraAbilitySystemComponent : public UAngelscriptAbilitySystemComponent
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilitySourceCancelled, const FGameplayTagContainer&, SourceTags);

	UPROPERTY(BlueprintAssignable)
	FOnAbilitySourceCancelled OnAbilitySourceCancelled;

	virtual void CancelAbilitySpec(FGameplayAbilitySpec& Spec, UGameplayAbility* Ignore) override;

	void BroadcastAbilityCancelSource(const FGameplayTagContainer& SourceTags);

	UFUNCTION(Client, Reliable)
	void ClientBroadcastAbilityCancelSource(const FGameplayTagContainer& SourceTags);

	UFUNCTION(Server, Reliable)
	void ServerBroadcastAbilityCancelSource(const FGameplayTagContainer& SourceTags);
	
	ULyraAbilitySystemComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~UActorComponent interface
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of UActorComponent interface

	virtual void InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor) override;

	typedef TFunctionRef<bool(const ULyraGameplayAbility* LyraAbility, FGameplayAbilitySpecHandle Handle)> TShouldCancelAbilityFunc;
	void CancelAbilitiesByFunc(TShouldCancelAbilityFunc ShouldCancelFunc, bool bReplicateCancelAbility);

	void CancelInputActivatedAbilities(bool bReplicateCancelAbility);

	UFUNCTION(BlueprintCallable, Category = "Lyra|AbilitySystem")
	void AbilityInputTagPressed(const FGameplayTag& InputTag);
	UFUNCTION(BlueprintCallable, Category = "Lyra|AbilitySystem")
	void AbilityInputTagReleased(const FGameplayTag& InputTag);
	
	
	void ProcessAbilityInput(float DeltaTime, bool bGamePaused);
	void ClearAbilityInput();

	bool IsActivationGroupBlocked(ELyraAbilityActivationGroup Group) const;
	void AddAbilityToActivationGroup(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* LyraAbility);
	void RemoveAbilityFromActivationGroup(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* LyraAbility);
	void CancelActivationGroupAbilities(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* IgnoreLyraAbility, bool bReplicateCancelAbility);

	// Uses a gameplay effect to add the specified dynamic granted tag.
	void AddDynamicTagGameplayEffect(const FGameplayTag& Tag);

	// Removes all active instances of the gameplay effect that was used to add the specified dynamic granted tag.
	void RemoveDynamicTagGameplayEffect(const FGameplayTag& Tag);

	/** Gets the ability target data associated with the given ability handle and activation info */
	void GetAbilityTargetData(const FGameplayAbilitySpecHandle AbilityHandle, FGameplayAbilityActivationInfo ActivationInfo, FGameplayAbilityTargetDataHandle& OutTargetDataHandle);

	/** Sets the current tag relationship mapping, if null it will clear it out */
	void SetTagRelationshipMapping(ULyraAbilityTagRelationshipMapping* NewMapping);
	
	/** Looks at ability tags and gathers additional required and blocking tags */
	void GetAdditionalActivationTagRequirements(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer& OutActivationRequired, FGameplayTagContainer& OutActivationBlocked) const;

	//Function extension start add by [liuxinghun]
	/**
	* Attempts to activate a **single** gameplay ability that matches the given tag and DoesAbilitySatisfyTagRequirements().
	*
	* It differs from GAS ASC TryActivateAbilitiesByTag which tries to activate *every* ability, whereas this version will pick a
	* random one and attempt to activate it.
	*
	* Returns true if the ability attempts to activate, and the reference to the Activated Ability if any.
	*
	* @param AbilityTags Set of Gameplay Tags to search for
	* @param ActivatedAbility The Gameplay Ability that was triggered on success (only returned if it is a GSCGameplayAbility)
	* @param bAllowRemoteActivation If true, it will remotely activate local/server abilities, if false it will only try to locally activate abilities.
	* @return bSuccess Returns true if it thinks it activated, but it may return false positives due to failure later in activation.
	*/
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	virtual bool ActivateAbilityByTags(const FGameplayTagContainer AbilityTags, ULyraGameplayAbility*& ActivatedAbility, const bool bAllowRemoteActivation = true);
	
	/**
	* Returns a list of currently active ability instances that match the given tags
	*
	* This only returns if the ability is currently running
	*
	* @param GameplayTagContainer The Ability Tags to search for
	*/
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	virtual TArray<UGameplayAbility*> GetActiveAbilitiesByTags(const FGameplayTagContainer GameplayTagContainer) const;
	
	/**
	* Attempts to activate the ability that is passed in. This will check costs and requirements before doing so.
	*
	* Returns true if it thinks it activated, but it may return false positives due to failure later in activation.
	*
	* @param AbilityClass Gameplay Ability Class to activate
	* @param ActivatedAbility The Gameplay Ability that was triggered on success (only returned if it is a GSCGameplayAbility)
	* @param bAllowRemoteActivation If true, it will remotely activate local/server abilities, if false it will only try to locally activate abilities.
	* @return bSuccess Returns true if it thinks it activated, but it may return false positives due to failure later in activation.
	*/
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	virtual bool ActivateAbilityByClass(TSubclassOf<UGameplayAbility> AbilityClass, ULyraGameplayAbility*& ActivatedAbility, bool bAllowRemoteActivation = true);

	/**
	* Returns a list of currently active ability instances that match the given class
	*
	* @param AbilityToSearch The Gameplay Ability Class to search for
	*/
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	TArray<UGameplayAbility*> GetActiveAbilitiesByClass(TSubclassOf<UGameplayAbility> AbilityToSearch) const;

	//Function extension end

	/**
	 * Should Only Be Called In SERVER
	 * Reduces the cooldown duration for any active GameplayEffect that matches the given cooldown tag(s).
	 * This works by adjusting the **start time** of the active GameplayEffect that represents the cooldown.
	 * Cooldown Tag is Asset tag in Neon.
	 * 
	 *
	 * @param AbilityTag			 GameplayTag of Ability (e.g., "Ability.Core.Invisible").
	 * @param CooldownTag			 Cooldown Tag (e.g., "Ability.Message.Cooldown.Invisible").
	 * @param ReductionValue         Amount to reduce the cooldown by. Meaning depends on ReductionType:
	 *                               - AbsoluteSeconds: value is in seconds.
	 *                               - PercentOfTotal: value is 0.0–1.0, fraction of total duration.
	 *                               - PercentOfRemaining: value is 0.0–1.0, fraction of remaining time.
	 * @param ReductionType          How to interpret ReductionValue: absolute seconds, % of total, % of remaining.
	 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	void ReduceCooldownWithMatchingTag(const FGameplayTag AbilityTag, const FGameplayTag CooldownTag, const float ReductionValue, EGameplayCooldownReductionType ReductionType);

	/** Returns true if the passed in ability is the current animating ability */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities", meta=(DisplayName="IsAnimatingAbility"))
	bool BP_IsAnimatingAbility(UGameplayAbility* Ability) const;

	/** Stops current montage if it's the one given as the Montage param */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities", meta=(DisplayName="ForceStopCurrentMontage"))
	void BP_StopMontageIfCurrent(const UAnimMontage* Montage, float OverrideBlendOutTime = -1.0f);

	/** Returns montage that is currently playing */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities", meta=(DisplayName="GetCurrentMontage"))
	UAnimMontage* BP_GetCurrentMontage() const;
	
public:
	virtual void ApplyAbilityBlockAndCancelTags(const FGameplayTagContainer& AbilityTags, UGameplayAbility* RequestingAbility, bool bEnableBlockTags, const FGameplayTagContainer& BlockTags, bool bExecuteCancelTags, const FGameplayTagContainer& CancelTags) override;

	void TryActivateAbilitiesOnSpawn();
	
	UFUNCTION()
	FOnAbilityKeyInputEvent& GetOrCreatInputEventDelegate(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent);
	UFUNCTION()
	void TriggerKeyInputEvent(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent,const FPredictionKey& PredictionKey);
	UFUNCTION(Server, Reliable)
	void Server_TriggerKeyInputEvent(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent,const FPredictionKey& PredictionKey);
	
protected:
	UFUNCTION()
	virtual void OnAbilityInputTagPressed(const FGameplayTag& InputTag);
	UFUNCTION()
	virtual void OnAbilityInputTagReleased(const FGameplayTag& InputTag);

	virtual void AbilitySpecInputPressed(FGameplayAbilitySpec& Spec) override;
	virtual void AbilitySpecInputReleased(FGameplayAbilitySpec& Spec) override;

	virtual void NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability) override;
	virtual void NotifyAbilityFailed(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason) override;
	virtual void NotifyAbilityEnded(FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, bool bWasCancelled) override;
	virtual void HandleChangeAbilityCanBeCanceled(const FGameplayTagContainer& AbilityTags, UGameplayAbility* RequestingAbility, bool bCanBeCanceled) override;

	/** Notify client that an ability failed to activate */
	UFUNCTION(Client, Unreliable)
	void ClientNotifyAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason);

	void HandleAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason);
protected:

	// If set, this table is used to look up tag relationships for activate and cancel
	UPROPERTY()
	TObjectPtr<ULyraAbilityTagRelationshipMapping> TagRelationshipMapping;

	// Handles to abilities that had their input pressed this frame.
	TArray<FGameplayAbilitySpecHandle> InputPressedSpecHandles;

	// Handles to abilities that had their input released this frame.
	TArray<FGameplayAbilitySpecHandle> InputReleasedSpecHandles;

	// Handles to abilities that have their input held.
	TArray<FGameplayAbilitySpecHandle> InputHeldSpecHandles;

	// Number of abilities running in each activation group.
	int32 ActivationGroupCounts[(uint8)ELyraAbilityActivationGroup::MAX];

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityBlockInputHeldSpecHandles;

	// Handles to abilities that had their input pressed this frame. use Event Data.
	TArray<FInputEventAbility> InputPressedEventGameplayTags;

	UPROPERTY()
	TArray<FGameplayTag> InputEventGameplayTags;
	bool HasInputEventGameplayTag(FGameplayTag InputTag);
	void HandleInputEventGameplayTag(FInputEventAbility InputEventAbility);

#if 1 // Virtual Animation Skills

	/*-----------------------------------------------------------------------------
		It comes from the virtual animation skills plug-in. 
		Once the two plug-ins need to be combined, we will focus on VAS.
	-----------------------------------------------------------------------------*/

public:

	/** Data structure for montages that were instigated locally (everything if server, predictive if client. replicated if simulated proxy) */
	FVirtualSkillParamsGroup SkillParamsGroup;

	UPROPERTY()
	FLocomotionMontageReplicatedInfo LocallyLocomotionMontageInfo;

	/** Data structure for replicating animation skill montage info to simulated clients */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedLocomotionMontage)
	FLocomotionMontageReplicatedInfo RepLocomotionMontageInfo;

	/** Replicated animation skill montage info callback */
	UFUNCTION()
	virtual void OnRep_ReplicatedLocomotionMontage();

	/** Set the replicated animation skill montage info */
	void SetRepLocomotionMontageInfo(const FLocomotionMontageReplicatedInfo& InData);

	/** Return the mutable replicated animation skill montage info */
	FLocomotionMontageReplicatedInfo& GetRepLocomotionMontageInfo_Mutable();

	/** Return the const  replicated animation skill montage info */
	FORCEINLINE const FLocomotionMontageReplicatedInfo& GetRepLocomotionMontageInfo() const { return RepLocomotionMontageInfo; }

public:

	/** Plays a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual UAnimMontage* PlaySkillMontage(const FLocomotionMontageReplicatedInfo& InMontageInfo);

	/** Stop a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual void StopSkillMontage(int32 LocalID);

protected:

	/** Ask the server to send animation skill montage data, @See::PlaySkillMontage  */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerPlaySkillMontage(FLocomotionMontageReplicatedInfo InSkillMontageInfo);
	
	/** Ask the server to send animation skill montage data, @See::PlaySkillMontage  */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerStopSkillMontage(uint32 LocalID);

public:

	/** Return current skill montage */
	UAnimMontage* GetSkillMontage() const;

	/** Return current skill params group */
	FORCEINLINE const FVirtualSkillParamsGroup& GetSkillParamsGroup() const { return SkillParamsGroup; }

#endif // Virtual Animation Skills

	FGameplayAbilitySpec* GetAbilitySpecByInputTag(const FGameplayTag& InputTag);


#pragma region Prediction
public:
	UPROPERTY()
	FPredictionMontageInfo LocallyPredictionMontageInfo;

	/** Data structure for replicating animation Prediction montage info to simulated clients */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedPredictionMontageInfo)
	FPredictionMontageInfo ReplicatedPredictionMontageInfo;

	/** Replicated animation Prediction montage info callback */
	UFUNCTION()
	virtual void OnRep_ReplicatedPredictionMontageInfo();

	/** Set the replicated animation Prediction montage info */
	void SetReplicatedPredictionMontageInfo(const FPredictionMontageInfo& InData);

	/** Return the mutable replicated animation Prediction montage info */
	FPredictionMontageInfo& GetReplicatedPredictionMontageInfo_Mutable();

	/** Return the const  replicated animation Prediction montage info */
	FORCEINLINE const FPredictionMontageInfo& GetReplicatedPredictionMontageInfo() const { return ReplicatedPredictionMontageInfo; }
public:
	UAnimMontage* GetPredictionMontage() const;
	virtual UAnimMontage* PlayPredictionMontage(const FPredictionMontageInfo& InMontageInfo);
	virtual void StopPredictionMontage(int32 LocalID);

	UFUNCTION(Server, Reliable)
	void ServerPlayPredictionMontage(FPredictionMontageInfo InPredictionMontageInfo);
	UFUNCTION(Server, Reliable)
	void ServerStopPredictionMontage(uint32 LocalID);
#pragma endregion


#pragma region ObstacleCrossing
public:
	bool FallingCheckObstacleCrossing(bool bClient = true);
#pragma endregion

private:
	UPROPERTY()
	FAbilityKeyInputArray KeyInputArray;



public:
	/** A generic callback anytime an ability is activated (started) */
	FGenericAbilityDelegate AbilityPreActivatePostCallbacks;
};


