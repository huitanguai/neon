// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "UNeonGameplayAbility_DeviceMontage.generated.h"

class UNeonAbilityTask_PlayMontageAndWaitWithNotify;
/**
 * 
 */
UCLASS()
class NEONGAME_API UUNeonGameplayAbility_DeviceMontage : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	UNeonAbilityTask_PlayMontageAndWaitWithNotify* CreatePlayMontageAndWaitWithNotify_AS(
		UGameplayAbility* OwningAbility,FName TaskInstanceName,UAnimMontage* MontageToPlay,float Rate = 1.f,
		FName StartSection = NAME_None,bool bStopWhenAbilityEnds = true,float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.f,bool bAllowInterruptAfterBlendOut = false);
};
