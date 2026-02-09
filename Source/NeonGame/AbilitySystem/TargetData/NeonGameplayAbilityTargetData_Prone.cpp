// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_Prone.h"
#include "Animation/AnimMontage.h"


bool FNeonGameplayAbilityTargetData_Prone::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << bIsDive2Prone;
	Ar << DiveInputDirection;
	Ar << DiveAngleDirection;
	
	bOutSuccess = true;
	return true;
}
