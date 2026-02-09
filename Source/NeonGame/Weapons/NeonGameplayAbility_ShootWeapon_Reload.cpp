// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_Reload.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "NeonWeaponStateComponent.h"
#include "Chooser.h"
#include "Animation/AnimInstance.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonGameplayAbility_ShootWeapon_Reload::ServerCallClientReloadOver_Implementation() const
{
	UNeonWeaponStateComponent* FindWeaponStateComponent = WeaponStateComponent.Get();
	if (!IsValid(FindWeaponStateComponent))
	{
		FindWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(GetAvatarActorFromActorInfo());
	}

	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return;
	
	const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!IsValid(WeaponDataAsset)) return;
	
	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return;

	if (IsValid(FindWeaponStateComponent))
	{
		if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
		{
			if (ULyraInventoryItemInstance* ItemInstance =  GetAssociatedItem())
			{
				int32 CurrentLeftBulletNum = ItemInstance -> GetStatTagStackCount(GlobalSettings ->MagazineAmmoTag);
				
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
				if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwnerCharacter->GetPlayerState()))
				{
					if(LyraPlayerState->IsShootWeaponUnlimitedBullet())
					{
						CurrentLeftBulletNum = WeaponInstance -> GetLeftBulletNum();
					}
				}
				//if (CvarShootWeaponUnlimitBullet.GetValueOnGameThread() > 0)
				//{
					//CurrentLeftBulletNum = WeaponInstance -> GetLeftBulletNum();
				//}
#endif
				
				FindWeaponStateComponent -> ServerReloadDone(CurrentLeftBulletNum,WeaponInstance -> GetSpareBulletNum(),WeaponInstance);
			}
		}
	}
}

float UNeonGameplayAbility_ShootWeapon_Reload::GetReloadTime_Implementation()
{
	if (const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		return WeaponDataAsset -> ReloadTime;
	}
	return 0.f;
}

UAnimMontage* UNeonGameplayAbility_ShootWeapon_Reload::GetReloadMontage_Implementation()
{
	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return nullptr;
	return WeaponInstance -> GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::Reload);
}

float UNeonGameplayAbility_ShootWeapon_Reload::GetReloadMagInTime_Implementation()
{
	if (const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		return WeaponDataAsset -> ReloadMagInTime;
	}
	return 0.f;
}

float UNeonGameplayAbility_ShootWeapon_Reload::GetReloadMontageRate_Implementation()
{
	if (const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		return WeaponDataAsset -> ReloadMontageRate;
	}
	return 0.f;
}

void UNeonGameplayAbility_ShootWeapon_Reload::ServerReloadBulletIntoMagazine_Implementation()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!IsValid(WeaponDataAsset)) return;

	ULyraInventoryItemInstance* ItemInstance =  GetAssociatedItem();
	if (!IsValid(ItemInstance)) return;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;

	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return;

	const int32 MagazineSize = WeaponInstance->GetMagazineSize();
	const int32 CurrentAmmoInMagazine = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag);

	if (CurrentAmmoInMagazine >= MagazineSize) // 弹匣已满
	{
		return;
	}

	const int32 AmmoNeeded = MagazineSize - CurrentAmmoInMagazine;
	const int32 SpareAmmoAvailable = WeaponInstance -> GetSpareBulletNum();
	const int32 AmmoToReload = FMath::Min(AmmoNeeded, SpareAmmoAvailable);

	if (AmmoToReload <= 0)
	{
		return;
	}

	// 更新弹匣内子弹数量
	ItemInstance->AddStatTagStack(GlobalSettings->MagazineAmmoTag, AmmoToReload);

#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwnerCharacter->GetPlayerState()))
	{
		if(LyraPlayerState->IsShootWeaponUnlimitedSpareBullet())
		{
			return;
		}
	}
	// if (CvarShootWeaponUnlimitSpareBullet.GetValueOnGameThread() > 0)
	// {
	// 	return;
	// }
#endif
	
	// 消耗备用弹药
	WeaponInstance->ConsumeSpareBulletNum(AmmoToReload);
}

