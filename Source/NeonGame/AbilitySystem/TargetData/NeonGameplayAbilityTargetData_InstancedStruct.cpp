// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_InstancedStruct.h"

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_InstancedStruct::MakeTargetDataHandle(const FInstancedStruct& InstancedStruct)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;
	
	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_InstancedStruct* Data = new FNeonGameplayAbilityTargetData_InstancedStruct();
	Data->InstancedStruct = InstancedStruct;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_InstancedStruct::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	return InstancedStruct.NetSerialize(Ar, Map, bOutSuccess);
}
