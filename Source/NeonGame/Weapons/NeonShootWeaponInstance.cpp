// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponInstance.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "ContentStreaming.h"
#include "DrawDebugHelpers.h"
#include "NativeGameplayTags.h"
#include "NeonBulletManager.h"
#include "NeonEquipmentShowActor.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonShootWeaponBallisticLogic.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "AI/Character/NeonAICharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/NeonAnimInstance.h"
#include "Audio/NeonMusicSubsystem.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystemComponent.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonDataReportSubsystem.h"
#include "Chooser.h"
#include "AI/Component/NeonAIWeaponStateComponent.h"
#include "Algo/RandomShuffle.h"
#include "Components/CapsuleComponent.h"
#include "DTAccess/DTAccessSystem.h"
#include "Engine/OverlapResult.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Equipment/Projectile/Data/ProjectileDefinition.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment_Damage.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment_Explosion.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Item/NeonWeaponAdditionalData.h"
#include "Item/NeonBackpackComponent.h"
#include "Tools/NeonLogSetting.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_NeonShootWeapon_PumpReload_Failed, "NeonShootWeapon.PumpReloadFailed.Message");
UE_DEFINE_GAMEPLAY_TAG(TAG_NeonShootWeapon_PumpReload_Successed, "NeonShootWeapon.PumpReloadSuccessed.Message");

void UNeonShootWeaponInstance::OnEquipped()
{
	Super::OnEquipped();
	BallisticLogic = GetWeaponLogicObjectByClass<UNeonShootWeaponBallisticLogic>();
	
	FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();

	// 记录起始时间
	if (UWorld* World = GetWorld())
	{
		EquipStartTime = World->GetTimeSeconds();
	}
}

void UNeonShootWeaponInstance::OnUnequipped()
{
	ClearMontageWhenStopFire();
	Super::OnUnequipped();

	// 1. 计算持续时长
	if (UWorld* World = GetWorld())
	{
		float Duration = World->GetTimeSeconds() - EquipStartTime;

		// 2. 获取数据报告并更新
		// 建议使用指针版本以防在 Unequip 时 PlayerState 或 Subsystem 已经失效
		if (FNeonWeaponDetailReport* Report = GetDetailReport())
		{
			// 假设你的结构体里有这个成员变量：EquipDurationSeconds
			Report->EquipDurationSeconds += Duration;
			NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("Weapon %s used for %.2f seconds. Total: %.2f"), 
				*Report->WeaponId, Duration, Report->EquipDurationSeconds);
		}
	}
}

void UNeonShootWeaponInstance::OnInstigatorSet()
{
	Super::OnInstigatorSet();
	ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (ItemInstance)
	{
		if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
		{
			//刷新主端弹夹子弹数
			SetLeftBulletNum(ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag));
		}
	}
	if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
	{
		WeaponStateComponent->OnWeaponInstigatorSet.Broadcast(this);
	}

	//子弹盒事件监听
	if (ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn()))
	{
		if (OwnerCharacter->GetLocalRole() == ROLE_Authority)
		{
			if (const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>())
			{
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
				ItemCountChangeEventHandle = MessageSubsystem.RegisterListener(
					ItemGlobalGameSetting->Inventory_Message_ItemChanged, this, &ThisClass::OnItemCountChange);
			}
		}
	}

	//初始化范围伤害GID
	InitProjectileDefinition();
}

void UNeonShootWeaponInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedMagazineSize, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedLeftBulletNum, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentMagazineItemID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedCurrentMagazineItemIDSpareBulletNum, SharedParams);
}

bool UNeonShootWeaponInstance::UpdateReplicatedCurrentMagazineItemIDSpareBulletNum(int32 MagazineItemID)
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return false;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!IsValid(WeaponDataAsset)) return false;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return false;

	int32 BulletBoxTotalCount = IMC->GetTotalItemCountByConfigID(MagazineItemID);
	if (BulletBoxTotalCount <= 0) return false;

	ULyraInventoryItemInstance* ItemInstance = IMC->FindFirstItemStackByConfigID(MagazineItemID);
	if (!ItemInstance) return false;

	int32 MaxStackCount = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ItemInstance->GetItemID());

	int32 StackCount = ItemInstance-> GetDuraitity();
	if (StackCount <= 0)
	{
		IMC->ConsumeItemsByConfigID(MagazineItemID, 1, EInventoryChangeReason::WeaponReload);

		if (BulletBoxTotalCount == 1)
		{
			return false;
		}

		BulletBoxTotalCount--;
		ItemInstance->SetDuraitity(MaxStackCount);
		StackCount = MaxStackCount;
	}

	float ratio = -1;
	if (const FNeonWeaponAdditionalData* AdditionalData = GetWeaponAdditionalData())
	{
		ratio = AdditionalData->BulletBoxConversionRatio.FindRef(MagazineItemID);
	}
	ratio = (ratio > 0) ? ratio : 1;

	int32 TotalStackCount = StackCount + (BulletBoxTotalCount - 1) * MaxStackCount;
	int32 AmmoFromAllBox = FMath::CeilToInt(TotalStackCount * ratio);
	SetReplicatedCurrentMagazineItemIDSpareBulletNum(AmmoFromAllBox);
	OnRep_ReplicatedSpareBulletNum();
	return true;
}

void UNeonShootWeaponInstance::SetReplicatedCurrentMagazineItemIDSpareBulletNum(int32 NewSpareBulletNum)
{
	ReplicatedCurrentMagazineItemIDSpareBulletNum = NewSpareBulletNum;
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonShootWeaponInstance, ReplicatedCurrentMagazineItemIDSpareBulletNum, this);
}

bool UNeonShootWeaponInstance::ConsumeSpareBulletNum(int32 ConsumeNum)
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return false;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!IsValid(WeaponDataAsset)) return false;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return false;

	if (GetCurrentMagazineItemID() <= 0) return false;
	if (ReplicatedCurrentMagazineItemIDSpareBulletNum <= 0) return false;

	if (ReplicatedCurrentMagazineItemIDSpareBulletNum < ConsumeNum) return false;

	SetReplicatedCurrentMagazineItemIDSpareBulletNum(ReplicatedCurrentMagazineItemIDSpareBulletNum - ConsumeNum);
	UpdateCurrentMagazineItemCountAndCapcity();

	return true;
}

void UNeonShootWeaponInstance::CreateBulletWhizzSound_Implementation(const FVector& BulletLocation, const FVector& BulletDir,float Distance)
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return ;
	}
	UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld());
	if (!GlobalWeaponSubsystem) return;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = GlobalWeaponSubsystem->GetNeonGlobalWeaponData();
	if (!GlobalWeaponDataAsset) return;
	if (Distance > GlobalWeaponDataAsset->NeonBulletWhizzSoundMaxDistance)
	{
		return ;
	}
	if (GlobalWeaponDataAsset->NeonBulletWhizzSound)
	{
		UAkGameplayStatics::PostEventAtLocation(GlobalWeaponDataAsset->NeonBulletWhizzSound,BulletLocation,BulletDir.GetSafeNormal().ToOrientationRotator(),this);
	}
}

void UNeonShootWeaponInstance::UpdateCurrentMagazineItemCountAndCapcity()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
    if (!IsValid(OwnerCharacter)) return;

    ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
    if (!IsValid(IMC)) return;

    const UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
    if (!IsValid(WeaponDataAsset)) return;

    const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
    if (!IsValid(GlobalSettings)) return;

	if (GetCurrentMagazineItemID() <= 0) return;
    if (ReplicatedCurrentMagazineItemIDSpareBulletNum <= 0)
    {
        // 没有剩余子弹，清空所有相关道具
		IMC->ConsumeItemsByConfigID(GetCurrentMagazineItemID(), IMC->GetTotalItemCountByConfigID(GetCurrentMagazineItemID()),
		                            EInventoryChangeReason::WeaponReload);
        return;
    }

    // 获取转换比例
	float ratio = -1;
	if (const FNeonWeaponAdditionalData* AdditionalData = GetWeaponAdditionalData())
	{
		ratio = AdditionalData->BulletBoxConversionRatio.FindRef(GetCurrentMagazineItemID());
	}
    ratio = (ratio > 0) ? ratio : 1;

    // 获取单个道具的最大堆叠数
	ULyraInventoryItemInstance* FirstItem = IMC->FindFirstItemStackByConfigID(GetCurrentMagazineItemID());
    if (!FirstItem) return;

    int32 MaxStackCount =UNeonBlueprintFunctionLibrary::GetItemMaxDurability(FirstItem->GetItemID());
    if (MaxStackCount <= 0) return;

    // 根据剩余总子弹量，反向计算需要的道具数量和最后一个道具的堆叠数
    float RawStackNeeded = ReplicatedCurrentMagazineItemIDSpareBulletNum / ratio;
    int32 TotalStackNeeded = FMath::CeilToInt(RawStackNeeded);

    // 计算需要多少个完整道具
    int32 FullItemsNeeded = FMath::DivideAndRoundUp(TotalStackNeeded, MaxStackCount);

    // 计算第一个道具需要的堆叠数
    int32 LastItemStack = TotalStackNeeded % MaxStackCount;
    if (LastItemStack == 0 && TotalStackNeeded > 0)
    {
        LastItemStack = MaxStackCount;
    }

    // 获取当前实际拥有的道具数量
	int32 CurrentItemCount = IMC->GetTotalItemCountByConfigID(GetCurrentMagazineItemID());

    // 调整道具数量
    if (CurrentItemCount > FullItemsNeeded)
    {
        // 移除多余的道具
		IMC->ConsumeItemsByConfigID(GetCurrentMagazineItemID(), CurrentItemCount - FullItemsNeeded,
		                            EInventoryChangeReason::WeaponReload);
    }
    else if (CurrentItemCount < FullItemsNeeded)
    {
        // 理论上不应该出现这种情况，因为子弹只会减少不会增加
    	NEON_UE_LOG(GetPawn(),LogNeonWeapon, Error, TEXT("UpdateCurrentMagazineItemCountAndCapcity: CurrentItemCount < FullItemsNeeded"));
        return;
    }

    // 更新第一个道具的堆叠数
	ULyraInventoryItemInstance* LastItem = IMC->FindFirstItemStackByConfigID(GetCurrentMagazineItemID());
    if (LastItem)
    {
        int32 CurrentStack = LastItem->GetDuraitity();
        if (CurrentStack != LastItemStack)
        {
        	LastItem->SetDuraitity(LastItemStack);
        }
    }
}

void UNeonShootWeaponInstance::ClearMagazineBulletNumWhenChangeMagazineItemID()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return;

	ULyraInventoryItemInstance* ItemInstance =  Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (!ItemInstance) return;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	// 更新弹匣内子弹数量
	ItemInstance->RemoveStatTagStack(GlobalSettings->MagazineAmmoTag,
	                                 ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag));
	SetLeftBulletNum(0);
	WeaponStateComponent->NotifyClientClearMagazineFromChangeMagazineItemID(this);
}

bool UNeonShootWeaponInstance::ChangeCurrentMagazineItemID(int32 ItemID,bool bIsSpawn)
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return false;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;

	UNeonBackpackComponent* BackpackComp = OwnerCharacter->GetBackpackComponent();
	if (!IsValid(BackpackComp)) return false;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!IsValid(WeaponDataAsset)) return false;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return false;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!IsValid(GlobalWeaponDataAsset)) return false;

	int32 RealItemID = -1;
	int32 CurrentLeftBulletNum = GetLeftBulletNum();
	if (ItemID > 0)
	{
		RealItemID = ItemID;
	}
	else
	{
		//换弹筛选,必须同级别盒子子弹先用完
		if (CurrentLeftBulletNum > 0)
		{
			return false;
		}
	    RealItemID = FilterSpareBulletBoxItemID();
	}

	if (RealItemID <= 0 || RealItemID == GetCurrentMagazineItemID()) return false;

	if (UpdateReplicatedCurrentMagazineItemIDSpareBulletNum(RealItemID))
	{
		//如果是手动指定替换 那么要还回枪里的子弹
		if (RealItemID == ItemID)
		{
			if (CurrentLeftBulletNum > 0 && GetCurrentMagazineItemID() > 0)
			{
				// 将当前枪里的子弹转换回子弹盒
				float ratio = -1;
				if (const FNeonWeaponAdditionalData* AdditionalData = GetWeaponAdditionalData())
				{
					ratio = AdditionalData->BulletBoxConversionRatio.FindRef(GetCurrentMagazineItemID());
				}
				ratio = (ratio > 0) ? ratio : 1;

				// 计算需要多少堆叠数
				int32 TotalStackNeeded = FMath::CeilToInt(CurrentLeftBulletNum / ratio);

				// 获取现有道具数量
				int32 ExistingItemCount = IMC->GetTotalItemCountByConfigID(GetCurrentMagazineItemID());

				bool bAddNewInstance = false;

				// 获取单个道具的最大堆叠数
				int32 MaxStackCount = 0;
				int32 CurrentTopStackCount = 0;
				ULyraInventoryItemInstance* ExistingItem = nullptr;

				if (ExistingItemCount > 0)
				{
					// 获取现有道具的最上层实例
					ExistingItem = IMC->FindFirstItemStackByConfigID(GetCurrentMagazineItemID());
					if (ExistingItem)
					{
						MaxStackCount = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ExistingItem->GetItemID());
						CurrentTopStackCount = ExistingItem->GetDuraitity();
					}
				}
				else
				{

					EItemSourceType CorrSourceType = BackpackComp->GetCorrItemSourceType(GetCurrentMagazineItemID(),
						EItemSourceType::Type_Bag);
					// 如果没有现有道具，创建一个来获取最大堆叠数
					ExistingItem = IMC->AddItemByConfigID(GetCurrentMagazineItemID(), 1,
					                                      EInventoryChangeReason::PlayerSwitchBulletLevel,
					                                      CorrSourceType);
					if (ExistingItem)
					{
						MaxStackCount = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ExistingItem->GetItemID());
						CurrentTopStackCount = 0;
						ExistingItemCount = 1;
						bAddNewInstance = true;
					}
				}

				if (!ExistingItem) return false;

				int32 LastItemStack = 0;
				if (MaxStackCount > 0)
				{
					//计算填满第一个道具后还需要多少堆叠数
					int32 AddFullOriLeftNeeded = TotalStackNeeded - (MaxStackCount - CurrentTopStackCount);
					if (AddFullOriLeftNeeded <= 0)
					{
						LastItemStack = MaxStackCount + AddFullOriLeftNeeded;
						if (ExistingItem->GetMaxOwnedCount() < 1)
						{
							if (bAddNewInstance)
							{
								IMC->ConsumeItemsByConfigID(GetCurrentMagazineItemID(), 1,
								                            EInventoryChangeReason::PlayerSwitchBulletLevel);
							}
							return false;
						}
					}
					else
					{
						int32 NeededItemCount = FMath::DivideAndRoundUp(AddFullOriLeftNeeded, MaxStackCount);
						int32 AllNeededItemCount = NeededItemCount + ExistingItemCount;
						if (AllNeededItemCount > ExistingItem->GetMaxOwnedCount())
						{
							if (bAddNewInstance)
							{
								IMC->ConsumeItemsByConfigID(GetCurrentMagazineItemID(), 1,
								                            EInventoryChangeReason::PlayerSwitchBulletLevel);
							}
							return false;
						}
						EItemSourceType CorrSourceType = BackpackComp->GetCorrItemSourceType(GetCurrentMagazineItemID(),
							EItemSourceType::Type_Bag);
						IMC->AddItemByConfigID(GetCurrentMagazineItemID(), NeededItemCount,
												EInventoryChangeReason::PlayerSwitchBulletLevel,
												CorrSourceType);

						LastItemStack = AddFullOriLeftNeeded % MaxStackCount;
						if (LastItemStack == 0 && TotalStackNeeded > 0)
						{
							LastItemStack = MaxStackCount;
						}
					}

					int32 CurrentStack = ExistingItem->GetDuraitity();
					if (CurrentStack != LastItemStack)
					{
						ExistingItem->SetDuraitity(LastItemStack);
					}
				}
			}
			if (bIsSpawn)
			{
				ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());
				if (!ItemInstance) return false;
				int32 LeftBullet = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag);
				SetLeftBulletNum(LeftBullet);
				UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
				if (!WeaponStateComponent) return false;
				WeaponStateComponent->NotifyClientMagazine(this, LeftBullet);
			}
			else
			{
					//清空余弹
					ClearMagazineBulletNumWhenChangeMagazineItemID();
			}
		}

		SetCurrentMagazineItemID(RealItemID);
		return true;
	}

	return false;
}

