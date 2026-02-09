#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_Dash.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
class UCurveFloat;


/**
 * UNeonGameplayAbility_Dash
 *
 *	Gameplay ability used for character Dash.
 */
UCLASS()
class UNeonGameplayAbility_Dash : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Dash(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool OnTick(float DeltaTime) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
public:
	bool SelectDirectionalMontage(FVector InFacingDirection, FVector InMovementDirection, UAnimMontage*& OutAnimMontage, bool& bOutBiasForwardMovement);
	
	UPROPERTY(EditAnywhere, Category = "Dash")
	float AbilityDuration = 0.55f;

	UPROPERTY(EditAnywhere, Category = "Dash")
	float CostEnergy = 20.f;

	UPROPERTY(EditAnywhere, Category = "Dash")
	TObjectPtr<UCurveFloat> VTCurve;

	UPROPERTY(EditAnywhere, Category="Dash")
	TObjectPtr<UAnimMontage> DashFwdMontage;

	UPROPERTY(EditAnywhere, Category = "Dash")
	TObjectPtr<UAnimMontage> DashBwdMontage;

	UPROPERTY(EditAnywhere, Category = "Dash")
	TObjectPtr<UAnimMontage> DashLeftMontage;

	UPROPERTY(EditAnywhere, Category = "Dash")
	TObjectPtr<UAnimMontage> DashRightMontage;

	UPROPERTY(EditAnywhere, Category = "Dash")
	float MontagePlayRate = 1.f;

	UPROPERTY(EditAnywhere, Category = "Dash")
	FName CancelAnimationTag = TEXT("LowerBody");

	UPROPERTY(Transient)
	TObjectPtr<UObject> TaskObject1;

	FVector Direction = FVector::ZeroVector;
	float CurrentRunTime = 0.f;
};
