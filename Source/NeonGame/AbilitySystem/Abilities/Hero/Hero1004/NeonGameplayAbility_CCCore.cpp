// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1004/NeonGameplayAbility_CCCore.h"

#include "Abilities/GameplayAbilityTargetTypes.h"

void UNeonGameplayAbility_CCCore::SendAimHitLocationToServer()
{
	FVector AimLocation;
	if (!GetPreviewAimLocation(AimLocation))
	{
		K2_CancelAbility();
		return; // 没命中，不发
	}

	FHitResult HitResult;
	HitResult.ImpactPoint = AimLocation;

	FGameplayAbilityTargetDataHandle TargetData;
	TargetData.Add(new FGameplayAbilityTargetData_SingleTargetHit(HitResult));

	SendClientTargetDataToServer(TargetData);
}

void UNeonGameplayAbility_CCCore::HandleServerTargetData(const FGameplayAbilityTargetDataHandle& InData, FGameplayTag ApplicationTag)
{
	if (InData.Num() > 0)
	{
		if (auto* SingleHitData = static_cast<const FGameplayAbilityTargetData_SingleTargetHit*>(InData.Get(0)))
		{
			FVector ServerAimLocation = SingleHitData->HitResult.ImpactPoint;
			ServerHandleAimHit(ServerAimLocation);
		}
	}
}
