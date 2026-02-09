// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilityTargetData_Interact.h"


FGameplayAbilityTargetDataHandle FGameplayAbilityTargetData_Interact::MakeTargetDataHandle(EInteractType InInteractType, int32 InConfigID, int64 InUID, int32 InInteractID)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FGameplayAbilityTargetData_Interact* Data = new FGameplayAbilityTargetData_Interact();
	Data->InteractType = InInteractType;
	Data->ConfigID = InConfigID;
	Data->InteractItemUID = InUID;
	Data->InteractID = InInteractID;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FGameplayAbilityTargetData_Interact::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << InteractType;
	Ar << ConfigID;
	Ar << InteractItemUID;
	Ar << InteractID;

	bOutSuccess = true;
	return true;
}
