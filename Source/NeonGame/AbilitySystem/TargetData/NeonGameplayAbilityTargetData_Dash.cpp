// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_Dash.h"
#include "Animation/AnimMontage.h"


FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_Dash::MakeTargetDataHandle(FVector Dir, UAnimMontage* Montage)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_Dash* Data = new FNeonGameplayAbilityTargetData_Dash();
	Data->Direction = Dir;
	Data->AnimMontage = Montage;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_Dash::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << Direction;
	Ar << AnimMontage;

	bOutSuccess = true;
	return true;
}
