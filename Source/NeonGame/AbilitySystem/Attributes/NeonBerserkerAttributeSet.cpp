// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBerserkerAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UNeonBerserkerAttributeSet::UNeonBerserkerAttributeSet(): FakeHealth(0.f)
{
}

void UNeonBerserkerAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UNeonBerserkerAttributeSet, FakeHealth, COND_OwnerOnly, REPNOTIFY_OnChanged);
}

void UNeonBerserkerAttributeSet::OnRep_FakeHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNeonBerserkerAttributeSet, FakeHealth, OldValue);
}

void UNeonBerserkerAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetFakeHealthAttribute())
	{
		SetFakeHealth(FMath::Max(0.f, GetFakeHealth()));
	}
}
