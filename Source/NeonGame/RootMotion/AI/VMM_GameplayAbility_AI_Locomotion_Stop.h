#pragma once

#include "CoreMinimal.h"
#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Base.h"
#include "VMM_GameplayAbility_AI_Locomotion_Stop.generated.h"

UCLASS()
class NEONGAME_API UVMM_GameplayAbility_AI_Locomotion_Stop : public UVMM_GameplayAbility_AI_Locomotion_Base
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AI_Locomotion_Stop(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const;


	virtual void ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
		const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
		const FGameplayEventData* InTriggerEventData) override;

	virtual bool ResponseMovementStop();

protected:
	/** Optionally override blend out handling to implement exactly original behavior */
	//virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus) override;

	virtual void OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted);

};