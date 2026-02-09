// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_UseItem.h"


FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_UseItem::MakeTargetDataHandle(int32 InItemID)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FNeonGameplayAbilityTargetData_UseItem* Data = new FNeonGameplayAbilityTargetData_UseItem();
	Data->ItemID = InItemID;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_UseItem::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << ItemID;

	bOutSuccess = true;
	return true;
}
