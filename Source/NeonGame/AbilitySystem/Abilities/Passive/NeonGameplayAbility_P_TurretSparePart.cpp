// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_P_TurretSparePart.h"
#include "GameplayEffect.h"
#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "AbilitySystem/Attributes/NeonTurretAttributeSet.h"
#include "Engine/World.h"

void UNeonGameplayAbility_P_TurretSparePart::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (SparePartGEClass == nullptr)
		return;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (HasAuthority(&CurrentActivationInfo))
	{
		UAttributeSet* Attributes = NewObject<UAttributeSet>(GetOwningActorFromActorInfo(), UNeonTurretAttributeSet::StaticClass());
		ASC->AddSpawnedAttribute(Attributes);
	}
}

void UNeonGameplayAbility_P_TurretSparePart::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC == nullptr)
		return;

	if (const UAttributeSet* AttributeSet = ASC->GetSet<UNeonTurretAttributeSet>())
	{
		ASC->RemoveSpawnedAttribute(const_cast<UAttributeSet*>(AttributeSet));
	}
}
