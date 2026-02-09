// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_Dive.h"
#include "Animation/AnimMontage.h"


bool FNeonGameplayAbilityTargetData_Dive::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << bHasInput;
	Ar << RotationMode4GameplayTag;
	Ar << InputDirection;
	Ar << AngleDirection;
	Ar << Direction;
	Ar << AnimMontage;
	Ar << FindFloorTime;

	bOutSuccess = true;
	return true;
}

FString FNeonGameplayAbilityTargetData_Dive::ToString() const
{
	return FString::Printf(TEXT("bHasInput:%d, RotationMode4GameplayTag:%s, InputDirection:%d, AngleDirection:%d, Direction:%s, AnimMontage:%s, FindFloorTime:%f"),
		bHasInput, *RotationMode4GameplayTag.ToString(), (int)InputDirection, (int)AngleDirection, *Direction.ToString(),
		AnimMontage != nullptr ? *AnimMontage->GetName() : TEXT("None"), FindFloorTime
	);
}