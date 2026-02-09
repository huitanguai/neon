#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h" // Required for FDataRegistryId
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "NeonGameplayAbility_QuickThrowGrenade.generated.h"

class UNeonQuickThrowGrenadeDataAsset;
class UAnimMontage;
class AActor;
class UNeonProjectileComponent;
class UNeonBackpackComponent;
class ALyraCharacter;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;

/**
 * UNeonGameplayAbility_QuickThrowGrenade
 *
 * Gameplay ability for quickly throwing a grenade.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_QuickThrowGrenade : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_QuickThrowGrenade(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION()
	void OnMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData);

	int32 GetCurEquipmentGrenadeID();
public:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UNeonQuickThrowGrenadeDataAsset> QuickThrowGrenadeDataAsset;

private:
	UNeonProjectileComponent* GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const;
	UNeonBackpackComponent* GetNeonBackpackComponent(const FGameplayAbilityActorInfo* ActorInfo) const;
};