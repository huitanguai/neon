// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_TransformAndLocation.h"

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_TransformAndLocation::MakeTargetDataHandle(const FTransform& Transform, const FVector& Location)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;
	
	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_TransformAndLocation* Data = new FNeonGameplayAbilityTargetData_TransformAndLocation();
	Data->Transform = Transform;
	Data->TargetLocation = Location;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_TransformAndLocation::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << Transform;
	Ar << TargetLocation;

	bOutSuccess = true;
	return true;
}
