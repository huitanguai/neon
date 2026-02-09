// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_Input.h"


FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_Input::MakeTargetDataHandle(FVector InInputMove, EInputActionValueType InInputMoveType, bool InStop)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_Input* Data = new FNeonGameplayAbilityTargetData_Input();
	Data->InputMove = InInputMove;
	Data->InputMoveType = InInputMoveType;
	Data->bStop = InStop;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_Input::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << InputMove;

	bOutSuccess = true;
	return true;
}
