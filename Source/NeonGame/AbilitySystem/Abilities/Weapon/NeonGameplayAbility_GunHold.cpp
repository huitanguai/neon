// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_GunHold.h"

#include "LyraLogChannels.h"
#include "TimerManager.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "VisualLogger/VisualLogger.h"
#include "Weapons/LyraWeaponInstance.h"
#include "Weapons/NeonGlobalWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"

void UNeonGameplayAbility_GunHold::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                   const FGameplayEventData* TriggerEventData)
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!Character) K2_EndAbility();
	
	UWorld* World =	GetWorld();
	if (!World) K2_EndAbility();

	if (!Character -> OnCharacterGunHoldStateChanged.IsAlreadyBound(this, &UNeonGameplayAbility_GunHold::OnCharacterGunHoldStateChanged))
	{
		Character -> OnCharacterGunHoldStateChanged.AddDynamic(this, &UNeonGameplayAbility_GunHold::OnCharacterGunHoldStateChanged);
	}
		
#if ENABLE_VISUAL_LOG
	UE_VLOG(Character, LogNeonBase, Log, TEXT("ChangeGunHoldState Pre AddHoldGun, GFrameCounter:%lld -> bHoldGun:%d"), GFrameCounter, Character ->GetNeonCharacterState().bHoldGun);
#endif
	Character -> GetNeonCharacterState().AddState(ENeonCharacterState::HoldGun);
	Character ->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk(), false);
#if ENABLE_VISUAL_LOG
	UE_VLOG(Character, LogNeonBase, Log, TEXT("ChangeGunHoldState, AddHoldGun GFrameCounter:%lld -> bHoldGun:%d"), GFrameCounter, Character ->GetNeonCharacterState().bHoldGun);
#endif
		
	Character -> SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());


	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);	
	
}

void UNeonGameplayAbility_GunHold::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World =	GetWorld())
	{
		if (GunHoldExitTimer.IsValid())
		{
			World -> GetTimerManager().ClearTimer(GunHoldExitTimer);
			GunHoldExitTimer.Invalidate();
		}
	}
	
	if (ALyraCharacter* Character = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo()))
	{
		Character -> GetNeonCharacterState().RemoveState(ENeonCharacterState::HoldGun);
#if ENABLE_VISUAL_LOG
		UE_VLOG(Character, LogNeonBase, Log, TEXT("ChangeGunHoldState, bForceExit RemoveState HoldGun, GFrameCounter:%lld -> bHoldGun:%d"), GFrameCounter, Character -> GetNeonCharacterState().bHoldGun);
#endif
		
		if (Character -> OnCharacterGunHoldStateChanged.IsAlreadyBound(this, &UNeonGameplayAbility_GunHold::OnCharacterGunHoldStateChanged))
		{
			Character -> OnCharacterGunHoldStateChanged.RemoveDynamic(this, &UNeonGameplayAbility_GunHold::OnCharacterGunHoldStateChanged);
		}
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_GunHold::OnCharacterGunHoldStateChanged(ALyraCharacter* Character, bool bHold,
                                                                  bool bForceExit)
{
	UWorld* World =	GetWorld();
	if (!World) return;
	
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!OwnerCharacter) return;
	if (OwnerCharacter != Character) return;

	if (!bHold)
	{
		if (bForceExit)
		{
			K2_EndAbility();
		}
		else
		{
			UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
			if (!GlobalWeaponDataAsset) return;

			float GunHoldExitDelayTime = GlobalWeaponDataAsset -> GunHoldExitDelayTime;
			if (ULyraEquipmentManagerComponent* CharacterEquipmentManagerComponent = OwnerCharacter -> GetEquipmentManagerComponent())
			{
				if (ULyraWeaponInstance* MainHandActiveEquipmentInstance =Cast<ULyraWeaponInstance>(CharacterEquipmentManagerComponent -> GetMainHandActiveEquipmentInstance()))
				{
					if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(MainHandActiveEquipmentInstance->GetWeaponData()))
					{
						GunHoldExitDelayTime = ShootWeaponDataAsset -> GunHoldExitDelayTime;
					}
				}
			}

			if (GunHoldExitTimer.IsValid())
			{
				World -> GetTimerManager().ClearTimer(GunHoldExitTimer);
			}

			TWeakObjectPtr WeakCharacter(Character);
			TWeakObjectPtr WeakThis(this);
			World->GetTimerManager().SetTimer(GunHoldExitTimer, FTimerDelegate::CreateWeakLambda(this, [WeakThis,WeakCharacter]()
			{
				if (WeakCharacter.IsValid())
				{
					WeakCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::HoldGun);
					if (WeakThis.IsValid())
					{
						WeakThis -> K2_EndAbility();
					}
				}
			}), GunHoldExitDelayTime, false);
		}
	}
	else
	{
		if (GunHoldExitTimer.IsValid())
		{
			World -> GetTimerManager().ClearTimer(GunHoldExitTimer);
			GunHoldExitTimer.Invalidate();
		}
	}
}