void UNeonGameplayAbility_ShootWeapon_Reload::StopCharacterMovment_Implementation()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!IsValid(WeaponDataAsset)) return;

	UNeonCharacterMovementComponentBase* MovementComponent = Cast<UNeonCharacterMovementComponentBase>(OwnerCharacter -> GetCharacterMovement());
	if (!IsValid(MovementComponent)) return;

	MovementComponent -> LockMovement(true);

	NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Log,TEXT("ShootWeapon_Reload LockMovement true"));
	
	//加个timer兜底异常情况 --先不兜了 动画侧目前也会偶现停不住 所以先不兜底 只打个日志标记
	// if (UWorld* World = GetWorld())
	// {
	// 	if (LockMovementTimerHandle.IsValid())
	// 	{
	// 		World->GetTimerManager().ClearTimer(LockMovementTimerHandle);
	// 	}
	// 	
	// 	TWeakObjectPtr<UNeonCharacterMovementComponentBase> WeakMovementComponent = MovementComponent;
	// 	World->GetTimerManager().SetTimer(
	// 		LockMovementTimerHandle,
	// 		[WeakMovementComponent]()
	// 		{
	// 			if (WeakMovementComponent.IsValid())
	// 			{
	// 				WeakMovementComponent->LockMovement(false);
	// 			}
	// 		},
	// 		WeaponDataAsset -> ReloadTime + 0.1f,
	// 		false
	// 	);
	// }
}

void UNeonGameplayAbility_ShootWeapon_Reload::StartCharacterMovment_Implementation()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return;

	if (UNeonCharacterMovementComponentBase* MovementComponent = Cast<UNeonCharacterMovementComponentBase>(OwnerCharacter -> GetCharacterMovement()))
	{
		MovementComponent -> LockMovement(false);
		NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Log,TEXT("ShootWeapon_Reload LockMovement false"));
	}
}


bool UNeonGameplayAbility_ShootWeapon_Reload::CheckCanActivateAbility_Implementation(bool& bNoSpareAmmo,bool& bMagazineFull) const
{
	bNoSpareAmmo = false;
	bMagazineFull = false;
	
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return false;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!IsValid(WeaponDataAsset)) return false;

	ULyraInventoryItemInstance* ItemInstance =  GetAssociatedItem();
	if (!IsValid(ItemInstance)) return false;

	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return false;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(WeaponInstance);
	if (!IsValid(GlobalWeaponDataAsset)) return false;

	int32 LeftBulletNum = WeaponInstance -> GetLeftBulletNum();
	//检查剩余子弹数
	bool CheckLeftBulletNum = LeftBulletNum < WeaponInstance -> GetMagazineSize();
	
	//检查备弹数
	bool CheckSpareBulletNum = false;
	int32 SpareNum = WeaponInstance -> GetSpareBulletNum();
	if (LeftBulletNum > 0 && SpareNum <= 0)
	{
		CheckSpareBulletNum = false;
	}
	else
	{
		int32 SpareBoxItemID = 0;
		if (SpareNum <= 0)
		{
			SpareBoxItemID = WeaponInstance -> FilterSpareBulletBoxItemID();
			//ds端同时转换备弹数
			if (OwnerCharacter -> GetLocalRole() == ROLE_Authority)
			{
				WeaponInstance -> ChangeCurrentMagazineItemID();
			}
		}
		CheckSpareBulletNum = SpareNum > 0 || SpareBoxItemID > 0;
	}
	
	bNoSpareAmmo = !CheckSpareBulletNum;
	bMagazineFull = !CheckLeftBulletNum;
	
	return CheckLeftBulletNum && CheckSpareBulletNum;
}

void UNeonGameplayAbility_ShootWeapon_Reload::StopGunAllMontage_Implementation()
{
	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return;
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(WeaponInstance -> GetShowActor()))
	{
		ShowActor -> StopAllAnimation(0.1f);
	}
}

void UNeonGameplayAbility_ShootWeapon_Reload::StopReloadMontage_Implementation()
{
	if (!CurrentActorInfo) return;
	UAnimInstance* AnimInstance = CurrentActorInfo->GetAnimInstance();
	if (AnimInstance != nullptr)
	{
		AnimInstance -> Montage_Stop(0.1f, GetReloadMontage());
	}
}

