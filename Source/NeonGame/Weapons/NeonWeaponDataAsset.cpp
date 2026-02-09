// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponDataAsset.h"

UNeonWeaponDataAsset::UNeonWeaponDataAsset()
{
	// Default Value
	DefaultAimingCameraTag = FGameplayTag::RequestGameplayTag(FName("Camera.Outdoor.Aiming.Default"));
	
	FCameraTagMapping DiveMapping;
	DiveMapping.State = ENeonCharacterState::Dive;
	DiveMapping.AimingCameraTag = FGameplayTag::RequestGameplayTag(FName("Camera.Outdoor.Aiming.Dive"));
	CameraTagMappings.Add(DiveMapping);

	FCameraTagMapping ProneMapping;
	ProneMapping.State = ENeonCharacterState::Prone;
	ProneMapping.AimingCameraTag = FGameplayTag::RequestGameplayTag(FName("Camera.Outdoor.Aiming.Prone"));
	CameraTagMappings.Add(ProneMapping);
}
