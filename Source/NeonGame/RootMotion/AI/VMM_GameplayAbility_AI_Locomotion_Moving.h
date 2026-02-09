#pragma once
#include "CoreMinimal.h"
#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Base.h"
#include "VMM_GameplayAbility_AI_Locomotion_Moving.generated.h"


UCLASS()
class NEONGAME_API UVMM_GameplayAbility_AI_Locomotion_Moving : public UVMM_GameplayAbility_AI_Locomotion_Base
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AI_Locomotion_Moving(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
		const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
		const FGameplayEventData* InTriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	// Registered gameplay tag event handles (used for emotion registration)
	TMap<FGameplayTag, FDelegateHandle> RegisteredGameplayTagsEventHandles;

	FTimerHandle AutoCheckEmotionTimer;

	bool bIsEmotionBlock = false;


protected:
	virtual void OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted) override;

	virtual void OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted);

	/** Optionally override blend out handling to implement exactly original behavior */
	//virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus) override;


	//// Register / Unregister emotion changed handlers (migrated)
	//void RegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);
	//void UnRegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	//// Replicated logic from UVMM_GameplayAbility_Locomotion
	//void OnEmotionChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	// Helper: expose loop-response logic so ActivateAbility and emotion callback can reuse it
	void ResponseMovementLoop();
};