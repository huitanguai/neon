// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon.h"
#include "UNeonGameplayAbility_ShootWeapon_AutoReload.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UUNeonGameplayAbility_ShootWeapon_AutoReload : public UNeonGameplayAbility_ShootWeapon
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent, Category="Neon|Ability")
	bool CheckShouldReload();
};
