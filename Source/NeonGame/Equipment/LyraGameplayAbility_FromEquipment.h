// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/NeonGameplayAbility.h"

#include "LyraGameplayAbility_FromEquipment.generated.h"

class ULyraEquipmentInstance;
class ULyraInventoryItemInstance;

/**
 * ULyraGameplayAbility_FromEquipment
 *
 * An ability granted by and associated with an equipment instance
 */
UCLASS()
class NEONGAME_API ULyraGameplayAbility_FromEquipment : public UNeonGameplayAbility
{
	GENERATED_BODY()

protected:
	UPROPERTY()
	bool bIsBarActive = false;
	
	//受BarActive的影响
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Cooldown")
	bool CanActiveByBarEffect = true;
	
public:
	UFUNCTION(BlueprintPure)
	bool IsBarActive() const;
	
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnBarActive")
	void K2_OnBarActive();

	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnBarDisActive")
	void K2_OnBarDisActive();
	
	void SetBarActive(bool bInActive);
	
	ULyraGameplayAbility_FromEquipment(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	UFUNCTION(BlueprintCallable, Category="Lyra|Ability")
	ULyraEquipmentInstance* GetAssociatedEquipment() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Ability")
	ULyraInventoryItemInstance* GetAssociatedItem() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

};
