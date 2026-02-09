// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_PreFire.h"

#include "NeonWeaponGlobalGameSetting.h"
#include "NeonWeaponStateComponent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonLogSetting.h"

void UNeonGameplayAbility_ShootWeapon_PreFire::NativeOnAbilityFailedToActivate(
	const FGameplayTagContainer& FailedReason) const
{
	if (!bIsBarActive)
	{
		return;
	}
	
	Super::NativeOnAbilityFailedToActivate(FailedReason);

	
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		//开火GA激活状态不应当设置结束开火状态 等FireGA结束的时候触发检测就行
		if (ShootWeaponInstance -> GetFireGAIsActive())
		{
			return;
		}
	}

	if (WeaponStateComponent.IsValid())
	{
		WeaponStateComponent->SetIsFiring(false);
	}
	else
	{
		if (UNeonWeaponStateComponent* FindWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(GetAvatarActorFromActorInfo()))
		{
			FindWeaponStateComponent->SetIsFiring(false);
		}
	}
}

void UNeonGameplayAbility_ShootWeapon_PreFire::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	bIsLockFire = false;
	
	if (UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent())
	{
		int32 ContinueShootCount = FindWeaponStateComponent -> GetContinueShootCount();
		if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
		{
			//单发枪检测
			if (ShootWeaponDataAsset -> bIsSingleShootGun && ContinueShootCount >= ShootWeaponDataAsset -> SingleShootCanShootCount)
			{
				SingleShootForbiddenFirePressID = FindWeaponStateComponent -> GetFirePressID();
				bIsLockFire = true;
			}

			//单点多发枪检测
			if (ShootWeaponDataAsset -> bIsOnePressSingleShootGun && ShootWeaponDataAsset -> OnePressSingleShootCanShootCount > 1)
			{
				if (ContinueShootCount >= ShootWeaponDataAsset -> SingleShootCanShootCount)
				{
					SingleShootForbiddenFirePressID = FindWeaponStateComponent -> GetFirePressID();
					bIsLockFire = true;
				}
				else
				{
					OnePressShootLeftNum = ShootWeaponDataAsset -> OnePressSingleShootCanShootCount;
					FindWeaponStateComponent -> SetShouldForbiddentReleaseFireByContinueFire(false);
				}
			}
		}
	}
	
	if (bIsLockFire)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false,false);
		return;
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                                  const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                                  const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	UNeonWeaponStateComponent* FindWeaponStateComponent = WeaponStateComponent.Get();
	if (!IsValid(FindWeaponStateComponent))
	{
		FindWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(GetAvatarActorFromActorInfo());
	}

	if (!IsValid(FindWeaponStateComponent))
	{
		return false;
	}

	int32 FirePressID = FindWeaponStateComponent -> GetFirePressID();
	//单发枪检测
	if (bIsLockFire && FirePressID == SingleShootForbiddenFirePressID)
	{
		return false;
	}
	
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_ShootWeapon_PreFire::ApplyCost(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	//啥也不干
}

float UNeonGameplayAbility_ShootWeapon_PreFire::GetCurrentWeaponFireInterval()
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		return ShootWeaponDataAsset -> FireInterVal + 0.02f;
	}
	return 0.02f;
}

void UNeonGameplayAbility_ShootWeapon_PreFire::GetGunFireGameplayEventData(FGameplayEventData& NewEventData)
{

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent();
	if (!FindWeaponStateComponent)
	{
		return;
	}

	UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance();
	if (!ShootWeaponInstance)
	{
		return;
	}	

	const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!ShootWeaponDataAsset)
	{
		return;
	}

	if (ShootWeaponDataAsset->FireInterVal <= 0)
	{
		return;
	}

	int32 FireCount = 1;

	if (ShootWeaponDataAsset->bShootCompensation)
	{
		const int32 ContinueShoot = FindWeaponStateComponent->GetContinueShootCount();
		if (ContinueShoot >= 1)
		{
			const float LastRealFireTime = ShootWeaponInstance->GetLastFireRealTime();
			const float CurrentTime = World->GetRealTimeSeconds();

			FireCount = FMath::FloorToInt((CurrentTime - LastRealFireTime) / ShootWeaponDataAsset->FireInterVal);
			FireCount = FMath::Max(FireCount, 1);
			//最大先给个100吧 基本不可能有补过100的情况
			FireCount = FMath::Min(FireCount, 100);
		}
	}

	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_GunFire::MakeTargetDataHandle(FireCount);
	NewEventData.TargetData = TargetData;
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::GetFireIsNeedWaitADSDelay()
{
	if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo()))
	{
		return LyraCharacter -> GetRlx2AdsWaitFire();
	}
	return false;
}

void UNeonGameplayAbility_ShootWeapon_PreFire::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                                          const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                          bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	UNeonWeaponStateComponent* FindWeaponStateComponent = WeaponStateComponent.Get();
	if (!FindWeaponStateComponent)
	{
		FindWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(GetAvatarActorFromActorInfo());
	}

	if (FindWeaponStateComponent)
	{
		if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
		{
			if (ShootWeaponDataAsset -> bIsOnePressSingleShootGun)
			{
				FindWeaponStateComponent -> SetShouldForbiddentReleaseFireByContinueFire(true);
			}
		}
	}
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::DoesAbilitySatisfyTagRequirements(
	const UAbilitySystemComponent& AbilitySystemComponent, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	bool result = Super::DoesAbilitySatisfyTagRequirements(AbilitySystemComponent, SourceTags, TargetTags,
	                                                OptionalRelevantTags);
	
	if (!result)
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo()))
		{
			if (UNeonWeaponStateComponent* FindWeaponStateComponent = LyraCharacter -> GetWeaponStateComponent())
			{
				FString ImportantInfo;
				if(FindWeaponStateComponent -> PrintLyraCharacterASCGameplayTags(this,ImportantInfo,&ActivationRequiredTags,&ActivationBlockedTags))
				{
					NEON_UE_CLOG(LyraCharacter,LogNeonWeapon,Important, TEXT("Ability %s DoesAbilitySatisfyTagRequirements failed. ImportantInfo: %s"), *GetNameSafe(this), *ImportantInfo);
				}
			}
		}
	}
	
	return result;
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::GetIsStockpileGun()
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		return ShootWeaponDataAsset -> bIsStockpile;
	}
	return false;
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::GetIsFireGAIsActive()
{
	bool bResult = false;
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		bResult = ShootWeaponInstance -> GetFireGAIsActive();
	}
	return bResult;
}

bool UNeonGameplayAbility_ShootWeapon_PreFire::CheckShouldEndAbilityOrLoop()
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		if (!ShootWeaponDataAsset -> bIsOnePressSingleShootGun)
		{
			return true;
		}
	}
	
	if (OnePressShootLeftNum <= 0)
	{
		return true;
	}
	
	return false;
}

void UNeonGameplayAbility_ShootWeapon_PreFire::ReduceOnePressShootLeftNum()
{
	OnePressShootLeftNum--;
}
