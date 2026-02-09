// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_SegementFire.h"

#include "NeonShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"

bool UNeonGameplayAbility_ShootWeapon_SegementFire::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetShootWeaponDataAssetInner())
	{
		if (!ShootWeaponData -> bSegmentFire)
		{
			return false;
		}
	}
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_ShootWeapon_SegementFire::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                                    const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                                    const FGameplayEventData* TriggerEventData)
{
	if (UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent())
	{
		FindWeaponStateComponent -> SetShouldForbiddentReleaseFireByContinueFire(false);
	}
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		ShootWeaponInstance -> ResetSegementShootCount();
	}
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_ShootWeapon_SegementFire::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent())
	{
		FindWeaponStateComponent -> SetShouldForbiddentReleaseFireByContinueFire(true);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

float UNeonGameplayAbility_ShootWeapon_SegementFire::GetServerHoldTime_Implementation()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetShootWeaponDataAssetInner();
	float result = 0.f;
	if (ShootWeaponData)
	{
		result = ShootWeaponData -> SegmentFireCount * ShootWeaponData -> SegmentFireInnerInterval + 2.f; //多给2S
		return result;
	}
	return result;
}

void UNeonGameplayAbility_ShootWeapon_SegementFire::OnceSegementShootNotify_Implementation()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetShootWeaponDataAssetInner();
	if (!ShootWeaponData) return;
	
	UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance();
	if (ShootWeaponInstance && ShootWeaponInstance -> GetIsSegementFireLastShoot(ShootWeaponInstance -> GetSegementShootCount()))
	{
		ShootWeaponInstance -> SegementFireLastShoot();
		K2_EndAbility();
	}
}

int32 UNeonGameplayAbility_ShootWeapon_SegementFire::GetSegmentFireCount_Implementation()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetShootWeaponDataAssetInner();
	if (ShootWeaponData)
	{
		return ShootWeaponData -> SegmentFireCount;
	}
	return 0;
}

float UNeonGameplayAbility_ShootWeapon_SegementFire::GetSegmentFireInterval_Implementation()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetShootWeaponDataAssetInner();
	if (ShootWeaponData)
	{
		return ShootWeaponData -> SegmentFireInnerInterval;
	}
	return 0.f;
}

