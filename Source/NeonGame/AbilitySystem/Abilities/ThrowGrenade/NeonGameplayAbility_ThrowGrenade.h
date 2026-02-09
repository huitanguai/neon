#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h" // Required for FDataRegistryId
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Equipment/LyraGameplayAbility_FromEquipment.h"
#include "NeonGameplayAbility_ThrowGrenade.generated.h"

enum class ENeonWeaponMontageState : uint8;
class UNeonThrowGrenadeDataAsset;
class UAnimMontage;
class AActor;
class UNeonProjectileComponent;
class UNeonBackpackComponent;
class ALyraCharacter;
class UNeonAbilityTask_PlayMontageWaitForEvent;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
struct FNeonWeaponMontageInFilter;
class UNeonProjectileWeaponDataAsset;

/**
 * UNeonGameplayAbility_ThrowGrenade
 *
 * Gameplay ability for hold then throwing a grenade.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_ThrowGrenade : public ULyraGameplayAbility_FromEquipment
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_ThrowGrenade(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// Montage callbacks
	UFUNCTION()
	void OnPreThrowCompleted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnPreThrowInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnThrowMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData);

	// Input callbacks
	UFUNCTION()
	void OnInputReleasedCallback(float TimeHeld);

	UFUNCTION()
	void OnMaxHoldTimeReached();

	// Helper functions
	int32 GetCurEquipmentGrenadeID();
	void ReleaseAbility();

	UFUNCTION()
	FNeonWeaponMontageInFilter ConstructFilter(ENeonWeaponMontageState MontageState);

	UFUNCTION()
	UAnimMontage* GetMontageByMontageStateFromCHT(ENeonWeaponMontageState MontageState);

	const UNeonProjectileWeaponDataAsset* GetProjectileWeaponDataAsset() const;

public:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UNeonThrowGrenadeDataAsset> ThrowGrenadeDataAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	float MaxHoldTime = 2.f;

private:
	UNeonProjectileComponent* GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const;
	UNeonBackpackComponent* GetNeonBackpackComponent(const FGameplayAbilityActorInfo* ActorInfo) const;

	float CalculateDiveSpeed() const;

	// Task references - 保存 Task 引用以便管理生命周期
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputReleaseTask;
	
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> PreThrowTask;

	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> HoldTask;

	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> ThrowTask;

	FTimerHandle MaxHoldTimerHandle;

	bool bIsAiming = false;
};