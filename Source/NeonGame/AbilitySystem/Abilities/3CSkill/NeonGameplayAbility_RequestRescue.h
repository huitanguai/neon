#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "NeonGameplayAbility_RequestRescue.generated.h"

UCLASS()
class NEONGAME_API UNeonGameplayAbility_RequestRescue : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_RequestRescue(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr,
	                                const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
};
