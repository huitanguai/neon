// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_P_RapidHealing.h"

#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/Attributes/NeonBerserkerAttributeSet.h"


void UNeonGameplayAbility_P_RapidHealing::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (HasAuthority(&CurrentActivationInfo))
	{
		UAttributeSet* Attributes = NewObject<UAttributeSet>(GetOwningActorFromActorInfo(), UNeonBerserkerAttributeSet::StaticClass());
		ASC->AddSpawnedAttribute(Attributes);
	}

	ASC->GetGameplayAttributeValueChangeDelegate(ULyraHealthSet::GetDamageAttribute()).AddUObject(this, &UNeonGameplayAbility_P_RapidHealing::OnDamageAttributeChanged);
	ASC->GetGameplayAttributeValueChangeDelegate(UNeonBerserkerAttributeSet::GetFakeHealthAttribute()).AddUObject(this, &UNeonGameplayAbility_P_RapidHealing::OnFakeHealthAttributeChanged);

	// todo: 这里需要监听玩家造成的伤害，按照策划案需要将造成的伤害的10%把虚血转化为血量
}

void UNeonGameplayAbility_P_RapidHealing::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (const UAttributeSet* AttributeSet = ASC->GetSet<UNeonBerserkerAttributeSet>())
	{
		ASC->RemoveSpawnedAttribute(const_cast<UAttributeSet*>(AttributeSet));
	}
}

void UNeonGameplayAbility_P_RapidHealing::OnDamageAttributeChanged(const FOnAttributeChangeData& ChangeData)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (IsValid(RapidHealingClass) == false)
		return;

	if (UGameplayEffect* GameplayEffect = RapidHealingClass->GetDefaultObject<UGameplayEffect>())
	{
		FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
		FGameplayEffectSpec Spec(GameplayEffect, ContextHandle, 1.f);
		Spec.SetSetByCallerMagnitude(SetByCallerTag, FMath::Abs(ChangeData.NewValue * DamageConversionPercent));
		ASC->ApplyGameplayEffectSpecToSelf(Spec);
	}

	if (HasAuthority(&CurrentActivationInfo))
	{
		if (IsValid(AutoReductionFakeHealthClass) == false)
			return;

		if (UGameplayEffect* GameplayEffect = AutoReductionFakeHealthClass->GetDefaultObject<UGameplayEffect>())
		{
			FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
			FGameplayEffectSpec Spec(GameplayEffect, ContextHandle, 1.f);
			ReductionHandle = ASC->ApplyGameplayEffectSpecToSelf(Spec);
		}
	}
}

void UNeonGameplayAbility_P_RapidHealing::OnFakeHealthAttributeChanged(const FOnAttributeChangeData& ChangeData)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (HasAuthority(&CurrentActivationInfo))
	{
		if (ChangeData.NewValue <= 0.f)
		{
			if (ReductionHandle.IsValid())
			{
				ASC->RemoveActiveGameplayEffect(ReductionHandle);
				ReductionHandle.Invalidate();
			}
		}
	}
}