int32 UNeonShootWeaponInstance::FilterSpareBulletBoxItemID()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return 0;

	ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return 0;

	const UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!IsValid(WeaponDataAsset)) return 0;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return 0;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!IsValid(GlobalWeaponDataAsset)) return 0;

	TArray<int32> BulletLevelPriority = GlobalWeaponDataAsset->GetBulletLevelPriorityByType(
		WeaponDataAsset->WeaponBulletType);
	for (int32 BulletLevelID : BulletLevelPriority)
	{
		if (IMC->GetTotalItemCountByConfigID(BulletLevelID) > 0)
		{
			if (IMC->GetTotalItemCountByConfigID(BulletLevelID) > 1)
			{
				return BulletLevelID;
				break;
			}
			else
			{
				ULyraInventoryItemInstance* LastItem = IMC->FindFirstItemStackByConfigID(BulletLevelID);
				int32 StackCount = LastItem->GetDuraitity();
				if (StackCount <= 0)
				{
					continue;
				}

				return BulletLevelID;
			}
		}
	}

	return 0;
}

void UNeonShootWeaponInstance::BeginDestroy()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShellEjectTimerHandle);
	}
	Super::BeginDestroy();
}

void UNeonShootWeaponInstance::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// AttenuationKickback(DeltaSeconds);
	// TickKickbackWeight(DeltaSeconds);

	AttenuationHeatValue(DeltaSeconds);
	TickLoopFireWeight(DeltaSeconds);
	TickKickBackAnimation(DeltaSeconds);
	TickGunFireMontagePosition(DeltaSeconds);
	TickFireEndBreath(DeltaSeconds);
	TickShootDirState(DeltaSeconds);
	ClearMontageWhenStopFireDetect(DeltaSeconds);
}

void UNeonShootWeaponInstance::InitProjectileDefinition_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (ShootWeaponDataAsset -> DamageMultiGID == NAME_None) return;
	
	FDataRegistryId DefaultProjectileDataID = FDataRegistryId(FName("GrenadeType"), ShootWeaponDataAsset -> DamageMultiGID);
	const FProjectileData* GrenadeData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(DefaultProjectileDataID);
	if (GrenadeData)
	{
		if (GrenadeData->GrenadeDefinitionClass)
		{
			ProjectileDefinitionClass = GrenadeData->GrenadeDefinitionClass;
		}
	}
}

void UNeonShootWeaponInstance::OnItemCountChange(FGameplayTag Channel, const FLyraInventoryChangeMessage& Message)
{
	if (Message.ItemID == GetCurrentMagazineItemID() && Message.CurChangeReason != EInventoryChangeReason::WeaponReload
		&& Message.CurChangeReason != EInventoryChangeReason::PlayerSwitchBulletLevel)
	{
		UpdateReplicatedCurrentMagazineItemIDSpareBulletNum(GetCurrentMagazineItemID());
	}
}

void UNeonShootWeaponInstance::OnRep_ReplicatedSpareBulletNum()
{
	if (!GetIsEquipped()) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
		{
			WeaponSubsystem->OnEquipWeaponSpareBulletNumChange.Broadcast(Owner, this);
		}
	}
}

void UNeonShootWeaponInstance::ServerUpdateRelicatedItemInstanceData()
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	if (Owner->GetLocalRole() != ROLE_Authority) return;
	ULyraInventoryItemInstance* ItemInstance =  Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (!ItemInstance) return;
	ULyraInventoryManagerComponent* IMC = Owner->GetInventoryManagerComponent();
	if (!IMC) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	int32 currentMagazineSize = 0;
	if (const FNeonWeaponAdditionalData* AdditionalData = GetWeaponAdditionalData())
	{
		currentMagazineSize = AdditionalData->MagazineSize;
	}

	int32 currentLeftBulletNum = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag);

	ReplicatedLeftBulletNum = currentLeftBulletNum;
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonShootWeaponInstance, ReplicatedLeftBulletNum, this);
	if (currentMagazineSize != ReplicatedMagazineSize)
	{
		ReplicatedMagazineSize = currentMagazineSize;
		MARK_PROPERTY_DIRTY_FROM_NAME(UNeonShootWeaponInstance, ReplicatedMagazineSize, this);
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("Gun Magazine Size Update: Current[%d]"), ReplicatedMagazineSize);
	}
	Owner->ForceNetUpdate();
}

void UNeonShootWeaponInstance::OnStartFire()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	CurrentFireMontageSectionName = ShootWeaponDataAsset->FireStartMontageSectionName;
	bIsStartFire = true;
	bEndFireIsContinueShoot = false;
	SingleShootKickbackAddTimer = 0;
}

void UNeonShootWeaponInstance::OnStopFire()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	CurrentFireMontageSectionName = ShootWeaponDataAsset->FireEndMontageSectionName;
	bIsFireMontageClear = false;
	bIsStartFire = false;
	DesiredKickBackMontageWeight = 0;
	SingleShootKickbackAddTimer = 0;
	if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
	{
		bEndFireIsContinueShoot = WeaponStateComponent->GetIsContinueShootState(true);
	}

	if (bEndFireIsContinueShoot)
	{
		if (ShootWeaponDataAsset->NeonBulletContinueShootStopSound)
		{
			PostWeaponSoundEvent(ShootWeaponDataAsset->NeonBulletContinueShootStopSound);
		}
	}

	float RandomValue = FMath::RandRange(0.0f, 1.0f);
	if (RandomValue <= ShootWeaponDataAsset->FireEndBreathHappenRate)
	{
		bIsShouldTriggerFireEndBreath = true;
	}
}

void UNeonShootWeaponInstance::OnShoot()
{
	//changed for turret
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetPawn());
	if (!OwnerCharacter) return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	//热力值叠加
	AddHeatValue(ShootWeaponDataAsset);

	//纯DS不走这些表现效果
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(OwnerCharacter))
	{
		return;
	}

	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;
	if (WeaponStateComponent->GetIsContinueShootState())
	{
		CurrentFireMontageSectionName = ShootWeaponDataAsset->FireContinueMontageSectionName;
	}
	PlayFireEffect();
	TriggerKickbackAnimation();
	TriggerSwayMontage();
}

void UNeonShootWeaponInstance::DestroyEquipmentActors()
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(ItemCountChangeEventHandle);

	Super::DestroyEquipmentActors();
}

TSubclassOf<UProjectileDefinition> UNeonShootWeaponInstance::GetProjectileDefinitionClass()
{
	return ProjectileDefinitionClass;
}

UNeonWeaponStateComponent* UNeonShootWeaponInstance::GetWeaponStateComponent()
{
	if (!NeonWeaponStateComponent.IsValid())
	{
		NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(GetPawn());
	}

	return NeonWeaponStateComponent.Get();
}

void UNeonShootWeaponInstance::OnceShootNotify()
{
	if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
	{
		WeaponStateComponent->OnceShootNotify();
	}
}

void UNeonShootWeaponInstance::ServerOnceShootNotify()
{
	if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
	{
		if (ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn()))
		{
			if (OwnerCharacter->GetRemoteRole() == ROLE_AutonomousProxy)
			{
				WeaponStateComponent->OnceShootNotify();
			}
		}
	}
}

UFXSystemComponent* UNeonShootWeaponInstance::CreateBulletEffect_Implementation(const FVector& BulletLocation,
                                                                                const FVector& BulletDir, float RemainEffectTime,
                                                                                const UNeonShootWeaponDataAsset* ShootWeaponData,
                                                                                float HitDistance) const
{
	UWorld* World = GetWorld();
	if (World == nullptr || ShootWeaponData == nullptr)
	{
		return nullptr;
	}
	//changed for turret
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return nullptr;

	if (HitDistance > 0 && HitDistance < ShootWeaponData->BulletTailFxMinDistance)
	{
		return nullptr;
	}

	TObjectPtr<UFXSystemAsset> BulletTailFx;
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(Owner))
	{
		BulletTailFx = ShootWeaponData->BulletTailFx_3P;
	}
	if (!BulletTailFx)
	{
		BulletTailFx = ShootWeaponData->BulletTailFx;
	}

	if (BulletTailFx)
	{
		UFXSystemComponent* FXSC = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
			World, BulletTailFx, BulletLocation, FRotator::ZeroRotator, FVector::OneVector, false);
		if (ensure(FXSC))
		{
			FXSC->SetUsingAbsoluteLocation(true);
			FXSC->SetUsingAbsoluteRotation(true);
			FXSC->SetUsingAbsoluteScale(true);
			FXSC->SetRelativeLocation_Direct(BulletLocation);
			FXSC->SetRelativeRotation_Direct(UKismetMathLibrary::MakeRotFromX(BulletDir));
			FXSC->SetRelativeScale3D_Direct(FVector::OneVector);

			if (!FXSC->IsRegistered())
			{
				FXSC->RegisterComponentWithWorld(World);
			}

			FXSC->ActivateSystem(true);

			// 通知纹理流管理器，将特效系统组件作为动态组件进行管理
			IStreamingManager::Get().NotifyPrimitiveUpdated(FXSC);
			return FXSC;
		}
	}
	return nullptr;
}

void UNeonShootWeaponInstance::AddHeatValue_Implementation(UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	if (!ShootWeaponDataAsset) return;
	float resultValue = CurrentHeatValue;
	resultValue += ShootWeaponDataAsset->FireAddHeatValue;
	resultValue = FMath::Clamp(resultValue, 0.0f, ShootWeaponDataAsset->FireHeatMax);
	SetCurrentHeatValue(resultValue);
	AttenuationHeatValueTimer = ShootWeaponDataAsset->FireHeatValueStartAttenuationTime;
}

void UNeonShootWeaponInstance::UpdateHeatValueChangeEvent_Implementation()
{
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;
	if (LastHeatValue != CurrentHeatValue)
	{
		WeaponStateComponent->OnWeaponHeatValueChange.Broadcast(this);
		LastHeatValue = CurrentHeatValue;
	}
}

void UNeonShootWeaponInstance::SetCurrentHeatValue_Implementation(float NewHeatValue)
{
	CurrentHeatValue = NewHeatValue;
	UpdateHeatValueChangeEvent();
}

float UNeonShootWeaponInstance::GetFireMontageRate()
{
	InitFireMontageRate();
	return CurrentFireMontagePlayRate;
}                                     

float UNeonShootWeaponInstance::GetBulletRaidus()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	return ShootWeaponData->BulletRadius;
}

bool UNeonShootWeaponInstance::GetIsCanDamageMulti()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}
	return ShootWeaponData->bCanDamageMulti;
}

float UNeonShootWeaponInstance::GetDamage()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	float CurDamage = ShootWeaponData->Damage;
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (GetPawn())
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(GetPawn()->GetPlayerState()))
		{
			CurDamage = CurDamage * LyraPlayerState->GetShootWeaponDamageRate();
		}
	}
#endif
	return CurDamage;
}

float UNeonShootWeaponInstance::GetPivotDelayFireTime()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return 0.f;
	
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return 0.f;

	FTransform RootTransform = Mesh->GetBoneTransform("pelvis");

	if (!GetWeaponStateComponent())
	{
		return 0.f;
	}
	FVector LookAtDirection =  GetWeaponStateComponent()->GetLookAtLocation() -RootTransform.GetLocation();
	LookAtDirection = FRotator(0.f, 35.f, 0.f).RotateVector(LookAtDirection);
	// 1. 获取点积结果
	float Dot = FVector::DotProduct(RootTransform.GetRotation().GetRightVector().GetSafeNormal(), LookAtDirection.GetSafeNormal2D());

	// 2. 限制范围并求反余弦 (Acos 只能处理 -1 到 1 之间的值)
	// 使用 Clamp 是为了防止由于浮点数精度误差导致 Dot 稍微超过 1.0 从而引起报错
	float AngleRad = FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f));

	float CurPivotFireDelay = FMath::GetMappedRangeValueClamped(
	FVector2D(0.f, PI), 
	FVector2D(ShootWeaponData->PivotFireDelayMin, ShootWeaponData->PivotFireDelayMax), 
	AngleRad);

// // #if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
// // 	if (CVarVMM_DebugLookAt.GetValueOnAnyThread())
// // 	{
// 		if (GEngine)
// 		{
// 			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, FString::Printf(TEXT("Angle Degrees: %.2f"), CurPivotFireDelay));
// 		}
// 		// 画出两个方向的箭头进行对比
// 		// 红色箭头：角色当前 Root 的正前方
// 		FVector RootLoc = RootTransform.GetLocation();
// 		// 取 2D 平面方向，忽略高度差对开火延迟的影响
// 		FVector LookAtDirection2D = LookAtDirection.GetSafeNormal2D();
// 		FVector RootForward2D = RootTransform.GetRotation().GetRightVector().GetSafeNormal2D();
// 		DrawDebugDirectionalArrow(GetWorld(), RootLoc, RootLoc + RootForward2D * 150.f, 40.f, FColor::Red, false, -1.f, 0, 3.f);
//     
// 		// 绿色箭头：指向目标的期望方向
// 		DrawDebugDirectionalArrow(GetWorld(), RootLoc, RootLoc + LookAtDirection2D * 150.f, 40.f, FColor::Green, false, -1.f, 0, 3.f);
// // 	}
// // #endif
	return CurPivotFireDelay;
	
}

float UNeonShootWeaponInstance::GetMultiDamageRadius()
{
	float result = 0.f;
	if (ProjectileDefinitionClass)
	{
		if(const UProjectileDefinition* Definition = GetDefault<UProjectileDefinition>(ProjectileDefinitionClass))
		{
			if (const UProjectileFragment_Damage* DamageFragment =Cast<UProjectileFragment_Damage>(Definition -> FindFragmentByClass(UProjectileFragment_Damage::StaticClass())))
			{
				return DamageFragment -> ExplosionParams.ImpulseRadius;
			}
		}
	}
	return result;
}

FNeonCommonDamageConfig UNeonShootWeaponInstance::GetCommonDamageConfig()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return FNeonCommonDamageConfig();
	}
	return ShootWeaponData->CommonDamageConfig;
}

const FNeonWeaponAdditionalData* UNeonShootWeaponInstance::GetWeaponAdditionalData() const
{
	ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (!ItemInstance) return nullptr;
	if (UDTAccessSystem* DTAccessSystem = UDTAccessSystem::Get())
	{
		if (const FNeonWeaponAdditionalData* AdditionalData = DTAccessSystem->FindRow<FNeonWeaponAdditionalData>(
			TEXT("WeaponAdditionalData"),
			FName(FString::FromInt(ItemInstance->GetItemID()))))
		{
			return AdditionalData;
		}
		else
		{
			NEON_UE_LOG(GetPawn(),LogNeonWeapon, Error, TEXT("Not Find WeaponAdditionalData: %d, WeaponName: %s"),
			       ItemInstance -> GetItemID(), *GetName());
		}
	}
	return nullptr;
}

float UNeonShootWeaponInstance::GetDelayTraceScale()
{
	return 1.f;
}

void UNeonShootWeaponInstance::InitFireMontageRate_Implementation()	
{
	if (CurrentFireMontagePlayRate > 0.f)
	{
		return;
	}
	
	CurrentFireMontagePlayRate = 1.f;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;

	UAnimMontage* Montage = GetFireOnceShootMontage();
	
	if (!AnimInstance || !Montage || ShootWeaponDataAsset -> FireInterVal <= 0.f)
	{
		return;
	}
	
	// 获取Start Section的时间点
	int32 StartSectionIndex = Montage->GetSectionIndex(ShootWeaponDataAsset -> FireStartMontageSectionName);
	if (StartSectionIndex == INDEX_NONE) return;
	float StartSectionTime = Montage->GetSectionLength(StartSectionIndex);
	if (StartSectionTime < 0.f) return;

	// 速率 = 动画区间时长 / 开火间隔
	float AnimRate = StartSectionTime / ShootWeaponDataAsset -> FireInterVal;
	CurrentFireMontagePlayRate = AnimRate > KINDA_SMALL_NUMBER ? AnimRate : 1.f;
}

