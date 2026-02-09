#pragma once

#include "CoreMinimal.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "NeonAIAbilityMeleeBase.h"
#include "NeonAIAbilitySpecialEffectsBase.generated.h"

/**
 * Melee AI ability base with optional buff application on hit.
 */
UCLASS()
class UNeonAIAbilitySpecialEffectsBase : public UNeonAIAbilityMeleeBase
{
	GENERATED_BODY()

protected:

	
	virtual void OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData) override;

	// Buff applied to hit targets.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee|Buff")
	FBuffConfig HitBuffConfig;
};
