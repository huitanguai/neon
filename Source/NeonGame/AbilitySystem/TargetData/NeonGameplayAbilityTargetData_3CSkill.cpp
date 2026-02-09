// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbilityTargetData_3CSkill.h"
#include "Animation/AnimMontage.h"


bool FNeonGameplayAbilityTargetData_LevelTrap::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << LevelTrapInfo.Speed;
	Ar << LevelTrapInfo.isBreakSprint;
	Ar << LevelTrapInfo.DTId;
	LevelTrapInfo.Locomotion_Environment_Tags.NetSerialize(Ar, Map, bOutSuccess);
	LevelTrapInfo.CameraPostProcess_Tags.NetSerialize(Ar, Map, bOutSuccess);
	return true;
}

bool FNeonGameplayAbilityTargetData_Rope::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << this->RopeLocation;
	Ar << this->AnimMontage;
	return true;
}

bool FNeonGameplayAbilityTargetData_RopeStepEvent::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << this->RopeStepEvent;
	this->HitResult.NetSerialize(Ar, Map, bOutSuccess);
	return true;
}