void UNeonShootWeaponInstance::OperatePressGun(const float& DeltaYaw, const float& DeltaPitch)
{
	if (BallisticLogic.IsValid())
	{
		BallisticLogic->OperatePressGun(DeltaYaw, DeltaPitch);
	}
}

void UNeonShootWeaponInstance::InitSetCurrentMagazineItemID()
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	
	if (ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator()))
	{
		int32 CacheID = ItemInstance -> GetStatTagStackCount(GlobalSettings -> MagazineCurrentAmmoBoxIDTag);
		if (CacheID > 0)
		{
			ChangeCurrentMagazineItemID(CacheID, true);
			NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("InitSetCurrentMagazineItemID: %d LeftBulletNum %d SpareBulletNum %d"), CacheID,GetLeftBulletNum(),GetSpareBulletNum());
			return;
		}
	}
	
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!IsValid(GlobalWeaponDataAsset))
	{
		return;
	}
	const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (ShootWeaponDataAsset)
	{
		TArray<int32> BulletLevelPriority = GlobalWeaponDataAsset->GetBulletLevelPriorityByType(
			ShootWeaponDataAsset->WeaponBulletType);
		if (BulletLevelPriority.IsValidIndex(0))
		{
			ChangeCurrentMagazineItemID(BulletLevelPriority[0], true);
			NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("InitSetCurrentMagazineItemID: %d LeftBulletNum %d SpareBulletNum %d"), BulletLevelPriority[0],GetLeftBulletNum(),GetSpareBulletNum());
		}
	}
}

UFXSystemComponent* UNeonShootWeaponInstance::CreateJumpBulletEffect_Implementation(FVector Position,FRotator Rotator,
	const UNeonShootWeaponDataAsset* ShootWeaponData) const
{
	UWorld* World = GetWorld();
	if (World == nullptr || ShootWeaponData == nullptr)
	{
		return nullptr;
	}
	

	if (ShootWeaponData->JumpBulletTraceLineFx)
	{
		UFXSystemComponent* FXSC = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
			World, ShootWeaponData->JumpBulletTraceLineFx, Position,
			FRotator::ZeroRotator, FVector::OneVector, false);
		if (ensure(FXSC))
		{
			FXSC->SetUsingAbsoluteLocation(true);
			FXSC->SetUsingAbsoluteRotation(true);
			FXSC->SetUsingAbsoluteScale(true);
			FXSC->SetRelativeLocation_Direct(Position);
			FXSC->SetRelativeRotation_Direct(Rotator);
			FXSC->SetRelativeScale3D_Direct(FVector::OneVector);

			if (!FXSC->IsRegistered())
			{
				FXSC->RegisterComponentWithWorld(World);
			}

			FXSC->ActivateSystem(true);

			// 通知纹理流管理器，将特效系统组件作为动态组件进行管理
			IStreamingManager::Get().NotifyPrimitiveUpdated(FXSC);
			
			return FXSC;
		}
	}


	return nullptr;
}

void UNeonShootWeaponInstance::ConfigureDelayTraceColor(UFXSystemComponent* FXComponent,
                                                        const UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
}

void UNeonShootWeaponInstance::MoveRecoil(FVector RecoilDir)
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	
	if(ShootWeaponData->bIsMoveRecoil)
	{

		UCapsuleComponent* CapsuleComp = Owner->GetCapsuleComponent();
		if (CapsuleComp)
		{
			CapsuleComp->BodyInstance.bLockXRotation = true;
			CapsuleComp->BodyInstance.bLockYRotation = true;
			CapsuleComp->SetSimulatePhysics(true);

			CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			FVector Impulse = ShootWeaponData->MoveRecoilForce * RecoilDir;
			Impulse += FVector(0,0,ShootWeaponData->MoveRecoilAdjustUpperForce);
			CapsuleComp->AddImpulse(Impulse, NAME_None, true);
		}
		// 1. 开启物理模拟

		// 3. 一秒后关闭物理模拟
		FTimerHandle TimerHandle;
		GetWorld()->GetTimerManager().SetTimer(TimerHandle, [CapsuleComp]()
		{
			CapsuleComp->SetSimulatePhysics(false);
			CapsuleComp->BodyInstance.bLockXRotation = false;
			CapsuleComp->BodyInstance.bLockYRotation = false;
		}, ShootWeaponData->OnceSimulationTime, false);
	}
}

void UNeonShootWeaponInstance::PlayDelayTraceTailEffect_Implementation(const FVector& Location,
                                                                       const FRotator& Rotation,
                                                                       const FVector& EndLocation,
                                                                       const UNeonShootWeaponDataAsset*
                                                                       ShootWeaponDataAsset)
{
	UWorld* World = GetWorld();
	if (World == nullptr || ShootWeaponDataAsset == nullptr) return;

	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return;

	TObjectPtr<UFXSystemAsset> BulletTailFx;
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(Owner))
	{
		BulletTailFx = ShootWeaponDataAsset->BulletTailFx_3P;
	}

	//保底逻辑，没有3p特效就用1p的特效
	if (!BulletTailFx)
	{
		BulletTailFx = ShootWeaponDataAsset->BulletTailFx;
	}

	ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShowActor) return;

	USkeletalMeshComponent* ShowMesh = ShowActor->GetShowSkeletalMesh();
	if (!ShowMesh) return;


	if (IsValid(BulletTailFx))
	{
		TWeakObjectPtr<UFXSystemComponent> DelayTraceTailFXSC = ShootWeaponDataAsset->bDelayTraceIsAttachToMuzzle
			                                                        ? UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(
				                                                        BulletTailFx, ShowMesh,
				                                                        ShootWeaponDataAsset->FireSocketName,
				                                                        ShootWeaponDataAsset->
				                                                        DelayTraceLaserTailFXLifeTime)
			                                                        : UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
				                                                        this,
				                                                        BulletTailFx, Location, Rotation,
				                                                        ShootWeaponDataAsset->
				                                                        DelayTraceLaserTailFXLifeTime);

		if (!DelayTraceTailFXSC.IsValid())
		{
			return;
		}

		if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(DelayTraceTailFXSC.Get()))
		{
			Niagara->SetVariableVec3(ShootWeaponDataAsset->DelayTraceLaserTailFXEndParamName,
			                         EndLocation);
			ConfigureDelayTraceColor(Niagara, ShootWeaponDataAsset);
			Niagara->SetVariableFloat(ShootWeaponDataAsset->DelayTraceLaserTailFXWidthParamName,
			                          GetDelayTraceScale());
		}
	}
}

void UNeonShootWeaponInstance::PlayAddtionalHitEffect_Implementation(const FVector& Location,
                                                                     const FRotator& Rotation,
                                                                     const UNeonShootWeaponDataAsset*
                                                                     ShootWeaponDataAsset, bool bIsSplit)
{
	UFXSystemAsset* HitFX = bIsSplit
		                        ? ShootWeaponDataAsset->SplitAdditionalHitFX
		                        : ShootWeaponDataAsset->AdditionalHitFX;
	float LiftTime = bIsSplit
		                 ? ShootWeaponDataAsset->SplitAdditionalHitFXLifeTime
		                 : ShootWeaponDataAsset->AdditionalHitFXLifeTime;
	if (!ShootWeaponDataAsset || !IsValid(HitFX))
	{
		return;
	}

	UFXSystemComponent* AddtionalHitFXSC = UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
		this,
		HitFX,
		Location,
		Rotation,
		LiftTime
	);

	ConfigureDelayTraceColor(AddtionalHitFXSC, ShootWeaponDataAsset);
}

UFXSystemComponent* UNeonShootWeaponInstance::ChangeBulletEffectToJumpBulletEffect_Implementation(
	UFXSystemComponent* ParticleSystem
	, const UNeonShootWeaponDataAsset* ShootWeaponData) const
{
		UWorld* World = GetWorld();
    	if (World == nullptr || ShootWeaponData == nullptr)
    	{
    		return nullptr;
    	}

	if (!ParticleSystem) return nullptr;

	//没改成新的是因为这里一个是componentlocation，一个是relativelocation，怕改出问题。
	if (ShootWeaponData->JumpBulletTraceLineFx)
	{
		UFXSystemComponent* FXSC = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
			World, ShootWeaponData->JumpBulletTraceLineFx, ParticleSystem->GetComponentLocation(),
			FRotator::ZeroRotator, FVector::OneVector, false);
		if (ensure(FXSC))
		{
			FXSC->SetUsingAbsoluteLocation(true);
			FXSC->SetUsingAbsoluteRotation(true);
			FXSC->SetUsingAbsoluteScale(true);
			FXSC->SetRelativeLocation_Direct(ParticleSystem->GetRelativeLocation());
			FXSC->SetRelativeRotation_Direct(ParticleSystem->GetRelativeRotation());
			FXSC->SetRelativeScale3D_Direct(FVector::OneVector);

			if (!FXSC->IsRegistered())
			{
				FXSC->RegisterComponentWithWorld(World);
			}

			FXSC->ActivateSystem(true);

			// 通知纹理流管理器，将特效系统组件作为动态组件进行管理
			IStreamingManager::Get().NotifyPrimitiveUpdated(FXSC);

			//销毁原来的特效
			UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(ParticleSystem);

			return FXSC;
		}
	}


    	return nullptr;
}

TArray<TWeakObjectPtr<const AActor>> UNeonShootWeaponInstance::GetShootWeaponIgnoreActors(
	class ALyraCharacter* Character,bool IgnoreSelf)
{
	TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore;
	if (Character)
	{
		ActorsToIgnore.Append(Character->GetGunShootIgnoreActors());
		if (IgnoreSelf)
		{
			ActorsToIgnore.AddUnique(Character);
			TArray<AActor*> childrenActor;
			Character->GetAttachedActors(childrenActor);
			ActorsToIgnore.Append(childrenActor);
		}
	}

	return ActorsToIgnore;
}

int32 UNeonShootWeaponInstance::GetSpareBulletNum_Implementation()
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (GetPawn())
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(GetPawn()->GetPlayerState()))
		{
			if (LyraPlayerState->IsShootWeaponUnlimitedSpareBullet())
			{
				return 999;
			}
		}
	}
	// if (CvarShootWeaponUnlimitSpareBullet.GetValueOnGameThread() > 0)
	// {
	// 	return 999;
	// }
#endif

	return ReplicatedCurrentMagazineItemIDSpareBulletNum;
}

void UNeonShootWeaponInstance::SetCurrentMagazineItemID(int32 ItemID)
{
	CurrentMagazineItemID = ItemID;

	//save to iteminstance
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (!ItemInstance) return;
	int32 CurrentStackCount = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineCurrentAmmoBoxIDTag);
	if (CurrentStackCount != CurrentMagazineItemID)
	{
		if (CurrentStackCount > CurrentMagazineItemID)
		{
			ItemInstance->RemoveStatTagStack(GlobalSettings->MagazineCurrentAmmoBoxIDTag, CurrentStackCount - CurrentMagazineItemID);
		}
		else
		{
			ItemInstance->AddStatTagStack(GlobalSettings->MagazineCurrentAmmoBoxIDTag, CurrentMagazineItemID - CurrentStackCount);
		}
	}
	
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonShootWeaponInstance, CurrentMagazineItemID, this);
}

int32 UNeonShootWeaponInstance::GetCurrentMagazineItemID()
{
	return CurrentMagazineItemID;

}

int32 UNeonShootWeaponInstance::GetMagazineSize() const
{
	// const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	// if (!GlobalSettings) return 0;
	// ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());
	// if (!ItemInstance) return 0;
	// return ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineSizeTag);
	return ReplicatedMagazineSize;
}

void UNeonShootWeaponInstance::InitPerspective(ANeonEquipmentShowActor* ShootWeaponActor, const ANeonCharacterBase* Owner)
{
	if (bInitPerspective) return;
	const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
	if (!Settings) return;
	if (!Owner) return;
	if (!ShootWeaponActor) return;

	bInitPerspective = true;

	if (Owner && Owner->IsLocallyControlled())
	{
		if (!Settings->FirstPersonEvent.IsNull())
		{
			UAkGameplayStatics::PostEvent(
				Settings->FirstPersonEvent.LoadSynchronous(),
				ShootWeaponActor,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
	else
	{
		if (!Settings->SecondPersonEvent.IsNull())
		{
			UAkGameplayStatics::PostEvent(
				Settings->SecondPersonEvent.LoadSynchronous(),
				ShootWeaponActor,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
}

int32 UNeonShootWeaponInstance::PostWeaponSoundEvent(UAkAudioEvent* SoundEvent)
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return AK_INVALID_PLAYING_ID;
	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor) return AK_INVALID_PLAYING_ID;
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return AK_INVALID_PLAYING_ID;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return AK_INVALID_PLAYING_ID;

	InitPerspective(ShootWeaponActor, Owner);
	return UAkGameplayStatics::PostEvent(SoundEvent, ShootWeaponActor, 0, FOnAkPostEventCallback());
}

void UNeonShootWeaponInstance::PlayCameraShake(UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
                                               UNeonWeaponStateComponent* WeaponStateComponent, ALyraCharacter* Owner)
{
	if (!Owner || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		return;
	}

	ALyraPlayerController* PC = Owner->GetLyraPlayerController();
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}

	const bool bIsAiming = GetIsAiming();

	// 停止上一次播放的连发Shake
	if (LastMultiRecoilShake)
	{
		PC->PlayerCameraManager->StopCameraShake(LastMultiRecoilShake);
	}

	if (WeaponStateComponent->GetIsContinueShootState())
	{
		// 连发射击状态
		TArray<TSubclassOf<UCameraShakeBase>>& MultiRecoilShakes = bIsAiming
			                                                           ? ShootWeaponDataAsset->
			                                                           NeonMultiRecoilAimingCameraShakes
			                                                           : ShootWeaponDataAsset->
			                                                           NeonMultiRecoilCameraShakes;

		if (MultiRecoilShakes.Num() > 0)
		{
			int32 RandomIndex = FMath::RandRange(0, MultiRecoilShakes.Num() - 1);
			TSubclassOf<UCameraShakeBase> SelectedShake = MultiRecoilShakes[RandomIndex];

			float ScaleMultiplier = bIsAiming
				                        ? ShootWeaponDataAsset->MultiRecoilAimingScale
				                        : ShootWeaponDataAsset->MultiRecoilScale;

			LastMultiRecoilShake = PC->PlayerCameraManager->StartCameraShake(SelectedShake, ScaleMultiplier);
		}
	}
	else
	{
		// 单发射击状态
		TSubclassOf<UCameraShakeBase> SingleRecoilShake = bIsAiming
			                                                  ? ShootWeaponDataAsset->NeonSingleRecoilAimingCameraShake
			                                                  : ShootWeaponDataAsset->NeonSingleRecoilCameraShake;

		if (SingleRecoilShake)
		{
			PC->PlayerCameraManager->StartCameraShake(SingleRecoilShake);
		}
	}
}

void UNeonShootWeaponInstance::PlayFireEffectInner()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	UWorld* World = GetWorld();
	if (!World) return;
	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor) return;
	USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	//动画
	PlayFireMontage();

	//枪口特效
	if (IsValid(ShootWeaponDataAsset->NeonFireMuzzleFlashFX))
	{
		UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(ShootWeaponDataAsset->NeonFireMuzzleFlashFX, WeaponMesh,
		                                                        ShootWeaponDataAsset->FireSocketName,
		                                                        ShootWeaponDataAsset->NeonFireMuzzleFlashFXLifeTime);
	}

	//子弹散热烟雾特效  特殊枪应该才需要，普通的就跟枪口挂一起
	if (IsValid(ShootWeaponDataAsset->NeonFireSmokeFX))
	{
		UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(ShootWeaponDataAsset->NeonFireSmokeFX, WeaponMesh,
		                                                        ShootWeaponDataAsset->FireSmokeSocketName,
		                                                        ShootWeaponDataAsset->NeonFireSmokeFXLifeTime);
	}


	//弹壳特效
	if (ShellEjectTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(ShellEjectTimerHandle);
	}

	if (IsValid(ShellEjectNiagara) && ShellEjectNiagara->IsActive())
	{
		bShellEjectTrigger = !bShellEjectTrigger;
		ShellEjectNiagara->SetVariableBool(ShootWeaponDataAsset->NeonBulletShellEjectFXNiagaraTriggerSocketName,
		                                   bShellEjectTrigger);
	}
	else
	{
		TWeakObjectPtr<UFXSystemComponent> ShellEjectFXSC = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
			ShootWeaponDataAsset->NeonBulletShellEjectFX, WeaponMesh, ShootWeaponDataAsset->ShellEjectSocketName,
			FVector::ZeroVector, FRotator(0, 90, 0), EAttachLocation::KeepRelativeOffset, false);
		if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(ShellEjectFXSC))
		{
			ShellEjectNiagara = Niagara;
			Niagara->SetVariableStaticMesh(ShootWeaponDataAsset->NeonBulletShellEjectFXNiagaraMeshSocketName,
			                               ShootWeaponDataAsset->NeonBulletShellMesh);
			Niagara->SetVariableBool(ShootWeaponDataAsset->NeonBulletShellEjectFXNiagaraTriggerSocketName, true);
		}
	}

	// 创建定时器回收特效
	if (IsValid(ShellEjectNiagara))
	{
		TWeakObjectPtr<UNiagaraComponent> ShellEjectNiagaraWeak = TWeakObjectPtr(ShellEjectNiagara.Get());
		World->GetTimerManager().SetTimer(
			ShellEjectTimerHandle,
			[ShellEjectNiagaraWeak,this]()
			{
				if (ShellEjectNiagaraWeak.IsValid() && IsValid(this))
				{
					UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(ShellEjectNiagaraWeak.Get());
					ShellEjectNiagara = nullptr;
				}
			},
			ShootWeaponDataAsset->NeonBulletShellEjectFXLifeTime,
			false
		);
	}
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!IsValid(Owner))
	{
		return;
	}
	
	//音效
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (IsValid(GlobalWeaponDataAsset))
	{
		//枪声消音处理
		if (Owner->GetShouldMuffleWeapon())
		{
			if(GlobalWeaponDataAsset->MuffleOnAudioEvent)
			{
				PostWeaponSoundEvent(GlobalWeaponDataAsset->MuffleOnAudioEvent);
			}	
		}
		else
		{
			if (GlobalWeaponDataAsset->MuffleOffAudioEvent)
			{
				PostWeaponSoundEvent(GlobalWeaponDataAsset->MuffleOffAudioEvent);
			}
		}
	}
	
	
	bool bIs1P = GetIsOwnerIs1P();
	UAkAudioEvent* SelectedSound = nullptr;

	if (WeaponStateComponent->GetIsContinueShootState())
	{
		// 如果是1P，直接用1P资源；如果是3P，优先拿3P资源，若3P资源为空(nullptr)，则保底用1P资源
		SelectedSound = bIs1P ? ShootWeaponDataAsset->NeonBulletContinueShootSound 
							  : (ShootWeaponDataAsset->NeonBulletContinueShootSound_3P ? ShootWeaponDataAsset->NeonBulletContinueShootSound_3P : ShootWeaponDataAsset->NeonBulletContinueShootSound);
	}
	else
	{
		SelectedSound = bIs1P ? ShootWeaponDataAsset->NeonBulletShootSound 
							  : (ShootWeaponDataAsset->NeonBulletShootSound_3P ? ShootWeaponDataAsset->NeonBulletShootSound_3P : ShootWeaponDataAsset->NeonBulletShootSound);
	}

	if (SelectedSound)
	{
		PostWeaponSoundEvent(SelectedSound);
	}
	
	if (ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(Owner))
	{
		//相机抖动
		PlayCameraShake(ShootWeaponDataAsset, WeaponStateComponent, OwnerCharacter);
	}
}

