// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_LookMouseOrStick.h"


FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_LookMouseOrStick::MakeTargetDataHandle(FVector InInputMove, EInputActionValueType InInputMoveType)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_LookMouseOrStick* Data = new FNeonGameplayAbilityTargetData_LookMouseOrStick();
	Data->InputMove = InInputMove;
	Data->InputMoveType = InInputMoveType;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_LookMouseOrStick::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << InputMove;

	bOutSuccess = true;
	return true;
}