void UNeonGameplayAbility_ShootWeapon_Reload::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                              const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                              const FGameplayEventData* TriggerEventData)
{
	UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent();
	if (IsValid(FindWeaponStateComponent))
	{
		FindWeaponStateComponent -> OnReloadStartAction(GetShootWeaponInstance());
	}
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_ShootWeapon_Reload::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	UNeonWeaponStateComponent* FindWeaponStateComponent = GetNeonWeaponStateComponent();
	if (IsValid(FindWeaponStateComponent))
	{
		FindWeaponStateComponent -> OnReloadEndAction(GetShootWeaponInstance());
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonGameplayAbility_ShootWeapon_Reload::DoesAbilitySatisfyTagRequirements(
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


void UNeonGameplayAbility_ShootWeapon_Reload::AIReloadBulletIntoMagazine_Implementation()
{
	if(!GetAvatarActorFromActorInfo())
	{
		return;
	}
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!IsValid(OwnerCharacter)) return;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = GetShootWeaponDataAssetInner();
	if (!IsValid(WeaponDataAsset)) return;

	ULyraInventoryItemInstance* ItemInstance =  GetAssociatedItem();
	if (!IsValid(ItemInstance)) return;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;

	UNeonShootWeaponInstance* WeaponInstance = GetShootWeaponInstance();
	if (!IsValid(WeaponInstance)) return;

	const int32 MagazineSize = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineSizeTag);
	const int32 CurrentAmmoInMagazine = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag);

	if (CurrentAmmoInMagazine >= MagazineSize) // 弹匣已满
	{
		return;
	}

	const int32 AmmoNeeded = MagazineSize - CurrentAmmoInMagazine;
	const int32 SpareAmmoAvailable = ItemInstance->GetStatTagStackCount(GlobalSettings->SpareAmmoTag);
	const int32 AmmoToReload = FMath::Min(AmmoNeeded, SpareAmmoAvailable);

	if (AmmoToReload <= 0)
	{
		return;
	}

	// 更新弹匣内子弹数量
	ItemInstance->AddStatTagStack(GlobalSettings->MagazineAmmoTag, AmmoToReload);
	ItemInstance->AddStatTagStack(GlobalSettings->SpareAmmoTag,-AmmoToReload);

#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwnerCharacter->GetPlayerState()))
	{
		if(LyraPlayerState->IsShootWeaponUnlimitedSpareBullet())
		{
			return;
		}
	}
	// if (CvarShootWeaponUnlimitSpareBullet.GetValueOnGameThread() > 0)
	// {
	// 	return;
	// }
#endif

	// 消耗备用弹药
	WeaponInstance->ConsumeSpareBulletNum(AmmoToReload);
}

void UNeonGameplayAbility_ShootWeapon_Reload::StopReloadSound_Implementation()
{
	//停角色身上的换弹音效
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!OwnerCharacter) return;
	USkeletalMeshComponent* CharacterSkeletalMeshComponent = OwnerCharacter->GetComponentByClass<USkeletalMeshComponent>();
	if (!CharacterSkeletalMeshComponent) return;

	//停枪上的换弹音效，防止bug
	USkeletalMeshComponent* ShowActorSkeletalMeshComponent = GetNeonShowWeaponSkeletalMeshComponent();
	if (!ShowActorSkeletalMeshComponent) return;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset) return;
	
	if (GlobalWeaponDataAsset && GlobalWeaponDataAsset->NeonBulletReloadStopSound)
	{
		bool ComponentCreated = false;
		if (UAkComponent* AkComponent =  UAkGameplayStatics::GetOrCreateAkComponent(CharacterSkeletalMeshComponent,ComponentCreated,NAME_None))
		{
			AkComponent -> PostAkEvent(GlobalWeaponDataAsset->NeonBulletReloadStopSound);
		}

		if (UAkComponent* AkComponent =  UAkGameplayStatics::GetOrCreateAkComponent(ShowActorSkeletalMeshComponent,ComponentCreated,NAME_None))
		{
			AkComponent -> PostAkEvent(GlobalWeaponDataAsset->NeonBulletReloadStopSound);
		}
	}
}