void UNeonShootWeaponInstance::PlayFireMontage_Implementation()
{
	PlayFireMontageInner();
}

void UNeonShootWeaponInstance::PlayFireMontageInner()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;

	UAnimMontage* FireOnceShootMontage = GetFireOnceShootMontage();
	if (!FireOnceShootMontage) return;

	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	bool bIsContinueShootState = NeonWeaponStateComponent->GetIsContinueShootState();
	// float AnimRate = bIsContinueShootState
	// 	                 ? ShootWeaponDataAsset->FireContinueShootMontageRate
	// 	                 : ShootWeaponDataAsset->FireOnceShootMontageRate;
	float AnimRate = GetFireMontageRate();
	float AnimWeight = bIsContinueShootState
		                   ? ShootWeaponDataAsset->FireContinueShootMontageWeight
		                   : ShootWeaponDataAsset->FireOnceShootMontageWeight;
	FName FireMontageSectionName = bIsContinueShootState
		                               ? ShootWeaponDataAsset->FireContinueMontageSectionName
		                               : ShootWeaponDataAsset->FireStartMontageSectionName;


	if (!UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireOnceShootMontage, false)||ShootWeaponDataAsset->bIsSingleShootGun)
	{
		AnimInstance->Montage_Play(FireOnceShootMontage, AnimRate,
		                           EMontagePlayReturnType::MontageLength, 0.0f, true);
		if (FireMontageSectionName != NAME_None)
		{
			AnimInstance->Montage_JumpToSection(FireMontageSectionName, FireOnceShootMontage);
		}
		UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireOnceShootMontage, AnimWeight);
	}
	else
	{
		FName CurrentSectioName = AnimInstance->Montage_GetCurrentSection(FireOnceShootMontage);


		DesiredLoopFireMontageWeight = ShootWeaponDataAsset->FireContinueShootMontageWeight;
		CurrentLoopFireMontageWeight = UVMM_MontageLibrary::GetMontageWeight(AnimInstance, FireOnceShootMontage);

		float OutPosition = 0.f;
		UVMM_MontageLibrary::GetMontagePlayRatePosition(AnimInstance, FireOnceShootMontage, CurrentLoopFirePlayRate,
		                                                OutPosition);
		// DesiredLoopFirePlayRate = ShootWeaponDataAsset->FireContinueShootMontageRate;
		DesiredLoopFirePlayRate = GetFireMontageRate();

		if (CurrentSectioName != ShootWeaponDataAsset->FireContinueMontageSectionName)
		{

			AnimInstance->Montage_Play(FireOnceShootMontage, CurrentLoopFirePlayRate,
			                           EMontagePlayReturnType::MontageLength, 0.0f, true);
			AnimInstance->Montage_JumpToSection(ShootWeaponDataAsset->FireContinueMontageSectionName,
			                                    FireOnceShootMontage);
		}
	}

	//play gun montage
	if (!ShootWeaponDataAsset->FireOnceShootGunMontage) return;
	ANeonEquipmentShowActor* GunShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!GunShowActor) return;

	if (ShootWeaponDataAsset->bUpdateFireGunMontagePosByBulletNum)
	{
		RefreshGunFireMontagePosition(GetLeftBulletNum());
	}
	else
	{
		GunShowActor->PlayAnimation(ShootWeaponDataAsset->FireOnceShootGunMontage,
			AnimRate,
			EMontagePlayReturnType::MontageLength,
			0.0f,
		                            true);
	}
}

bool UNeonShootWeaponInstance::GetFireGAIsActive_Implementation()
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!OwnerCharacter) return false;
	UAbilitySystemComponent* ASC = OwnerCharacter -> GetAbilitySystemComponent();
	if (!ASC) return false;
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return false;
	const bool bResult = UNeonBlueprintFunctionLibrary::CheckGASpecIsActiveByAssetTag(ASC, GlobalSettings->FireGAAssetTag,this);
	return bResult;
}

void UNeonShootWeaponInstance::AttenuationHeatValue_Implementation(float DeltaTime)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	AttenuationHeatValueTimer -= DeltaTime;
	if (AttenuationHeatValueTimer <= 0 && CurrentHeatValue > 0)
	{
		SetCurrentHeatValue(FMath::Clamp(CurrentHeatValue - ShootWeaponDataAsset->AttenuationHeatValue * DeltaTime,
			0.0f, ShootWeaponDataAsset->FireHeatMax));
	}
}

float UNeonShootWeaponInstance::GetBulletFireLaunchSpeed_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return 0.f;


	if (CurrentHeatValue >= ShootWeaponDataAsset->FireHeatMax)
	{
		return ShootWeaponDataAsset->BulletLaunchSpeedWhenHeatOver;
	}
	return ShootWeaponDataAsset->BulletLaunchSpeed;
}

float UNeonShootWeaponInstance::GetFireInterval_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return 0.f;
	if (CurrentHeatValue >= ShootWeaponDataAsset->FireHeatMax)
	{
		return ShootWeaponDataAsset->FireInterValWhenHeatOver;
	}
	return ShootWeaponDataAsset->FireInterVal;
}

float UNeonShootWeaponInstance::GetCurrentHeatValue_Implementation()
{
	return CurrentHeatValue;
}

float UNeonShootWeaponInstance::GetMaxHeatValue_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return 0.f;

	return ShootWeaponDataAsset->FireHeatMax;
}

bool UNeonShootWeaponInstance::GetIsAiming_Implementation() const
{
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	return Owner->GetNeonCharacterState().bGunADS;
}

void UNeonShootWeaponInstance::OnReloadDone_Implementation(int32 ServerNotifyLeftBulletNum,
                                                           int32 ServerNotifySpareBulletNum)
{
	OnReload(ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum);
}

void UNeonShootWeaponInstance::TickGunFireMontagePosition_Implementation(float DeltaTime)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset || !ShootWeaponDataAsset->FireOnceShootGunMontage
		|| !ShootWeaponDataAsset->bUpdateFireGunMontagePosByBulletNum)
		return;

	ANeonEquipmentShowActor* GunShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!GunShowActor) return;

	USkeletalMeshComponent* GunMesh = GunShowActor->GetShowSkeletalMesh();
	if (!GunMesh) return;

	UAnimInstance* GunAnimInstance = GunMesh->GetAnimInstance();
	if (!GunAnimInstance) return;

	CurrentGunMontagePosition += GetFireMontageRate() * DeltaTime;
	if (CurrentGunMontagePosition > DesiredGunMontagePosition)
	{
		CurrentGunMontagePosition = DesiredGunMontagePosition;
	}
	GunMesh->SetPosition(CurrentGunMontagePosition);
	GunMesh->Stop();

	if (CvarShootWeaponAnimationDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("Gun Montage Position Update: Current[%f], Desired[%f]"),
		       CurrentGunMontagePosition,
			DesiredGunMontagePosition);
	}
}

void UNeonShootWeaponInstance::RefreshGunFireMontagePosition_Implementation(int32 CurrentLeftBulletNum)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());

	if (!ShootWeaponDataAsset || !ShootWeaponDataAsset->FireOnceShootGunMontage
		|| !ShootWeaponDataAsset->bUpdateFireGunMontagePosByBulletNum)
		return;

	ANeonEquipmentShowActor* GunShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!GunShowActor) return;

	USkeletalMeshComponent* GunMesh = GunShowActor->GetShowSkeletalMesh();
	if (!GunMesh) return;

	float AnimLength = ShootWeaponDataAsset->FireOnceShootGunMontage->GetPlayLength();
	int32 CurrentBulletNum = CurrentLeftBulletNum;
	int32 MagazineSize = GetMagazineSize();

	if (MagazineSize > 0)
	{
		DesiredGunMontagePosition = AnimLength * (1 - static_cast<float>(CurrentBulletNum) / static_cast<float>(
			MagazineSize));
		GunShowActor->PlayAnimation(ShootWeaponDataAsset->FireOnceShootGunMontage,
			GetFireMontageRate(),
			EMontagePlayReturnType::MontageLength,
			0.0f,
		                            true);
		GunMesh->SetPosition(CurrentGunMontagePosition);
		GunMesh->Stop();
	}
}

void UNeonShootWeaponInstance::TickShootDirState_Implementation(float DeltaTime)
{
	if (!bStartGunDirLerpToCameraDir || GunDirLerpToCameraDirRatio >= 1.f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;
	
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		return;
	}

	float TimeDiff = World -> GetTimeSeconds() - GunDirLerpToCameraDirStartTime;
	GunDirLerpToCameraDirRatio = FMath::Clamp(TimeDiff / ShootWeaponDataAsset->GunDirLerpToCameraDirTime, 0.f, 1.f);
}

int32 UNeonShootWeaponInstance::GetActorPenerateCount_Implementation(AActor* TargetActor, int32 LeftValue)
{
	//这里面默认返回值都得保证是1 有一种情况 本地断肢是DamageableTarget 但是服务器是空 需要扣除1 但是又不需要同步模拟端
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return 1;

	if (!TargetActor) return 1;

	if (ANeonAICharacter* Monster = Cast<ANeonAICharacter>(TargetActor))
	{
		return ShootWeaponDataAsset->MonsterPenetrateMap.FindRef(Monster->GetMonsterSizeType());
	}

	if (ALyraCharacter* Player = Cast<ALyraCharacter>(TargetActor))
	{
		return ShootWeaponDataAsset->PlayerPenetrateCount;
	}

	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(TargetActor))
	{
		return 1;
	}

	//不满足上三点直接消耗完
	return LeftValue + 1;
}

bool UNeonShootWeaponInstance::GetIsSingleFireGun_Implementation() const
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return false;
	return ShootWeaponDataAsset->bIsSingleShootGun;
}

bool UNeonShootWeaponInstance::CheckNeedReload()
{

	ULyraInventoryItemInstance* ItemInstance = Cast<ULyraInventoryItemInstance>(GetInstigator());

	if (!IsValid(ItemInstance)) return false;

	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return false;

	const int32 CurrentAmmoInMagazine = ItemInstance->GetStatTagStackCount(GlobalSettings->MagazineAmmoTag);

	if (CurrentAmmoInMagazine <= 0)
	{
		return true;
	}
	
	return false;
}


void UNeonShootWeaponInstance::OnReload(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum)
{
	RefreshGunFireMontagePosition(ServerNotifyLeftBulletNum);
}

void UNeonShootWeaponInstance::OnReloadStart_Implementation()
{
	OnReloadStartInner();
}

void UNeonShootWeaponInstance::OnReloadStartInner()
{
	
}

void UNeonShootWeaponInstance::OnReloadEnd_Implementation()
{
	OnReloadEndInner();
}

void UNeonShootWeaponInstance::OnReloadEndInner()
{
	StopReloadSound();
	StopAllReloadMontage();
}

void UNeonShootWeaponInstance::StopReloadSound()
{
	//停角色身上的换弹音效
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetPawn());
	if (!OwnerCharacter) return;
	USkeletalMeshComponent* CharacterSkeletalMeshComponent = OwnerCharacter->GetComponentByClass<USkeletalMeshComponent>();
	if (!CharacterSkeletalMeshComponent) return;
	if (!GetShowActor()) return;
	ANeonEquipmentShowActor* GunShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!GunShowActor) return;
	//停枪上的换弹音效，防止bug
	USkeletalMeshComponent* ShowActorSkeletalMeshComponent = 	GunShowActor->GetShowSkeletalMesh();
	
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

void UNeonShootWeaponInstance::StopAllReloadMontage()
{
	//先停枪械的动画
	if (!GetShowActor()) return;	
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowActor -> StopAllAnimation(0.1f);
	}

	//停角色的换弹动画
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetPawn());
	if (!OwnerCharacter) return;
	USkeletalMeshComponent* SMC = OwnerCharacter->GetComponentByClass<USkeletalMeshComponent>();
	if (!SMC) return;
	UAnimInstance* AnimInstance = SMC->GetAnimInstance();
	if (AnimInstance != nullptr)
	{
		AnimInstance -> Montage_Stop(0.1f, GetReloadMontage());
	}
}

UAnimMontage* UNeonShootWeaponInstance::GetReloadMontage()
{
	return GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::Reload);
}

UAnimMontage* UNeonShootWeaponInstance::GetMontageByMontageStateFromCHT_Implementation(
	ENeonWeaponMontageState MontageState)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!IsValid(ShootWeaponDataAsset)) return nullptr;
	
	if (ShootWeaponDataAsset -> WeaponMontageChooser)
	{
		FNeonWeaponMontageInFilter InFilter = ConstructWeapontageFilter(MontageState);
		FNeonWeaponMontageOutFilter OutFilter;
		return UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(ShootWeaponDataAsset -> WeaponMontageChooser, InFilter, OutFilter);
	}
	return nullptr;
}

UAnimMontage* UNeonShootWeaponInstance::GetEquipMontageInternal()
{
	UAnimMontage* Result = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::Equip);
	if (!Result)
	{
		return Super::GetEquipMontageInternal();
	}
	return Result;
}

