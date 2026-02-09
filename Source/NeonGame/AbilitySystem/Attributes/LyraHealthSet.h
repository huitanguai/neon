// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystemComponent.h"
#include "LyraAttributeSet.h"
#include "NativeGameplayTags.h"
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "LyraHealthSet.generated.h"

class UObject;
struct FFrame;

extern TAutoConsoleVariable<int32> CvarnUnlimitEnergy;

NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_Damage);
NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_DamageImmunity);
NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_DamageSelfDestruct);
NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_FellOutOfWorld);
NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Lyra_Damage_Message);

struct FGameplayEffectModCallbackData;


/**
 * ULyraHealthSet
 *
 *	Class that defines attributes that are necessary for taking damage.
 *	Attribute examples include: health, shields, and resistances.
 */
UCLASS(BlueprintType)
class NEONGAME_API ULyraHealthSet : public ULyraAttributeSet
{
	GENERATED_BODY()

public:
	ULyraHealthSet();

	ATTRIBUTE_ACCESSORS(ULyraHealthSet, Health);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MaxHealth);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, Healing);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, Damage);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, EnergyCount);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MaxEnergyCount);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, Energy);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, EnergyMax);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MaxMoveSpeed);
#pragma region Downed
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, DownedHealth);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MaxDownedHealth);
#pragma endregion
#pragma region 御瘴值

	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MiasmaDefence);
	ATTRIBUTE_ACCESSORS(ULyraHealthSet, MaxMiasmaDefence);

#pragma endregion

	// Delegate when health changes due to damage/healing, some information may be missing on the client
	mutable FLyraAttributeEvent OnHealthChanged;

	// Delegate when max health changes
	mutable FLyraAttributeEvent OnMaxHealthChanged;

	// Delegate to broadcast when the health attribute reaches zero
	mutable FLyraAttributeEvent OnOutOfHealth;

	mutable FLyraAttributeEvent OnEnergyCountChanged;

	mutable FLyraAttributeEvent OnEnergyChanged;

	mutable FLyraAttributeEvent OnMaxMoveSpeedChanged;

#pragma region Downed
	mutable FLyraAttributeEvent OnDownedHealthChanged;
	mutable FLyraAttributeEvent OnMaxDownedHealthChanged;
	mutable FLyraAttributeEvent OnOutOfDownedHealth;
#pragma endregion

#pragma region 御瘴值

	mutable FLyraAttributeEvent OnMiasmaDefenceChanged;

	mutable FLyraAttributeEvent OnMaxMiasmaDefenceChanged;

	mutable FLyraAttributeEvent OnOutOfMiasmaDefence;

#pragma endregion

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_EnergyCount(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxEnergyCount(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_Energy(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_EnergyMax(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxMoveSpeed(const FGameplayAttributeData& OldValue);

#pragma region Downed
	UFUNCTION()
	void OnRep_DownedHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxDownedHealth(const FGameplayAttributeData& OldValue);
#pragma endregion

#pragma region 御瘴值

	UFUNCTION()
	void OnRep_MiasmaDefence(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxMiasmaDefence(const FGameplayAttributeData& OldValue);

#pragma endregion

	virtual bool PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;

	bool IsOwnerDowned() const;

private:
	// The current health attribute.  The health will be capped by the max health attribute.  Health is hidden from modifiers so only executions can modify it.
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Lyra|Health", Meta = (HideFromModifiers, AllowPrivateAccess = true))
	FGameplayAttributeData Health;

	// The current max health attribute.  Max health is an attribute since gameplay effects can modify it.
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxHealth;

	// Used to track when the health reaches 0.
	bool bOutOfHealth;

	// Store the health before any changes 
	float MaxHealthBeforeAttributeChange;
	float HealthBeforeAttributeChange;

	// -------------------------------------------------------------------
	//	Meta Attribute (please keep attributes that aren't 'stateful' below 
	// -------------------------------------------------------------------

	// Incoming healing. This is mapped directly to +Health
	UPROPERTY(BlueprintReadOnly, Category="Lyra|Health", Meta=(AllowPrivateAccess=true))
	FGameplayAttributeData Healing;

	// Incoming damage. This is mapped directly to -Health
	UPROPERTY(BlueprintReadOnly, Category="Lyra|Health", Meta=(HideFromModifiers, AllowPrivateAccess=true))
	FGameplayAttributeData Damage;

	//精力次数
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_EnergyCount, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData EnergyCount;

	//精力次数上限
	UPROPERTY(ReplicatedUsing = OnRep_MaxEnergyCount)
	FGameplayAttributeData MaxEnergyCount;

	// 保存改变前的精力次数
	float EnergyCountBeforeAttributeChange;

	//精力
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Energy, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Energy;

	//精力上限
	UPROPERTY(ReplicatedUsing = OnRep_EnergyMax)
	FGameplayAttributeData EnergyMax;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMoveSpeed, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxMoveSpeed;

	// 保存改变前的精力
	float EnergyBeforeAttributeChange;

#pragma region Downed
	// Downed health current & max
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_DownedHealth, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData DownedHealth;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxDownedHealth, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxDownedHealth;

	bool bOutOfDownedHealth;
	float MaxDownedHealthBeforeAttributeChange;
	float DownedHealthBeforeAttributeChange;
#pragma endregion

#pragma region 御瘴值
	// 御瘴值
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MiasmaDefence, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MiasmaDefence;

	// 御瘴值上限
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMiasmaDefence, Category = "Lyra|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxMiasmaDefence;

	// Used to track when the health reaches 0.
	bool bOutOfMiasmaDefence;
	// Store the health before any changes 
	float MaxMiasmaDefenceBeforeAttributeChange;
	float MiasmaDefenceBeforeAttributeChange;
#pragma endregion
};
