// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponGlobalGameSetting.h"

#include "GameplayTagContainer.h"
#include "Physics/LyraCollisionChannels.h"

UNeonWeaponGlobalGameSetting::UNeonWeaponGlobalGameSetting(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	,BulletCollisionChannel(Lyra_TraceChannel_Weapon)
	,ADSTag(FGameplayTag())
{
}