UAnimMontage* UNeonShootWeaponInstance::GetUnequipMontageInternal()
{
	UAnimMontage* Result = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::UnEquip);
	if (!Result)
	{
		return Super::GetUnequipMontageInternal();
	}
	return Result;
}

bool UNeonShootWeaponInstance::GetIsOwnerIs1P() const
{
	if (ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(GetPawn()))
	{
		return UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter);
	}
	return false;
}


FNeonAIFireContext UNeonShootWeaponInstance::MakeFireContext(const FNeonAIShootTargetInfo& ShootTarget)
{
	FNeonAIFireContext FireContext;
	FireContext.Shooter = GetWeaponStateComponent()->GetOwner();
	FireContext.ShotIndex = ShootID++;
	FireContext.FireTargetActor = ShootTarget.ShootTarget.Get();
	FireContext.TargetVelocity = ShootTarget.ShootTarget.IsValid() ? ShootTarget.ShootTarget->GetVelocity() : FVector::ZeroVector;
	FireContext.FireTargetLocation = ShootTarget.ShootTargetLocation;
	FireContext.WorldTimeSeconds = GetWorld()->GetTimeSeconds();
	UNeonShootWeaponInstance* ActiveShootWeapon = this;
	if (ensureAlways(ActiveShootWeapon))
	{
		UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ActiveShootWeapon->GetWeaponData());
		if (ensure(ShootWeaponData))
		{
			if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(ActiveShootWeapon->GetShowActor()))
			{
				if (USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh())
				{
					FRotator Rotator =WeaponMesh->GetComponentRotation();
					FireContext.WeaponMesh = WeaponMesh;
					FireContext.FireSocket = ShootWeaponData->FireSocketName;
				}
			}
		}
	}
	return FireContext;
}
//写functionlibrary里
bool IsActorInSector(const FVector& Origin, const FVector& Forward, const FVector& Target, float SectorHalfAngleDeg)
{
	FVector DirToTarget = (Target - Origin).GetSafeNormal();
	float Dot = FVector::DotProduct(Forward, DirToTarget);
	float CosAngle = FMath::Cos(FMath::DegreesToRadians(SectorHalfAngleDeg));
	return Dot >= CosAngle;
}

FNeonWeaponMontageInFilter UNeonShootWeaponInstance::ConstructWeapontageFilter_Implementation(
	ENeonWeaponMontageState MontageState)
{
	FNeonWeaponMontageInFilter InFilter;

	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return InFilter;

	ALyraPlayerState* OwnerPS = Cast<ALyraPlayerState>(Owner->GetPlayerState());
	if (!OwnerPS) return InFilter;

	// bool bIsMale = OwnerPS->GetSexIsMale();
	//临时先都设为男
	bool bIsMale = true;
	bool bIsAiming = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);
	bool bIsProne = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Prone);
	bool bIsCrouch = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Crouch);
	int32 HeroID = OwnerPS->GetRealHeroID();

	InFilter.bIsMale = bIsMale;
	InFilter.bIsAiming = bIsAiming;
	InFilter.bIsCrouch = bIsCrouch;
	InFilter.bIsProne = bIsProne;
	InFilter.MontageState = MontageState;
	InFilter.HeroID = HeroID;
	InFilter.Owner = Owner;

	return InFilter;
}

UAnimMontage* UNeonShootWeaponInstance::GetFireEndBreathMontage_Implementation()
{
	return GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::FireEndBreath);
}

UAnimMontage* UNeonShootWeaponInstance::GetFireSwayMontage_Implementation()
{
	return GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::FireSway);
}

UAnimMontage* UNeonShootWeaponInstance::GetFireKickBackMontage_Implementation()
{
	return GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::FireKickback);
}

UAnimMontage* UNeonShootWeaponInstance::GetFireOnceShootMontage_Implementation()
{
	return GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::FireOnceShoot);
}

void UNeonShootWeaponInstance::CallStopPumpReload_Implementation()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (PumpReloadTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(PumpReloadTimerHandle);
	}
}

bool UNeonShootWeaponInstance::CallStartPumpReload_Implementation()
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return false;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	ULyraInventoryItemInstance* ItemInstance =  Cast<ULyraInventoryItemInstance>(GetInstigator());
	if (!ItemInstance) return false;
	int32 MagazineSize = GetMagazineSize();
	int32 SpareBulletNum = GetSpareBulletNum();
	int32 leftBulletNum = GetLeftBulletNum();

	if (SpareBulletNum < 0) return false;
	if (leftBulletNum == MagazineSize) return false;

	int32 AddBulletNum = FMath::Clamp(MagazineSize - leftBulletNum, 0, SpareBulletNum);
	if (AddBulletNum == 0) return false;

	//通知模拟端
	if (Owner->GetLocalRole() == ROLE_Authority)
	{
		if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
		{
			WeaponStateComponent->NotifySimulatePumpReload(leftBulletNum, SpareBulletNum, AddBulletNum);
		}
	}

	if (!StartPumpReload(AddBulletNum, leftBulletNum, SpareBulletNum))
	{
		return false;
	}

	return true;
}

void UNeonShootWeaponInstance::PumpReloadEndPhase_Implementation()
{
	PumpReloadNum = 0;
	UWorld* World = GetWorld();
	if (!World) return;
	if (PumpReloadTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(PumpReloadTimerHandle);
	}
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (!ShootWeaponDataAsset->PumpReloadEndMontage) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	AnimInstance->Montage_Play(ShootWeaponDataAsset->PumpReloadEndMontage,
	                           ShootWeaponDataAsset->PumpReloadEndMontageRate,
	                           EMontagePlayReturnType::MontageLength, 0.0f, true);
}

void UNeonShootWeaponInstance::NotifyGAPumpLoadSuccessed_Implementation()
{
	PumpReloadEndPhase();

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	float endTime = ShootWeaponDataAsset ? ShootWeaponDataAsset->PumpReloadWaitEndMontageTime : 0.1f;
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		[this]()
		{
			FNeonShootWeaponPumpReloadFailureMessage Message;
			Message.AvatarActor = GetPawn();
			UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
			MessageSystem.BroadcastMessage(TAG_NeonShootWeapon_PumpReload_Successed, Message);
		},
		endTime,
		false
	);
}

bool UNeonShootWeaponInstance::PumpReloadAddBulletNum_Implementation(int32 Num)
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return false;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return false;

	int32 MagazineSize = GetMagazineSize();

	if (LeftBulletNumBeforePumpReload == MagazineSize) return false;

	LeftBulletNumBeforePumpReload += Num;
	SpareBulletNumBeforePumpReload -= Num;

	if (Owner->GetLocalRole() == ROLE_Authority)
	{
		//子弹add 存量--
		if (ULyraInventoryItemInstance* ItemInstance =  Cast<ULyraInventoryItemInstance>(GetInstigator()))
		{
			if (ULyraInventoryManagerComponent* IMC = Owner->GetInventoryManagerComponent())
			{
				if (ConsumeSpareBulletNum(Num))
				{
					ItemInstance->AddStatTagStack(GlobalSettings->MagazineAmmoTag, Num);
				}
			}
		}
	}

	NeonWeaponStateComponent->OnReloadDoneAction(LeftBulletNumBeforePumpReload, SpareBulletNumBeforePumpReload, this);

	return true;
}

void UNeonShootWeaponInstance::NotifyGAPumpLoadFailed_Implementation()
{
	FNeonShootWeaponPumpReloadFailureMessage Message;
	Message.AvatarActor = GetPawn();
	UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
	MessageSystem.BroadcastMessage(TAG_NeonShootWeapon_PumpReload_Failed, Message);
	PumpReloadEndPhase();
}

bool UNeonShootWeaponInstance::LoopPumpReload_Implementation()
{
	UWorld* World = GetWorld();
	if (!World) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return false;
	if (!ShootWeaponDataAsset->PumpReloadLoopMontage) return false;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return false;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return false;
	AnimInstance->Montage_Play(ShootWeaponDataAsset->PumpReloadLoopMontage,
	                           ShootWeaponDataAsset->PumpReloadLoopMontageRate,
	                           EMontagePlayReturnType::MontageLength, 0.0f, true);

	if (PumpReloadTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(PumpReloadTimerHandle);
	}

	World->GetTimerManager().SetTimer(
			PumpReloadTimerHandle,
			[this]()
			{
				bool AddBulletResult = PumpReloadAddBulletNum(1);
			PumpReloadNum--;
				if (PumpReloadNum <= 0)
				{
					NotifyGAPumpLoadSuccessed();
					return;
				}

				if (!AddBulletResult)
				{
					NotifyGAPumpLoadFailed();
					return;
				}

				if (!LoopPumpReload())
				{
					NotifyGAPumpLoadFailed();
				}
			},
			ShootWeaponDataAsset->PumpReloadWaitLoopMontageTime,
			false
		);

	return true;
}

bool UNeonShootWeaponInstance::StartPumpReload_Implementation(int32 Num, int32 CurrentLeftBulletNum,
                                                              int32 CurrentSpareBulletNum)
{
	UWorld* World = GetWorld();
	if (!World) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return false;
	if (!ShootWeaponDataAsset->PumpReloadStartMontage) return false;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return false;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return false;
	AnimInstance->Montage_Play(ShootWeaponDataAsset->PumpReloadStartMontage,
	                           ShootWeaponDataAsset->PumpReloadStartMontageRate,
	                           EMontagePlayReturnType::MontageLength, 0.0f, true);

	if (PumpReloadTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(PumpReloadTimerHandle);
	}

	LeftBulletNumBeforePumpReload = CurrentLeftBulletNum;
	SpareBulletNumBeforePumpReload = CurrentSpareBulletNum;
	PumpReloadNum = Num;
	World->GetTimerManager().SetTimer(
			PumpReloadTimerHandle,
			[this]()
			{
				if (!LoopPumpReload())
				{
					NotifyGAPumpLoadFailed();
				}
			},
			ShootWeaponDataAsset->PumpReloadWaitStartMontageTime,
			false
		);

	return true;
}

void UNeonShootWeaponInstance::TickFireEndBreath_Implementation(float DeltaTime)
{
	if (!bIsShouldTriggerFireEndBreath) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireEndBreathMontage = nullptr;
	FireEndBreathMontage = GetFireEndBreathMontage();
	if (!FireEndBreathMontage) return;

	UAnimMontage* FireOnceShootMontage = GetFireOnceShootMontage();
	if (!FireOnceShootMontage) return;

	float Progress = 0.f;
	if (UVMM_MontageLibrary::GetSpecificSectionProgress(AnimInstance, FireOnceShootMontage,
	                                                    ShootWeaponDataAsset->FireEndMontageSectionName, Progress))
	{
		float StartValue = ShootWeaponDataAsset->StartFireEndBreathRandomProgress.GetRandomValue();
		if (Progress >= StartValue)
		{
			bIsShouldTriggerFireEndBreath = false;
			AnimInstance->Montage_Play(FireEndBreathMontage, 1.0f,
			                           EMontagePlayReturnType::MontageLength, 0.0f, true);
		}
	}
}

void UNeonShootWeaponInstance::TickKickBackAnimation_Implementation(float DeltaTime)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireKickbackMontage = GetFireKickBackMontage();
	if (!FireKickbackMontage) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	//如果是飞扑和匍匐则停止
	if (Owner -> GetNeonCharacterState().HasState(ENeonCharacterState::Dive) || Owner -> GetNeonCharacterState().HasState(ENeonCharacterState::Prone))
	{
		bIsOscillating = false;
		CurrentKickBackAnimPos = 0;
		if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireKickbackMontage))
		{
			AnimInstance->Montage_Stop(0.2f, FireKickbackMontage);
		}
		return;
	}

	SingleShootKickbackAddTimer += DeltaTime;
	bool bIsContinueShoot = WeaponStateComponent->GetIsContinueShootState(true);
	bool bIsSingleFireLimit = !bIsContinueShoot && SingleShootKickbackAddTimer >= ShootWeaponDataAsset->
		SingleShootKickBackAddTime;

	if (bIsSingleFireLimit)
	{
		if (CvarShootWeaponAnimationDebugLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("Kickback SingleFireLimit SingleShootKickbackAddTimer = %f"),
				SingleShootKickbackAddTimer);
		}
	}

	DesiredKickBackMontageWeight -= ShootWeaponDataAsset->FireKickBackStepOutWeight * DeltaTime;
	if (DesiredKickBackMontageWeight <= 0)
	{
		DesiredKickBackMontageWeight = 0;
	}

	const FAnimMontageInstance* theMontageInstance = AnimInstance->GetActiveInstanceForMontage(FireKickbackMontage);
	if (theMontageInstance)
	{
		float AnimLength = FireKickbackMontage->GetPlayLength();
		if (bIsStartFire && !bIsSingleFireLimit)
		{
			if (!bIsOscillating)
			{
				if (AnimLength <= 0) return;

				CurrentKickBackAnimPos += ShootWeaponDataAsset->EnterKickBackRate * DeltaTime;
				if (CurrentKickBackAnimPos >= AnimLength)
				{
					CurrentKickBackAnimPos = AnimLength;
				}

				float percent = CurrentKickBackAnimPos / AnimLength;
				if (percent >= ShootWeaponDataAsset->OscillationStartPercent)
				{
					bIsOscillating = true;
				}
			}
			else
			{
				// 计算当前速度（加入随机变化）
				float CurrentSpeed = ShootWeaponDataAsset->OscillationSpeed *
				(1.0f + FMath::RandRange(-ShootWeaponDataAsset->RandomSpeedVariation,
				                         ShootWeaponDataAsset->RandomSpeedVariation));

				// 更新震荡位置
				CurrentOscillationPosition += OscillationDirection * CurrentSpeed * DeltaTime;

				// 检查是否需要改变方向
				if (CurrentOscillationPosition >= ShootWeaponDataAsset->MaxOscillationOffset)
				{
					CurrentOscillationPosition = ShootWeaponDataAsset->MaxOscillationOffset;
					OscillationDirection = -1.0f;
				}
				else if (CurrentOscillationPosition <= -ShootWeaponDataAsset->MaxOscillationOffset)
				{
					CurrentOscillationPosition = -ShootWeaponDataAsset->MaxOscillationOffset;
					OscillationDirection = 1.0f;
				}

				// 应用震荡效果到动画位置
				float TargetPosition = AnimLength + CurrentOscillationPosition;
				CurrentKickBackAnimPos = FMath::Clamp(TargetPosition, 0.0f, AnimLength);
			}
		}
		else
		{
			bIsOscillating = false;
			CurrentKickBackAnimPos -= ShootWeaponDataAsset->OutKickBackRate * DeltaTime;
			if (CurrentKickBackAnimPos <= 0)
			{
				CurrentKickBackAnimPos = 0.f;
				AnimInstance->Montage_Stop(0, FireKickbackMontage);
			}
		}

		AnimInstance->Montage_SetPosition(FireKickbackMontage, CurrentKickBackAnimPos);
		AnimInstance->Montage_Pause(FireKickbackMontage);
	}
}

void UNeonShootWeaponInstance::ClearMontageWhenStopFireDetect_Implementation(float DeltaTime)
{
	if (bIsFireMontageClear) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireOnceShootMontage = GetFireOnceShootMontage();
	if (!FireOnceShootMontage) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	//如果是动画被打断的已经没播了，结束firesway就行
	if (!UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireOnceShootMontage))
	{
		bIsFireMontageClear = true;
		UVMM_MontageLibrary::MontageStop(AnimInstance, GetFireSwayMontage());
	}
	else if (!WeaponStateComponent->GetIsFiring())
	{
		FName CurrentSectioName = AnimInstance->Montage_GetCurrentSection(FireOnceShootMontage);
		if (CurrentSectioName != ShootWeaponDataAsset->FireStartMontageSectionName)
		{
			bIsFireMontageClear = true;
			ClearMontageWhenStopFire();
		}
	}
}

