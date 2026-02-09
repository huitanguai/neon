#pragma once

#include "CoreMinimal.h"
#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Base.h"
#include "VMM_GameplayAbility_AI_Locomotion_Start.generated.h"

UCLASS()
class NEONGAME_API UVMM_GameplayAbility_AI_Locomotion_Start : public UVMM_GameplayAbility_AI_Locomotion_Base
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AI_Locomotion_Start(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
		const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
		const FGameplayEventData* InTriggerEventData) override;

protected:
	virtual void OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted);

	virtual void OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted);

	/** Optionally override blend out handling to implement exactly original behavior */
	virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus) override;

};