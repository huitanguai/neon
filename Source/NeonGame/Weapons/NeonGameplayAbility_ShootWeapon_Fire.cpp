// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_Fire.h"

#include "NeonWeaponGlobalGameSetting.h"
#include "NeonWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

bool UNeonGameplayAbility_ShootWeapon_Fire::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                               const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                               const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance();
	if (!ShootWeaponInstance)
	{
		return false;
	}

	const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!ShootWeaponDataAsset)
	{
		return false;
	}

	float FireInterVal = ShootWeaponDataAsset->FireInterVal;
	if (ShootWeaponDataAsset->FireInterVal <= 0)
	{
		FireInterVal = 0.01f;
	}

	//CD检测
	int32 FireCount = 0;
	const float LastRealFireTime = ShootWeaponInstance->GetLastFireGameTime();
	const float CurrentTime = World->GetTimeSeconds();
	FireCount = FMath::FloorToInt((CurrentTime - LastRealFireTime) / FireInterVal);
	if (FireCount <= 0)
	{
		if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
		{
			OptionalRelevantTags->AddTag(GlobalSettings->FailedActiveFireGADueToCDTag);
		}
		
		return false;
	}
	
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_ShootWeapon_Fire::NativeOnAbilityFailedToActivate(
	const FGameplayTagContainer& FailedReason) const
{
	if (!bIsBarActive)
	{
		return;
	}
	
	Super::NativeOnAbilityFailedToActivate(FailedReason);

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	//判断是否是因为CD失败
	if (FailedReason.HasTag(GlobalSettings->FailedActiveFireGADueToCDTag))
	{
		return;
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

bool UNeonGameplayAbility_ShootWeapon_Fire::DoesAbilitySatisfyTagRequirements(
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

void UNeonGameplayAbility_ShootWeapon_Fire::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		if (UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent())
		{
			FindWeaponStateComponent -> CheckShouldSetFireFalseWhenFireGAEnd(ShootWeaponInstance);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

int32 UNeonGameplayAbility_ShootWeapon_Fire::GetFireCount(const FGameplayEventData& EventData)
{
	const FNeonGameplayAbilityTargetData_GunFire* GunFireData = static_cast<const FNeonGameplayAbilityTargetData_GunFire*>(EventData.TargetData.Get(0));
	if (GunFireData)
	{
		if (CVarWeaponFireLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Log, TEXT("Ability %s GetFireCount FireCount: %d"), *GetNameSafe(this), GunFireData->FireCount);
		}
		return GunFireData->FireCount;
	}
	return 1;
}