void UNeonShootWeaponInstance::TickLoopFireWeight_Implementation(float DeltaTime)
{
	if (CurrentLoopFireMontageWeight == DesiredLoopFireMontageWeight && CurrentLoopFirePlayRate ==
		DesiredLoopFirePlayRate) return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireOnceShootMontage = GetFireOnceShootMontage();
	if (!FireOnceShootMontage) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	CurrentLoopFireMontageWeight = FMath::FInterpTo(CurrentLoopFireMontageWeight, DesiredLoopFireMontageWeight,
	                                                DeltaTime,
	                                                ShootWeaponDataAsset->FireContinueShootMontageWeightLerpSpeed);
	CurrentLoopFirePlayRate = FMath::FInterpTo(CurrentLoopFirePlayRate, DesiredLoopFirePlayRate, DeltaTime,
	                                           ShootWeaponDataAsset->FireContinueShootMontageWeightLerpSpeed);
	UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireOnceShootMontage, CurrentLoopFireMontageWeight);
	UVMM_MontageLibrary::SetMontagePlayRate(AnimInstance, FireOnceShootMontage, CurrentLoopFirePlayRate);
	if (CvarShootWeaponAnimationDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log,
		       TEXT(
			       "CurrentLoopFireMontageWeight = %f DesiredLoopFireMontageWeight = %f CurrentLoopFirePlayRate = %f DesiredLoopFirePlayRate = %f"
		       ),
		       CurrentLoopFireMontageWeight, DesiredLoopFireMontageWeight, CurrentLoopFirePlayRate,
		       DesiredLoopFirePlayRate);
	}
}

void UNeonShootWeaponInstance::AttenuationKickback_Implementation(float DeltaTime)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	DesiredKickBackMontageWeight -= ShootWeaponDataAsset->FireKickBackStepOutWeight;
	if (DesiredKickBackMontageWeight <= 0)
	{
		DesiredKickBackMontageWeight = 0;
	}
}

void UNeonShootWeaponInstance::TickKickbackWeight_Implementation(float DeltaTime)
{
	if (CurrentKickBackMontageWeight == DesiredKickBackMontageWeight) return;

	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	UAnimMontage* FireKickbackMontage = GetFireKickBackMontage();
	if (!FireKickbackMontage) return;


	bool bIsSimulate = UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(Owner);
	if (!ShootWeaponDataAsset->SimulateTurnOnKickBackAnimation && bIsSimulate)
	{
		return;
	}

	if (CurrentKickBackMontageWeight < DesiredKickBackMontageWeight)
	{
		CurrentKickBackMontageWeight = FMath::FInterpTo(CurrentKickBackMontageWeight, DesiredKickBackMontageWeight,
		                                                DeltaTime, ShootWeaponDataAsset->EnterKickBackRate);
	}
	else
	{
		CurrentKickBackMontageWeight = FMath::FInterpTo(CurrentKickBackMontageWeight, DesiredKickBackMontageWeight,
		                                                DeltaTime, ShootWeaponDataAsset->OutKickBackRate);
	}

	float MontageLength = FireKickbackMontage->GetPlayLength();
	MontageLength = MontageLength * CurrentKickBackMontageWeight;

	AnimInstance->Montage_Stop(-1, FireKickbackMontage);
	AnimInstance->Montage_Play(FireKickbackMontage, 0.f,
	                           EMontagePlayReturnType::MontageLength, MontageLength, false);


	if (CurrentKickBackMontageWeight <= 0 && DesiredKickBackMontageWeight <= 0)
	{
		CurrentKickBackMontageWeight = 0;
		DesiredKickBackMontageWeight = 0;
		if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireKickbackMontage, true))
		{
			AnimInstance->Montage_Stop(0.f, FireKickbackMontage);
		}
	}

	if (CvarShootWeaponAnimationDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log,
		       TEXT("CurrentKickBackMontageWeight = %f DesiredKickBackMontageWeight = %f  MontageLength = %f"),
		       CurrentKickBackMontageWeight, DesiredKickBackMontageWeight, MontageLength);
	}
}

void UNeonShootWeaponInstance::TriggerKickbackAnimation_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;

	bool bIsSimulate = UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(Owner);
	if (!ShootWeaponDataAsset->SimulateTurnOnKickBackAnimation && bIsSimulate)
	{
		return;
	}

	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireKickbackMontage = GetFireKickBackMontage();
	if (!FireKickbackMontage) return;

	float CurrentStepAdd = ShootWeaponDataAsset->FireKickBackRandomWeight.GetRandomValue()
		* ShootWeaponDataAsset->FireKickBackStepAddWeight;
	DesiredKickBackMontageWeight += CurrentStepAdd;
	if (DesiredKickBackMontageWeight > ShootWeaponDataAsset->FireKickBackRandomWeight.MaxValue)
	{
		DesiredKickBackMontageWeight = ShootWeaponDataAsset->FireKickBackRandomWeight.MaxValue;
	}

	FAnimMontageInstance* theMontageInstance = AnimInstance->GetActiveInstanceForMontage(FireKickbackMontage);

	if (!theMontageInstance)
	{
		AnimInstance->Montage_Play(FireKickbackMontage, ShootWeaponDataAsset->EnterKickBackRate,
		                           EMontagePlayReturnType::MontageLength, 0.0f, true);
		UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireKickbackMontage, DesiredKickBackMontageWeight);
	}
	else
	{
		float CurrentPos = AnimInstance->Montage_GetPosition(FireKickbackMontage);
		AnimInstance->Montage_Play(FireKickbackMontage, ShootWeaponDataAsset->EnterKickBackRate,
		                           EMontagePlayReturnType::MontageLength, CurrentPos, true);
		UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireKickbackMontage, DesiredKickBackMontageWeight);
		AnimInstance->Montage_Pause(FireKickbackMontage);
	}
}

void UNeonShootWeaponInstance::TriggerSwayMontage_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UAnimMontage* FireSwayMontage = GetFireSwayMontage();
	if (!FireSwayMontage) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(Owner))
	{
		if (WeaponStateComponent->GetContinueShootCount() < ShootWeaponDataAsset->SimulateFireSwayTriggerStartCount)
		{
			return;
		}
	}

	if (!UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireSwayMontage, true))
	{
		AnimInstance->Montage_Play(FireSwayMontage, ShootWeaponDataAsset->FireSwayRate,
		                           EMontagePlayReturnType::MontageLength, 0.0f, false);
		UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireSwayMontage,
		                                             ShootWeaponDataAsset->FireSwayRandomWeight.GetRandomValue());
	}
	else
	{
		UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireSwayMontage,
		                                             ShootWeaponDataAsset->FireSwayRandomWeight.GetRandomValue());
	}
}

void UNeonShootWeaponInstance::ClearMontageWhenStopFire_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;
	UAnimMontage* FireOnceShootMontage = GetFireOnceShootMontage();
	if (!FireOnceShootMontage) return;

	if (GetIsSingleFireGun())
	{
		return;
	}

	if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, FireOnceShootMontage))
	{
		FName CurrentSection = NAME_None;
		UVMM_MontageLibrary::GetMontagePlaySection(AnimInstance, FireOnceShootMontage, CurrentSection);
		if (CurrentSection != ShootWeaponDataAsset->FireEndMontageSectionName)
		{
			bool IsContinueShoot = bEndFireIsContinueShoot;
			// float FireMontageRate = IsContinueShoot
			// 	                        ? CurrentLoopFirePlayRate
			// 	                        : ShootWeaponDataAsset->FireOnceShootMontageRate;
			float FireMontageRate = GetFireMontageRate();
			float FireDesiredWeight = IsContinueShoot
				                          ? CurrentLoopFireMontageWeight
				                          : ShootWeaponDataAsset->FireOnceShootMontageWeight;

			const float MontageLength = AnimInstance->Montage_Play(FireOnceShootMontage,
			                                                       FireMontageRate,
			                                                       EMontagePlayReturnType::MontageLength);
			bool bPlayedSuccessfully = (MontageLength > 0.f);

			if (bPlayedSuccessfully)
			{
				if (ShootWeaponDataAsset->FireEndMontageSectionName != NAME_None)
				{
					AnimInstance->Montage_JumpToSection(ShootWeaponDataAsset->FireEndMontageSectionName,
						FireOnceShootMontage);
					UVMM_MontageLibrary::SetMontageDesiredWeight(AnimInstance, FireOnceShootMontage, FireDesiredWeight);
				}
			}
		}
	}

	CurrentLoopFireMontageWeight = 0.f;
	DesiredLoopFireMontageWeight = 0.f;
	CurrentLoopFirePlayRate = 1.f;
	DesiredLoopFirePlayRate = 1.f;

	UVMM_MontageLibrary::MontageStop(AnimInstance, GetFireSwayMontage());
}

void UNeonShootWeaponInstance::PlayFireEffect_Implementation()
{
	PlayFireEffectInner();
}

void UNeonShootWeaponInstance::SetLeftBulletNum_Implementation(int32 num)
{
	LeftBulletNum = num;
	if (UNeonGlobalWeaponDataAsset* globalWeaponData = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this))
	{
		if (globalWeaponData->BulletCountRTPCValue.Get())
		{
			UAkGameplayStatics::SetRTPCValue(globalWeaponData->BulletCountRTPCValue.Get(), LeftBulletNum,
			                                 0, nullptr);
		}
	}

	//刷新武器同步变量 only authority
	ServerUpdateRelicatedItemInstanceData();
}

int32 UNeonShootWeaponInstance::GetLeftBulletNum_Implementation()
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING

	if (GetPawn())
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(GetPawn()->GetPlayerState()))
		{
			if (LyraPlayerState->IsShootWeaponUnlimitedBullet())
			{
				return GetMagazineSize();
			}
		}
	}
#endif

	if (ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn()))
	{
		if (Owner->GetLocalRole() == ROLE_AutonomousProxy)
		{
			return LeftBulletNum;
		}
		if (UNeonAIWeaponStateComponent* AIWeaponStateComponent = Cast<UNeonAIWeaponStateComponent>(GetWeaponStateComponent()))
		{
			if (Owner->GetLocalRole() == ROLE_Authority)
			{
				return LeftBulletNum;
			}
		}
	}
	return ReplicatedLeftBulletNum;
}

bool UNeonShootWeaponInstance::GetCameraPositionAndDirection_Implementation(class ALyraCharacter* Character,
                                                                            FVector& Pos, FVector& Dir)
{
	if (Character)
	{
		const ALyraPlayerController* PlayerController = Character->GetLyraPlayerController();
		if (PlayerController && IsValid(PlayerController->PlayerCameraManager))
		{
			Pos = PlayerController->PlayerCameraManager->GetCameraLocation();
			Dir = PlayerController->PlayerCameraManager->GetCameraRotation().Vector();
			return true;
		}
	}
	return false;
}

void UNeonShootWeaponInstance::GetShootBeginPosAndDir_Implementation(class ALyraCharacter* Character, FVector& Pos,
                                                                     FVector& Dir, float& HitDistance)
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData) return;
	ANeonEquipmentShowActor* ShootWeaponShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponShowActor) return;
	USkeletalMeshComponent* WeaponMesh = ShootWeaponShowActor->GetShowSkeletalMesh();
	if (!WeaponMesh) return;
	UWorld* World = GetWorld();
	if (!World) return;

	FTransform FireSocketTransform = WeaponMesh->GetSocketTransform(ShootWeaponData->FireSocketName);
	FTransform IKGunSocketTransform = WeaponMesh->GetSocketTransform(ShootWeaponData->IkHandSocketName);

	Pos = FVector::ZeroVector;
	Dir = FVector::ForwardVector;
	
	FVector FirSoceketDir = FireSocketTransform.GetRotation().GetAxisZ();
	FVector FireSocketPos = FireSocketTransform.GetLocation();
	
	// FVector FirSoceketDir  = IKGunSocketTransform.GetRotation().GetAxisY();
	// FVector FireSocketPos = IKGunSocketTransform.GetLocation();

	HitDistance = -1.0f;
	if (Character)
	{
		FRotator rot;
		Character->GetActorEyesViewPoint(Pos, rot);
		FVector CameraDir = rot.Vector();

		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
		{
			FVector camPos, camDir;
			if (GetCameraPositionAndDirection(Character, camPos, camDir))
			{
				TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore = GetShootWeaponIgnoreActors(Character);
				FHitResult HitResult;

				//枪口偏差角
				float MuzzleCameraAngle = 0.f;
				GetMuzzleCameraAngle(Character, MuzzleCameraAngle);

				//枪口近墙检测
				FVector RevertDectectPos = FireSocketPos - FirSoceketDir * ShootWeaponData->
					FireStartRevertDetectDistance;
				UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
					World, RevertDectectPos,
					FireSocketPos + FirSoceketDir * ShootWeaponData->FireStartForwardDetectDistance,
					1.0f, false, HitResult, ActorsToIgnore);

				if (HitResult.bBlockingHit)
				{
					Pos = HitResult.Location - FirSoceketDir * ShootWeaponData->FireStartForwardDetectDistance;
					Dir = FirSoceketDir;
				}
				//枪口偏差角检测
				else if (MuzzleCameraAngle > ShootWeaponData->FireDirFromGunAngle)
				{
					Pos = FireSocketPos;
					Dir = FirSoceketDir;
					GunDirLerpToCameraDirRatio = 0.f;
					bStartGunDirLerpToCameraDir = false;
				}
				else
				{
					if (!bStartGunDirLerpToCameraDir)
					{
						GunDirLerpToCameraDirStartTime = World->GetTimeSeconds();
						bStartGunDirLerpToCameraDir = true;
					}
					
					FVector ResultDir = FQuat::Slerp(FQuat::FindBetweenVectors(FVector::ForwardVector, FirSoceketDir),
								FQuat::FindBetweenVectors(FVector::ForwardVector, CameraDir),
								GunDirLerpToCameraDirRatio).GetForwardVector();
					
					UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
						World, camPos, camPos + ResultDir * ShootWeaponData -> LookAtTraceDistance,
						1.0f, false, HitResult, ActorsToIgnore);

					//最终起点抉择
					if (ShootWeaponData->FireTraceType == EFireTraceStartType::CameraPos)
					{
						Pos = camPos;
					}
					else if (ShootWeaponData->FireTraceType == EFireTraceStartType::FirePos)
					{
						Pos = FireSocketTransform.GetLocation();
					}
					else
					{
						Pos += FVector(0.f, 0.f, ShootWeaponData->FireTraceEyeHeightOffset);
					}

					if (HitResult.bBlockingHit)
					{
						const FVector tmpDir = (HitResult.Location - Pos).GetSafeNormal();
						if ((tmpDir | camDir) > 0.0f) // 确保命中点是在角色面前
						{
							Dir = tmpDir;
							HitDistance = (HitResult.Location - Pos).Size();
						}
					}
					else
					{
						if (ShootWeaponData->FireTraceDirType == EFireTraceDirType::CameraDir)
						{
							Dir = ResultDir;
						}
						else if (ShootWeaponData->FireTraceDirType == EFireTraceDirType::FirSoceketDir)
						{
							Dir = FirSoceketDir;
						}
						else
						{
							FVector CameraPosExtensionPos = camPos + ResultDir * ShootWeaponData->
								FireTraceDirTypeExtensionLineLength;
							Dir = (CameraPosExtensionPos - FireSocketTransform.GetLocation()).GetSafeNormal();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
							if (CvarShootWeaponDrawShootLine.GetValueOnGameThread() > 0)
							{
								DrawDebugLine(World, FireSocketTransform.GetLocation(), CameraPosExtensionPos,
								              FColor::Yellow, false, 10.0f, 0, 2.0f);
							}
#endif
						}
					}
				}


#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
				if (CvarShootWeaponDrawShootLine.GetValueOnGameThread() > 0)
				{
					if (HitResult.bBlockingHit)
					{
						DrawDebugSphere(World, HitResult.Location, 10.0, 5, FColor::Black, false, 5.0, 2.0f);
						DrawDebugSphere(World, Pos, 10.0, 5, FColor::Red, false, 5.0, 2.0f);
						DrawDebugLine(World, Pos, HitResult.Location, FColor::Red, false, 10.0f, 0, 2.0f);
					}
					else
					{
						DrawDebugLine(World, Pos, Pos + Dir * ShootWeaponData->BulletMaxFlyDistance, FColor::Red, false,
						              10.0f, 0, 2.0f);
					}

					if (CvarShootWeaponDrawShootLine.GetValueOnGameThread() > 0)
					{
						DrawDebugDirectionalArrow(GetWorld(), FireSocketPos, RevertDectectPos, 2, FColor::Blue, false,
						                          10.0f, 0, 2.0f);
						DrawDebugDirectionalArrow(GetWorld(), FireSocketPos,
						                          FireSocketPos + FirSoceketDir * ShootWeaponData->
						                          FireStartForwardDetectDistance, 2, FColor::Yellow, false, 10.0f, 0,
						                          2.0f);
					}
				}
#endif
			}
		}
	}
}

