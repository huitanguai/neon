// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilityTargetData_TransformAndTime.h"


FGameplayAbilityTargetDataHandle FGameplayAbilityTargetData_TransformAndTime::MakeTargetDataHandle(const FTransform& Transform, const float& Time)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;
	
	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FGameplayAbilityTargetData_TransformAndTime* Data = new FGameplayAbilityTargetData_TransformAndTime();
	Data->Transform = Transform;
	Data->Time = Time;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FGameplayAbilityTargetData_TransformAndTime::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << Transform;

	Ar << Time;

	bOutSuccess = true;
	return true;
}
