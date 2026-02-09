// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilityTargetData_Preplace.h"


FGameplayAbilityTargetDataHandle FGameplayAbilityTargetData_Preplace::MakeTargetDataHandle(const FHitResult& HitResult, const FRotator& Rotation)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FGameplayAbilityTargetData_Preplace* Data = new FGameplayAbilityTargetData_Preplace();
	Data->HitResult = HitResult;
	Data->Rotation = Rotation;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FGameplayAbilityTargetData_Preplace::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Super::NetSerialize(Ar, Map, bOutSuccess);
	
	Ar << Rotation;

	bOutSuccess = true;
	return true;
}
