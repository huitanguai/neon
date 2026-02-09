// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonTurretAttributeSet.h"

#include "Net/UnrealNetwork.h"

UNeonTurretAttributeSet::UNeonTurretAttributeSet() : SparePart(0.f)
{
	
}

void UNeonTurretAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UNeonTurretAttributeSet, SparePart, COND_OwnerOnly, REPNOTIFY_OnChanged);
}

void UNeonTurretAttributeSet::OnRep_SparePart(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNeonTurretAttributeSet, SparePart, OldValue);
}