void UNeonShootWeaponInstance::ServerShootBulletInner()
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
	if (!Character || Character->GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	if (CvarShootWeaponBulletLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("ServerBeginShootBullet  WeaponName[%s] OwnerName[%s]"), *GetName(),
		       *Character->GetName());
	}

	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}

	UNeonBulletManager* BulletMgr = UNeonBulletManager::Get(Character);
	if (!BulletMgr) return;

	ServerOnceShootNotify();

	//TODO:执行方法前 GA 用Cost 消耗子弹成功?  DO:目前是Commit成功以后才会走到这里
	BulletMgr->AddServerCacheBulletNum(Character, this, ShootWeaponData->OnceShootBulletCount,
	                                   ShootWeaponData->BulletPenetrateCount);

	//上报
	ReportShoot(ShootWeaponData->OnceShootBulletCount);

	if (CvarShootWeaponBulletLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("ServerBeginShootBullet OwnerName[%s]  WeaponName[%s]  BulletNum[%d]"),
		       *Character->GetName(), *GetName(), ShootWeaponData->OnceShootBulletCount);
	}
}

FNeonWeaponDetailReport* UNeonShootWeaponInstance::GetDetailReport()
{
	UWorld* World = GetWorld();
	if (!World) return nullptr; // 指针可以返回 nullptr

	// 获取 Pawn
	APawn* OwnerPawn = GetPawn(); 
	if (!OwnerPawn) return nullptr;

	// 获取 Lyra PlayerState
	ALyraPlayerState* PlayerState = OwnerPawn->GetPlayerState<ALyraPlayerState>();
	if (!PlayerState) return nullptr;

	// 获取武器数据
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData) return nullptr;

	const FString& WeaponName = ShootWeaponData->WeaponName.ToString();

	// 获取子系统
	UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(World);
	if (!GlobalWeaponSubsystem) return nullptr;

	// 调用我们之前写的获取/创建报告的方法 (确保那个方法也返回指针)
	return &GlobalWeaponSubsystem->GetNeonWeaponDetailReport(PlayerState->GetPlayerUID(), WeaponName);
}

void UNeonShootWeaponInstance::ReportShoot(int32 ShootNum)
{
	FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
	WeaponDetailReport.TotalShotsFired+=ShootNum;
}

void UNeonShootWeaponInstance::ReportHitShoot(int32 HitNum)
{
	FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
	WeaponDetailReport.TotalShotsHit+=HitNum;
}

void UNeonShootWeaponInstance::AddDeathTimes()
{
	FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
	WeaponDetailReport.DeathTimes++;
}

void UNeonShootWeaponInstance::AddHitDeathMonsters(int32 HitNum)
{
	FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
	WeaponDetailReport.HitDeathMonsterCount += HitNum;
}


void UNeonShootWeaponInstance::RefreshHitDamageDetail(const FNeonDamageResult& DamageResult,ANeonCharacterBase* Character,const ANeonCharacterBase* Causer)
{
	//打中AI
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Character))
	{
		//打中敌方AI（怪物）
		if (UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(Causer) !=
			UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(this))
		{
			FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
			WeaponDetailReport.MonsterDamageDealt += DamageResult.ActualDamage;

			FNeonWeaponTargetHitStats* FoundReport = WeaponDetailReport.HitTargetStatDetails.FindByPredicate(
				[&](const FNeonWeaponTargetHitStats& Item)
				{
					return Item.TargetID == AICharacter->GetTypeID();
				});
			if (!FoundReport)
			{
				// Emplace 返回新增元素在数组中的索引
				int32 NewIndex = WeaponDetailReport.HitTargetStatDetails.Emplace();
				FoundReport = &WeaponDetailReport.HitTargetStatDetails[NewIndex];
    
				// 初始化新成员
				FoundReport->TargetID = AICharacter->GetTypeID();
				// FoundReport->HitCount 默认为 0
			}
			for (auto BodypartDamageResult : DamageResult.BodypartDamageResults)
			{
				int32& CurrentHitCount = FoundReport->HitCountPerPart.FindOrAdd(BodypartDamageResult.BodypartName);
				CurrentHitCount++;
			}
		}
	}
	//打中玩家
	else if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Character))
	{
		//打中自己
		if (LyraCharacter == Causer)
		{
			FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
			WeaponDetailReport.SelfDamageDealt += DamageResult.ActualDamage;
		}else
			//打中队友
		{
			FNeonWeaponDetailReport& WeaponDetailReport = *GetDetailReport();
			WeaponDetailReport.TeammateDamageDealt += DamageResult.ActualDamage;
		}
	}
}
//
// void UNeonShootWeaponInstance::RefreshHitPercent()
// {
// 	UWorld*	World = GetWorld();
// 	if (!World) return;
//
// 	ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
// 	if (!Character) return;
//
// 	ALyraPlayerState* PlayerState = Character->GetPlayerState<ALyraPlayerState>();
// 	if (!PlayerState) return;
//
// 	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
// 	if (!GlobalSettings) return;
//
// 	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
// 	if (!ShootWeaponData)
// 	{
// 		return;
// 	}
//
// 	if (UNeonDataReportSubsystem* DataReport = World->GetSubsystem<UNeonDataReportSubsystem>())
//     {
//         const FString PlayerUID = FString::FromInt(PlayerState->GetPlayerUID());
//         const FString& WeaponName = ShootWeaponData->WeaponName.ToString();
//
//         int32 CurrentShootBulletNum = 0;
//         int32 CurrentHitBulletNum = 0;
//         FString CurrentShootBulletNumStr;
//         FString CurrentHitBulletNumStr;
//
//         // 获取射击数
// 		if (DataReport->GetStat(PlayerUID, GlobalSettings->TotalShootBulletNumKey, WeaponName,
// 		                        CurrentShootBulletNumStr))
//         {
//             if (!CurrentShootBulletNumStr.IsEmpty() && CurrentShootBulletNumStr.IsNumeric())
//             {
//                 CurrentShootBulletNum = FCString::Atoi(*CurrentShootBulletNumStr);
//             }
//         }
//
//         // 获取命中数
//         if (DataReport->GetStat(PlayerUID, GlobalSettings->TotalHitBulletNumKey,WeaponName,  CurrentHitBulletNumStr))
//         {
//             if (!CurrentHitBulletNumStr.IsEmpty() && CurrentHitBulletNumStr.IsNumeric())
//             {
//                 CurrentHitBulletNum = FCString::Atoi(*CurrentHitBulletNumStr);
//             }
//         }
//
//         if (CurrentShootBulletNum <= 0)
//         {
//             return;
//         }
//
//         // 计算并更新命中率
//   //       double HitPercent = static_cast<double>(CurrentHitBulletNum) / static_cast<double>(CurrentShootBulletNum);
// 		// DataReport->UpdateStat(PlayerUID, GlobalSettings->TotalHitPercentKey,WeaponName, 
// 		//                        FString::SanitizeFloat(HitPercent));
//     }
// }

bool UNeonShootWeaponInstance::GetMuzzleCameraAngle_Implementation(ALyraCharacter* Character,
                                                                   float& OutAngleDegrees)
{
	if (!IsValid(Character))
	{
		OutAngleDegrees = 0.0f;
		return false;
	}

	FVector MuzzleDir = FVector::ZeroVector;
	ANeonEquipmentShowActor* ShootWeaponShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (IsValid(ShootWeaponShowActor))
	{
		USkeletalMeshComponent* WeaponMesh = ShootWeaponShowActor->GetShowSkeletalMesh();
		if (IsValid(WeaponMesh))
		{
			const UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
			if (IsValid(ShootWeaponData) && !ShootWeaponData->FireSocketName.IsNone())
			{
				const FTransform FireSocketTransform = WeaponMesh->GetSocketTransform(ShootWeaponData->FireSocketName);
				MuzzleDir = FireSocketTransform.GetRotation().GetAxisZ(); // 枪口朝向（Z轴）
			}
		}
	}

	if (MuzzleDir.IsZero())
	{
		OutAngleDegrees = 0.0f;
		return false;
	}

	FVector CamPos, CamDir;
	if (!GetCameraPositionAndDirection(Character, CamPos, CamDir))
	{
		OutAngleDegrees = 0.0f;
		return false;
	}

	if (CamDir.IsZero())
	{
		OutAngleDegrees = 0.0f;
		return false;
	}

	// 计算夹角
	const FVector NormalizedMuzzle = MuzzleDir.GetSafeNormal();
	const FVector NormalizedCam = CamDir.GetSafeNormal();
	const float DotProduct = FMath::Clamp(FVector::DotProduct(NormalizedMuzzle, NormalizedCam), -1.0f, 1.0f);
	// 防止浮点误差导致NaN
	const float AngleRadians = FMath::Acos(DotProduct);
	OutAngleDegrees = FMath::RadiansToDegrees(AngleRadians);

	return true;
}

bool UNeonShootWeaponInstance::ShootBulletInner()
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
	if (!Character || !Character->IsLocallyControlled())
	{
		return false;
	}

	if (CvarShootWeaponBulletLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("ClientShootBullet  WeaponName[%s] OwnerName[%s]"), *GetName(),
		       *Character->GetName());
	}

	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return false;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return false;
	
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return false;

	UNeonBulletManager* BulletMgr = UNeonBulletManager::Get(Character);
	if (!BulletMgr) return false;

	FVector Pos = FVector::ZeroVector;
	FVector Dir = FVector::ZeroVector;
	float hitDistance = -1.0f;
	GetShootBeginPosAndDir(Character, Pos, Dir, hitDistance);

	//temp原创武器demo，男枪后坐力
	if(ShootWeaponData->bIsMoveRecoil)
	{
		MoveRecoil(-Dir);
	}

	FVector firePos = FVector::ZeroVector;
	FVector fireParticleOffset = FVector::ZeroVector;
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
	{
		if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
		{
			if (USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh())
			{
				firePos = WeaponMesh->GetSocketTransform(ShootWeaponData->FireSocketName).GetLocation();
				fireParticleOffset = firePos - Pos; // 偏移
			}
		}
	}

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	TArray<FVector> FireTargetArray;
	if (ShootWeaponDataAsset->bIsTaser)
	{
		UNeonBlueprintFunctionLibrary::
		GetRandomEnemiesInSector(GetWorld(),Character,Dir,
			ShootWeaponDataAsset->FireSectorHalfAngleDeg,
			ShootWeaponDataAsset->FireSectorRadius,
			ShootWeaponDataAsset->OnceShootBulletCount - ShootWeaponDataAsset->FireDontTaserBulletCount,Pos,
			FireTargetArray);
	}

	if (ShootWeaponData -> bSegmentFire)
	{
		SegementShootCount ++;
	}
	
	for (int count = 0; count < ShootWeaponData->OnceShootBulletCount; ++count)
	{
		ShootID++; //自增计数

		// 基础弹道方向初始化
		// if (ShootWeaponDataAsset->bIsTaser && FireTargetArray.IsValidIndex(0))
		// {
		// 	Dir = (FireTargetArray[0] - Pos).GetSafeNormal();
		// }
		
		FVector bulletDir = Dir;

		if (ShootWeaponDataAsset->bIsTaser&& !FireTargetArray.IsEmpty())
		{
			if (FireTargetArray.IsValidIndex(count))
			{
				bulletDir =  (FireTargetArray[count] - Pos).GetSafeNormal();
			}
		}else if (!(ShootWeaponData->bUseDontSpreadInFirstShoot && WeaponStateComponent->GetIsFirstShootState(true)))
		{
			// 散射计算区块
			const FQuat rot = UKismetMathLibrary::MakeRotFromX(Dir).Quaternion();
			const FVector axisX = rot.GetUpVector(); // 获取垂直于射击方向的X轴
			const FVector axisY = rot.GetRightVector(); // 获取垂直于射击方向的Y轴

			// ▰ 方式一：弹道学系统散射 ▰
			FName BallisticName = GetIsAiming()
				                      ? ShootWeaponData->WeaponBallisticID
				                      : ShootWeaponData->WeaponBallisticID_Rlx;
			if (!ShootWeaponData->bUseBulletTraditionalSpread && !BallisticName.IsNone() &&
				BallisticLogic.IsValid())
			{
				// 从弹道逻辑获取后坐力参数
				const FVector2D Ballistic2D = BallisticLogic->GetFireRecoilRandom();

				// 生成XY轴随机偏移（基于正切的角度计算）
				float randX = Ballistic2D.X * FMath::FRandRange(-1.0f, 1.0f);
				float randY = Ballistic2D.Y * FMath::FRandRange(-1.0f, 1.0f);

				// 向量叠加计算新方向
				bulletDir = (Dir + axisY * FMath::Tan(FMath::DegreesToRadians(randX)) + axisX * FMath::Tan(
					FMath::DegreesToRadians(randY))).GetSafeNormal();
			}
			// ▰ 方式二：传统角度散射 ▰
			else if (ShootWeaponData->BulletSpreadAngle > 0)
			{
				// 通过曲线权重生成极坐标随机值
				const auto WeightCurveRand =
					[](const UCurveFloat* CurvePtr, const int32 SeparateNum) -> float // todo 以后优化到 for 循环外
				{
					if (CurvePtr)
					{
						// 初始化存储曲线值的数组
						TArray<float> tmpV;
						tmpV.AddUninitialized(SeparateNum);

						// 计算总和和采样间隔
						float sum = 0.0f;
						const float devMulti = 1.0f / float(SeparateNum);
						for (int32 i = 0; i < SeparateNum; ++i)
						{
							// 计算采样点的位置
							const float t = float(i + 1) * devMulti;
							// 获取曲线在该点的值，并累加到总和
							tmpV[i] = CurvePtr->GetFloatValue(t);
							sum += tmpV[i];
						}

						if (sum > 0.0f)
						{
							// 生成一个随机数，范围在0到sum之间
							float v = FMath::FRand() * sum;
							for (int32 i = 0; i < SeparateNum; ++i)
							{
								if (v < tmpV[i])
								{
									// 使用线性插值计算t值，并返回
									const float t = FMath::Lerp(float(i) * devMulti, float(i + 1) * devMulti,
									                            v / tmpV[i]);
									return t;
								}
								v -= tmpV[i];
							}
							// 如果未找到合适的区间，返回1.0f
							return 1.0f;
						}
					}
					// 如果曲线指针为空，返回随机数
					return FMath::FRand();
				};

				// 限制最大扩散角度为89度
				const float spreadAngle = FMath::Min(
					GetIsAiming() ? ShootWeaponData->AimBulletSpreadAngle : ShootWeaponData->BulletSpreadAngle, 89.0f);
				// 将角度转换为弧度后求正切值，用于计算扩散半径
				const float spreadRad = FMath::Tan(FMath::DegreesToRadians(spreadAngle));

				// 生成随机角度，范围在0到2π之间，使用CircleCurve控制分布
				const float randTheta = WeightCurveRand(ShootWeaponData->BulletShotSpreadAngle_CircleCurve,
				                                        ShootWeaponData->BulletShotSpreadAngle_SerperateNum) * (PI *
					2.0f);
				// 生成随机半径，使用RadialCurve控制分布，并根据扩散半径缩放
				const float randRadius = WeightCurveRand(ShootWeaponData->BulletShotSpreadAngle_RadialCurve,
				                                         ShootWeaponData->BulletShotSpreadAngle_SerperateNum) *
					spreadRad;

				// 根据极坐标计算偏移量，并与原方向向量相加，归一化后得到最终的子弹方向
				bulletDir = (Dir + (axisX * FMath::Cos(randTheta) + axisY * FMath::Sin(randTheta)) * randRadius).
					GetSafeNormal();
			}
		}

		float realBulletHitDistance = -1.0f;
		FHitResult HitResult;
		TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore = GetShootWeaponIgnoreActors(Character);
		UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
			this, Pos, Pos + bulletDir * ShootWeaponData -> LookAtTraceDistance,
			1.0f,  false, HitResult, ActorsToIgnore);
		if (HitResult.bBlockingHit)
		{
			realBulletHitDistance = (HitResult.Location - Pos).Size();
			WeaponStateComponent->OnWeaponPredictHit.Broadcast(this, HitResult);
		}
		else
		{
			HitResult.Location = Pos + bulletDir * ShootWeaponData->BulletMaxFlyDistance;
			WeaponStateComponent->OnWeaponPredictHit.Broadcast(this, HitResult);
		}

		FNeonShootWeaponActualBullet AutonomousActualBullet;
		BulletMgr->ConstructActualBullet(AutonomousActualBullet, this, WeaponStateComponent, Character);
		AutonomousActualBullet.ShootID = ShootID;
		AutonomousActualBullet.SegementShootCount = SegementShootCount;
		AutonomousActualBullet.bIsSplitBullet = false;
		AutonomousActualBullet.StartPos = Pos;
		AutonomousActualBullet.JumpPos = Pos;
		AutonomousActualBullet.StartVel = bulletDir * GetBulletFireLaunchSpeed();
		AutonomousActualBullet.Pos = Pos;
		AutonomousActualBullet.Vel = AutonomousActualBullet.StartVel;
		AutonomousActualBullet.HitDistance = realBulletHitDistance;
		AutonomousActualBullet.LerpTime = hitDistance > 0.0f
			                                  ? FMath::Min(hitDistance / ShootWeaponData->BulletLaunchSpeed,
			                                               ShootWeaponData->BulletEffectLerpTime)
			                                  : ShootWeaponData->BulletEffectLerpTime;
		AutonomousActualBullet.CurLeftPenerateCount = ShootWeaponData->BulletPenetrateCount;
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
		{
			if (!ShootWeaponData->bDelayTraceLaserTailFX)
			{
				AutonomousActualBullet.ParticleSystem = CreateBulletEffect(firePos, bulletDir,
																	   ShootWeaponData->BulletEffectLerpTime,
				                                                           ShootWeaponData, realBulletHitDistance);
			}

			AutonomousActualBullet.ParticleOffset = fireParticleOffset;
		}

		BulletMgr->LaunchAutonomousBullet(AutonomousActualBullet, this, GetWeaponStateComponent());
	}


	return true;
}

