// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_Transform.h"


FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_Transform::MakeTargetDataHandle(const FTransform& Transform)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;
	
	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_Transform* Data = new FNeonGameplayAbilityTargetData_Transform();
	Data->Transform = Transform;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_Transform::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << Transform;

	bOutSuccess = true;
	return true;
}
