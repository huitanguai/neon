// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_ADS.h"

#include "AbilitySystemComponent.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Character/LyraCharacter.h"
#include "VisualLogger/VisualLogger.h"
#include "LyraLogChannels.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "TimerManager.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_ADS)


UNeonGameplayAbility_ADS::UNeonGameplayAbility_ADS(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UNeonGameplayAbility_ADS::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	bool bEnableADS = false;
	if (ULyraWeaponInstance* NeonWeaponInstance = GetAssociatedEquipment())
	{
		if (UNeonWeaponDataAsset*  WeaponDataAsset =NeonWeaponInstance->GetWeaponData())
		{
			bEnableADS = WeaponDataAsset->bEnableADS;
		}
	}
	
	if (!bEnableADS)
	{
		return false;
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_ADS::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (UNeonBlueprintFunctionLibrary::CheckIsPivotalRotationMode4GameplayTag(Cast<ANeonCharacterBase>(LyraCharacter)))
	{
		float BlockDuration = 0.3f;
		if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetAssociatedEquipment()))
		{
			BlockDuration = ShootWeaponInstance->GetPivotDelayFireTime();
		}
		LyraCharacter -> ResetAndStartRlx2AdsBlockFire(BlockDuration);
	}
	
	LyraCharacter->ChangeGunADSState(true);

#if ENABLE_VISUAL_LOG
	UE_VLOG(LyraCharacter, LogNeonBase, Log, TEXT("UNeonGameplayAbility_ADS::ActivateAbility, GFrameCounter:%lld -> bHold:%d"), GFrameCounter, LyraCharacter->GetNeonCharacterState().bHoldGun);
#endif
}

void UNeonGameplayAbility_ADS::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

    ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
    if (nullptr == LyraCharacter)
    {
        return;
    }

    LyraCharacter->ChangeGunADSState(false);
	if (IsLocallyControlled())
	{
		LyraCharacter->StartSprintLockAfterADSExit(BlockSprintTime);
	}
}

bool UNeonGameplayAbility_ADS::DoesAbilitySatisfyTagRequirements(const UAbilitySystemComponent& AbilitySystemComponent,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	bool result = Super::DoesAbilitySatisfyTagRequirements(AbilitySystemComponent, SourceTags, TargetTags,
													OptionalRelevantTags);
	if (!result)
	{
		if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
		{
			if (UNeonWeaponStateComponent* FindWeaponStateComponent = LyraCharacter -> GetWeaponStateComponent())
			{
				FString ImportantInfo;
				if(FindWeaponStateComponent -> PrintLyraCharacterASCGameplayTags(this,ImportantInfo,&ActivationRequiredTags,&ActivationBlockedTags))
				{
					NEON_UE_CLOG(LyraCharacter,LogNeonWeapon,Important,TEXT("Ability %s DoesAbilitySatisfyTagRequirements failed. ImportantInfo: %s"), *GetNameSafe(this), *ImportantInfo);
				}

			}
		}
	}
	return result;
}

ULyraWeaponInstance* UNeonGameplayAbility_ADS::GetAssociatedEquipment() const
{
	if(ALyraCharacter * LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		if (ULyraEquipmentManagerComponent* EquipmentManagerComp = LyraCharacter->GetEquipmentManagerComponent())
		{
			return Cast<ULyraWeaponInstance>(EquipmentManagerComp->GetMainHandActiveEquipmentInstance());
		}
	}

	return nullptr;
}