void UNeonShootWeaponInstance::ResetSegementShootCount()
{
	SegementShootCount = 0;
}

int32 UNeonShootWeaponInstance::GetSegementShootCount() const
{
	return SegementShootCount;
}

void UNeonShootWeaponInstance::SegementFireLastShoot_Implementation()
{
	SegementFireLastShootInner();
}

void UNeonShootWeaponInstance::SegementFireLastShootInner()
{
}

bool UNeonShootWeaponInstance::GetIsSegementFireLastShoot_Implementation(int32 SegementFireCount)
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData || !ShootWeaponData->bSegmentFire)
	{
		return false;
	}
	
	if (SegementFireCount >= ShootWeaponData -> SegmentFireCount)
	{
		return true;
	}
	return false;
}

void UNeonShootWeaponInstance::SplitBullet_Implementation(int32 MotherBulletID, const FVector& SplitPos,
                                                          FVector HitNormalDir)
{
	SplitBulletInner(MotherBulletID, SplitPos, HitNormalDir);
}

void UNeonShootWeaponInstance::SplitBulletInner(int32 MotherBulletID, const FVector& SplitPos, FVector HitNormalDir)
{
    ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
    if (!Character || !Character->IsLocallyControlled())
    {
        return;
    }

    UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
    if (!ShootWeaponData || ShootWeaponData->SplitCount <= 0)
    {
        return;
    }

    UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
    if (!WeaponStateComponent) return;

    UNeonBulletManager* BulletMgr = UNeonBulletManager::Get(Character);
    if (!BulletMgr) return;

	GenerateSplitEffect(SplitPos);
	
    const int32 NumberOfPoints = ShootWeaponData->SplitCount;
    const bool bHasNormal = !HitNormalDir.IsNearlyZero();

    // 确保法线是单位向量（提前处理，避免重复计算）
    if (bHasNormal)
    {
        HitNormalDir = HitNormalDir.GetSafeNormal();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

    	if (CvarShootWeaponDrawBulletLine.GetValueOnGameThread() > 0)
    	{
    		DrawDebugDirectionalArrow(GetWorld(), SplitPos,
										 SplitPos + HitNormalDir * 300,
										 2.0f, FColor::Red, false, 2.0f);
    	}
#endif
    }

	for (int32 i = 0; i < NumberOfPoints; i++)
    {
        ShootID++;

        FVector BulletDir;
		if (bHasNormal)
        {
        	//构建反弹平面的坐标系
        	FVector RightDir = FVector::CrossProduct(HitNormalDir, FVector::UpVector);
			if (RightDir.IsNearlyZero())
        	{
        		RightDir = FVector::CrossProduct(HitNormalDir, FVector::ForwardVector);
        	}
        	RightDir.Normalize();

        	FVector ForwardDir = FVector::CrossProduct(HitNormalDir, RightDir);
        	ForwardDir.Normalize();

        	// 在反弹半球内生成方向
        	const float MinAngle = FMath::DegreesToRadians(ShootWeaponData->SplitReflectMinAngle);
        	const float MaxAngle = FMath::DegreesToRadians(ShootWeaponData->SplitReflectMaxAngle);

        	// 仰角在最小反弹角度和最大角度之间
        	const float Phi = FMath::RandRange(MinAngle, MaxAngle);

        	// 方位角基于分裂数均匀分布
        	const float Theta = 2.0f * PI * i / NumberOfPoints;

        	// 计算最终方向
        	const float CosPhi = FMath::Cos(Phi);
        	const float SinPhi = FMath::Sin(Phi);
        	const float CosTheta = FMath::Cos(Theta);
        	const float SinTheta = FMath::Sin(Theta);

        	// 在法线定义的坐标系中合成方向
			BulletDir = HitNormalDir * CosPhi +
						(RightDir * CosTheta + ForwardDir * SinTheta) * SinPhi;

        	// 如果方向偏向法线背面，将其反射回正面
        	float DotWithNormal = FVector::DotProduct(BulletDir, HitNormalDir);
			if (DotWithNormal < 0)
        	{
        		BulletDir = BulletDir - 2.0f * DotWithNormal * HitNormalDir;
        	}
        }
        else
        {
            // 空中分裂的球形分布
            const float t = (float)i / (float)NumberOfPoints;
            const float Phi = 2.0f * PI * t;
            const float Theta = FMath::Acos(1.0f - 2.0f * ((float)i + 0.5f) / NumberOfPoints);

            BulletDir = FVector(
                FMath::Sin(Theta) * FMath::Cos(Phi),
                FMath::Sin(Theta) * FMath::Sin(Phi),
                FMath::Cos(Theta)
            );

            // 添加小幅随机偏移
            FRotator RandomRot(
                FMath::RandRange(-15.0f, 15.0f),
                FMath::RandRange(-15.0f, 15.0f),
                FMath::RandRange(-15.0f, 15.0f)
            );
            BulletDir = RandomRot.RotateVector(BulletDir);
        }

        BulletDir = BulletDir.GetSafeNormal();

        // 随机速度变化
        const float SpeedVariation = FMath::RandRange(0.95f, 1.05f);
        const FVector Velocity = BulletDir * ShootWeaponData->SplitLaunchSpeed * SpeedVariation;

        FNeonShootWeaponActualBullet AutonomousActualBullet;
        BulletMgr->ConstructActualBullet(AutonomousActualBullet, this, WeaponStateComponent, Character,false);

        // 给一个较大的起始偏移，确保不会立即碰撞
        const float StartOffset = bHasNormal ? 15.0f : 5.0f;
        AutonomousActualBullet.StartPos = SplitPos + BulletDir * StartOffset;
        AutonomousActualBullet.JumpPos = AutonomousActualBullet.StartPos;
        AutonomousActualBullet.Pos = AutonomousActualBullet.StartPos;

        AutonomousActualBullet.ShootID = ShootID;
        AutonomousActualBullet.bIsSplitBullet = true;
        AutonomousActualBullet.StartVel = Velocity;
        AutonomousActualBullet.Vel = Velocity;
        AutonomousActualBullet.HitDistance = 10000.f;
        AutonomousActualBullet.LerpTime = 0.1;
        AutonomousActualBullet.CurLeftPenerateCount = 0;

        // 创建特效
        if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
        {
            if (!ShootWeaponData->bDelayTraceLaserTailFX)
            {
                AutonomousActualBullet.ParticleSystem = CreateBulletEffect(
					AutonomousActualBullet.StartPos,
                    BulletDir,
                    ShootWeaponData->BulletEffectLerpTime,
                    ShootWeaponData,
                    AutonomousActualBullet.HitDistance
                );
            }
            AutonomousActualBullet.ParticleOffset = FVector::ZeroVector;
        }

        BulletMgr->LaunchAutonomousBullet(AutonomousActualBullet, this, GetWeaponStateComponent());
    }
}

bool UNeonShootWeaponInstance::ShootBulletOnce_Implementation(FNeonAIShootTargetInfo ShootTargetInfo)
{
	if (!GetWeaponStateComponent()->HasAuthority())
	{
		return false;
	}
	if (ShootBulletOnceInner(ShootTargetInfo))
	{
		return true;
	}
	return false;
}

bool UNeonShootWeaponInstance::ShootBulletOnceInner(FNeonAIShootTargetInfo& ShootTargetInfo)
{

	if (!GetWeaponStateComponent())
	{
		return false;
	}
	UNeonAIWeaponStateComponent* AIWeaponStateComponent = Cast<UNeonAIWeaponStateComponent>(NeonWeaponStateComponent.Get());
	if (!ShootTargetInfo.IsValid())
	{
		if (!AIWeaponStateComponent->Target)
		{
			return false;
		}
		ShootTargetInfo = AIWeaponStateComponent->GetShootTargetInfo();
	}

	FNeonAIFireContext FireContext = MakeFireContext(ShootTargetInfo);
	if (ShootTargetInfo.IsValid())
	{
		FireContext.ShootSocketOffset = AIWeaponStateComponent->GetShootLocationOffset();
		FVector OutMuzzleLoc = FVector::ZeroVector;
		FVector OutAimDir = FVector::ZeroVector;
		bool bOutWillHit = false;
		ENeonAIFireHitArea OutArea = ENeonAIFireHitArea::Miss;
		FName OutBoneName;
		FVector OutIntendedPoint = FVector::ZeroVector;
		FHitResult OutActualHitResult;
		
		const bool bShootSuccess = UNeonAIFireBlueprintLibrary::ComputeBotFireSolution(this, FireContext, AIWeaponStateComponent->GetFireConfig(), OutMuzzleLoc, OutAimDir, bOutWillHit, OutArea, OutBoneName, OutIntendedPoint, OutActualHitResult);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
		{
			
			DrawDebugLine(GetWorld(), OutMuzzleLoc, OutActualHitResult.bBlockingHit ? OutActualHitResult.ImpactPoint : OutMuzzleLoc + OutAimDir * 100000.f, FColor::Orange, false, 10.0f, 0, 2.0f);
		}
		
#endif
		if (bShootSuccess)
		{
			FNeonShootWeaponUploadSimulateBullet FireBullet;
			FireBullet.ShootStart = OutMuzzleLoc;
			FireBullet.ShootVelocity = OutAimDir * GetBulletFireLaunchSpeed();
			FireBullet.ShootID = ShootID;
			FireBullet.HitDistance = -1.f;
			FWeaponHitInfoData HitInfoData;
			if (OutActualHitResult.bBlockingHit)
			{
				FireBullet.TrackActor = OutActualHitResult.GetActor();
				if (AActor* HitActor = OutActualHitResult.GetActor())
				{
					FireBullet.TrackBoneName = OutActualHitResult.BoneName;
				}
				HitInfoData.bIsHit = true;
				HitInfoData.Actor = OutActualHitResult.GetActor();
				HitInfoData.Component = OutActualHitResult.Component;
				HitInfoData.BoneName = OutActualHitResult.BoneName;
				HitInfoData.Location = OutActualHitResult.ImpactPoint;
				HitInfoData.Normal = OutActualHitResult.ImpactNormal;
				HitInfoData.HitItem = OutActualHitResult.Item;
				HitInfoData.HitPhysicalSurface = OutActualHitResult.PhysMaterial.IsValid()
					                                 ? UPhysicalMaterial::DetermineSurfaceType(
						                                 OutActualHitResult.PhysMaterial.Get())
					                                 : EPhysicalSurface::SurfaceType_Default;
				FireBullet.HitDistance = OutActualHitResult.Distance;
			}
			FShootWeaponBulletUploadInfo ActualBulletUploadInfo;
			ActualBulletUploadInfo.ShootID = ShootID;
			ActualBulletUploadInfo.StartPos = OutMuzzleLoc;
			ActualBulletUploadInfo.StartVel = (OutActualHitResult.ImpactPoint - OutMuzzleLoc).GetSafeNormal() * GetBulletFireLaunchSpeed();
			ActualBulletUploadInfo.Vel = ActualBulletUploadInfo.StartVel;
			ActualBulletUploadInfo.FinalPos = OutActualHitResult.Location;
			ActualBulletUploadInfo.OwnWeaponInstance = this;
			ActualBulletUploadInfo.HitInfoData = HitInfoData;
			ActualBulletUploadInfo.HitType = EBulletUploadHitType::Normal;
			bool bIsJumpBullet = false;
			if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(HitInfoData.Actor))
			{
				float AttackLevel = GetCommonDamageConfig().AttackLevel;
				bIsJumpBullet = !DamageableTarget->IsBodyPartCanBePenetrate(AttackLevel, HitInfoData.BoneName);
			}
			
			if (bIsJumpBullet )
			{
				UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
				if (ShootWeaponData && !ShootWeaponData->bDelayTraceLaserTailFX)
				{
					ActualBulletUploadInfo.HitType = EBulletUploadHitType::Jump;
				}
			}
			AIWeaponStateComponent->AddWaitToHandleSimulateBulletHits(ActualBulletUploadInfo);

			AIWeaponStateComponent->AddWaitToHandleBullets(FireBullet);
			AIWeaponStateComponent->ServerApplyDamageFromHitResult(this, ActualBulletUploadInfo, OutActualHitResult,
			                                                       0, 1.0f, 0, false);
			//AIWeaponStateComponent->ServerHandleActualBulletDamage(this, OutActualHitResult,
			//                                                      OutActualHitResult.Distance);
			return true;
		}
	}
	else
	{
		

	}
	return false;
}

void UNeonShootWeaponInstance::GenerateSplitEffect_Implementation(const FVector& SplitPos)
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData || !ShootWeaponData -> bIsSplit || ShootWeaponData -> SplitCount <= 0)
	{
		return;
	}
	
	//播放特效
	if (ShootWeaponData -> SplitFX)
	{
		UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(this,ShootWeaponData -> SplitFX,
		SplitPos,FRotator::ZeroRotator,ShootWeaponData -> SplitFXLifeTime);
	}
	
	//播放音效
	if (ShootWeaponData -> NeonBulletSplitSound)
	{
		UAkGameplayStatics::PostEventAtLocation(ShootWeaponData -> NeonBulletSplitSound,SplitPos,FRotator::ZeroRotator,this);
	}
}

void UNeonShootWeaponInstance::GenerateDamageMultiBoomEffect_Implementation(const FVector& BoomPos)
{
	if (ProjectileDefinitionClass)
	{
		if(const UProjectileDefinition* Definition = GetDefault<UProjectileDefinition>(ProjectileDefinitionClass))
		{
			if (const UProjectileFragment_Damage* DamageFragment =Cast<UProjectileFragment_Damage>(Definition -> FindFragmentByClass(UProjectileFragment_Damage::StaticClass())))
			{
				if (const UProjectileFragment_Explosion* ExplosionFragment =Cast<UProjectileFragment_Explosion>(Definition -> FindFragmentByClass(UProjectileFragment_Explosion::StaticClass())))
				{
					ExplosionFragment -> PlayExplodedEffect(GetPawn(),BoomPos,FRotator::ZeroRotator,DamageFragment);
				}
			}
		}
	}
}

void UNeonShootWeaponInstance::ServerBeginShootBullet()
{
	ServerShootBulletInner();
}

bool UNeonShootWeaponInstance::ShootBullet_Implementation()
{
	UWorld* World = GetWorld();
	if (!World) return false;
	
	bool ShootResult = ShootBulletInner();
	if (ShootResult)
	{
		OnceShootNotify();
		LastFireRealTime = World->GetRealTimeSeconds();
		LastFireGameTime = World -> GetTimeSeconds();
	}
	
	return ShootResult;
}