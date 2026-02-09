// Fill out your copyright notice in the Description page of Project Settings.


#include "UNeonGameplayAbility_DeviceMontage.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageAndWaitWithNotify.h"

UNeonAbilityTask_PlayMontageAndWaitWithNotify* UUNeonGameplayAbility_DeviceMontage::
CreatePlayMontageAndWaitWithNotify_AS(UGameplayAbility* OwningAbility, FName TaskInstanceName,
	UAnimMontage* MontageToPlay, float Rate, FName StartSection, bool bStopWhenAbilityEnds,
	float AnimRootMotionTranslationScale, float StartTimeSeconds, bool bAllowInterruptAfterBlendOut)
{
	UNeonAbilityTask_PlayMontageAndWaitWithNotify* NotifyTask = UNeonAbilityTask_PlayMontageAndWaitWithNotify::CreatePlayMontageAndWaitProxy(
				OwningAbility,TaskInstanceName,MontageToPlay,Rate,StartSection,bStopWhenAbilityEnds,
				AnimRootMotionTranslationScale,StartTimeSeconds,bAllowInterruptAfterBlendOut);
	
	if (NotifyTask)
	{
		//Notify->Activate();
		return NotifyTask;
	}

	return nullptr;
}
