#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonAIAbilityBase.h"
#include "AI/NeonAICommon.h"
#include "Base/Hit/NeonHitCommon.h"
#include "NeonAIAbility_PerformanceByChoose.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
class UChooserTable;

// Performance animation ChooserTable filter parameters (input for CHT evaluation)
USTRUCT(BlueprintType)
struct FPerformanceAnimChooserFilterParameters
{
	GENERATED_USTRUCT_BODY()

	// 1 AI current behavior state tags (e.g., AI.State.Idle, AI.State.Combat)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	FGameplayTagContainer AIStateTags;

	// 2 Is character injured
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	bool bIsInjured = false;

	// 3 Injured flags (limb injury state)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	ENeonAILimbInjuredFlags InjuredFlags = ENeonAILimbInjuredFlags::None;

	// 4 Facing direction (reuse hit direction enum)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	EHitAnimDirection FacingDirection = EHitAnimDirection::Default;

	// 5 Is character in air
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	bool bIsInAir = false;

	// Owner object for Chooser evaluation (for rewind support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Performance")
	TObjectPtr<UObject> Owner = nullptr;
};

UCLASS()
class UNeonAIAbility_PerformanceByChoose : public UNeonAIAbilityBase
{
	GENERATED_BODY()

public:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PerformanceChooseTable")
	TSoftObjectPtr<UChooserTable> PerformanceChooseTable;

private:

	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> MontageTask = nullptr;

	UAnimMontage* GetPerformanceAnimMontageByChooser();

	void PlayPerformanceAnim(UAnimMontage* Montage);

	UFUNCTION()
	void OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData);
};