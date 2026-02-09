#include "NeonAIWeaponStateComponent.h"

#include "DataRegistrySubsystem.h"
#include "DrawDebugHelpers.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/LyraCharacter.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Item/ItemData.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonRocketWeaponInstance.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponDataAsset.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

// TAutoConsoleVariable<int32> CvarNeonAIShootWeaponDrawShootLine(
// 	TEXT("neon.ai.Weapon.DrawShootLine"), 
// 	0, 
// 	TEXT("关:0:开: > 0"),
// 	ECVF_Default
// );

void UNeonAIEquipmentConfig::ApplyConfig(AActor* InActor)
{
	if (!InActor)
	{
		return;
	}
	NEON_UE_LOG(this, LogNeonAIWeapon, Log, TEXT("&hs begin. WeaponHandleList_Dev: %s, ACEHandle_Dev: %s"), *WeaponHandleList_Dev.ToDebugString(), *ACEHandle_Dev.ToDebugString());

	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor))
	{
		AICharacter->WeaponHandleList_Dev = WeaponHandleList_Dev;
		AICharacter->ACEHandle_Dev = ACEHandle_Dev;
	}
	if (UNeonAIWeaponStateComponent* WeaponStateComponent = InActor->FindComponentByClass<UNeonAIWeaponStateComponent>())
	{
		
	}
}

void UNeonAIWeaponStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!EquipmentItemIDs.IsValidIndex(0) || EquipmentItemIDs[0] == nullptr)
	{
		return;
	}
	
	CreateWeaponInstance(EquipmentItemIDs[0]);
}

void UNeonAIWeaponStateComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UNeonAIWeaponStateComponent, Target); 
	DOREPLIFETIME(UNeonAIWeaponStateComponent, TargetPosition); 

	
}
void UNeonAIWeaponStateComponent::SendSimulateBulletArrayToClient_Implementation(
	const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets)
{

	if (!GetActiveEquipItemInstance())
	{
		return;
	}

	if (SimulateBullets.Num() <= 0) return;
	//change for turret
	ANeonCharacterBase* OwnerCharacter = GetPawn<ANeonCharacterBase>();

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(OwnerCharacter))
	{
		return;
	}

	ENetMode PlayerNetMode = OwnerCharacter->GetNetMode();
	if (PlayerNetMode == ENetMode::NM_DedicatedServer)
	{
		return ;
	}	
	
	StartSimulateBullet(SimulateBullets);
}

bool UNeonAIWeaponStateComponent::ShootOnce_Implementation(const FNeonAIShootTargetInfo& ShootTarget)
{
	if (!HasAuthority())
	{
		return false;
	}
	if (ShootOnceInner(ShootTarget))
	{
		return true;
	}
	
	return false;
}


FVector UNeonAIWeaponStateComponent::GetShootLocationOffset(FRotator CurRotator)
{
	if (RotateBaseOffset == FVector::ZeroVector && RotateResultOffset == FVector::ZeroVector)
	{
		return FVector::ZeroVector;
	}
	if (CurRotator != FRotator::ZeroRotator)
	{
		ShooterRotator = CurRotator;
	}
		

	const FVector RotatedBaseOffset = FRotator(0.f, ShooterRotator.Yaw, 0.f).RotateVector(RotateBaseOffset);



	if (WeaponFireOffset == FVector::ZeroVector)
	{
		if (GetActiveShowSkeletalMesh())
		{
			if (!GetActiveEquipItemInstance())
			{
				return FVector::ZeroVector;
			}
			UNeonShootWeaponInstance* ActiveShootWeapon = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
			if (!ActiveShootWeapon)
			{
				return FVector::ZeroVector;
			}
			UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ActiveShootWeapon->GetWeaponData());
			if (!ShootWeaponData)
			{
				return FVector::ZeroVector;
			}
			if (!GetActiveShowSkeletalMesh())
			{
				return FVector::ZeroVector;
			}
			WeaponFireOffset = GetActiveShowSkeletalMesh()->GetSocketLocation(ShootWeaponData->FireSocketName);
			WeaponFireOffset -= GetActiveShowSkeletalMesh()->GetComponentLocation();
		}
	}
	FVector RotatedResultOffset = FVector::ZeroVector;
	if (!bFireOnlyAddWeaponVector)
	{
		RotatedResultOffset = ShooterRotator.RotateVector(RotateResultOffset + WeaponFireOffset);
	}
	else
	{
		RotatedResultOffset = ShooterRotator.RotateVector(RotateResultOffset);
	}
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
	{
		if (GetPawn<ANeonCharacterBase>())
		{
			FVector Location = GetPawn<ANeonCharacterBase>()->GetActorLocation();
			DrawDebugSphere(GetWorld(), Location, 10.0, 5, FColor::Black, false, 5.0, 2.0f);

			
			DrawDebugLine(GetWorld(), GetPawn<ANeonCharacterBase>()->GetActorLocation(),
			              GetPawn<ANeonCharacterBase>()->GetActorLocation() + RotatedBaseOffset, FColor::Green, false,
			              5.0f, 0, 2.0f);

			DrawDebugLine(GetWorld(), RotatedBaseOffset + GetPawn<ANeonCharacterBase>()->GetActorLocation(),
			              RotatedBaseOffset + RotatedResultOffset + GetPawn<ANeonCharacterBase>()->GetActorLocation(),
			              FColor::Yellow, false, 5.0f, 0, 2.0f);
		}
	}
#endif

	return RotatedBaseOffset + RotatedResultOffset;
}

void UNeonAIWeaponStateComponent::OnRep_CacheAddSpareAmmo()
{
}


void UNeonAIWeaponStateComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (HasAuthority())
	{
		TickHandleWaitToHandleBullets(DeltaTime);
	}
}

bool UNeonAIWeaponStateComponent::ShootOnceInner(const FNeonAIShootTargetInfo& ShootTargetInfo)
{
	if (!ShootTargetInfo.IsValid())
	{
		return false;
	}

	UNeonShootWeaponInstance* ActiveShootWeapon = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ActiveShootWeapon)
	{
		return false;
	}

	NEON_UE_LOG(GetOwner(), LogNeonAIWeapon, Log, TEXT("%s %hs"), *GetNameSafe(GetOwner()), __FUNCTION__);

	// Temp逻辑
	if (ShootTargetInfo.ShootTarget.IsValid())
	{
		FNeonAIFireContext FireContext = MakeFireContext(ShootTargetInfo);
		FVector OutMuzzleLoc = FVector::ZeroVector;
		FVector OutAimDir = FVector::ZeroVector;
		bool bOutWillHit = false;
		ENeonAIFireHitArea OutArea = ENeonAIFireHitArea::Miss;
		FName OutBoneName;
		FVector OutIntendedPoint = FVector::ZeroVector;
		FHitResult OutActualHitResult;

		const bool bShootSuccess = UNeonAIFireBlueprintLibrary::ComputeBotFireSolution(this, FireContext, DefaultFireConfig, OutMuzzleLoc, OutAimDir, bOutWillHit, OutArea, OutBoneName, OutIntendedPoint, OutActualHitResult);

		if (bShootSuccess)
		{
			FNeonShootWeaponUploadSimulateBullet FireBullet;
			FireBullet.ShootStart = OutMuzzleLoc;
			FireBullet.ShootVelocity = OutAimDir * ActiveShootWeapon->GetBulletFireLaunchSpeed();
			FireBullet.ShootID = ShootID;
			FireBullet.HitDistance = -1.f;
			WaitToHandleBullets.Add(FireBullet);

			//ApplyShootDamage(OutMuzzleLoc, OutAimDir, OutArea, OutBoneName, OutActualHitResult);
			return true;
		}
	}
	else
	{
		// 攻击具体位置暂时未实现，不可用
		check(0);
	}
	return false;
}

FNeonAIFireContext UNeonAIWeaponStateComponent::MakeFireContext(const FNeonAIShootTargetInfo& ShootTargetInfo)
{
	FNeonAIFireContext FireContext;
	FireContext.Shooter = GetOwner();
	FireContext.ShotIndex = ShootID++;
	FireContext.FireTargetActor = ShootTargetInfo.ShootTarget.Get();
	FireContext.TargetVelocity = ShootTargetInfo.ShootTarget.IsValid() ? ShootTargetInfo.ShootTarget->GetVelocity() : FVector::ZeroVector;
	FireContext.WorldTimeSeconds = GetWorld()->GetTimeSeconds();
	UNeonShootWeaponInstance* ActiveShootWeapon = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (ensureAlways(ActiveShootWeapon))
	{
		UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ActiveShootWeapon->GetWeaponData());
		if (ensure(ShootWeaponData))
		{
			if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(ActiveShootWeapon->GetShowActor()))
			{
				if (USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh())
				{
					FireContext.WeaponMesh = WeaponMesh;
					FireContext.FireSocket = ShootWeaponData->FireSocketName;
				}
			}
		}
	}
	return FireContext;
}

void UNeonAIWeaponStateComponent::CreateWeaponInstance(TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition)
{
	if (!IsValid(ItemDefinition))
	{
		NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing ItemDefinition"));

		return;
	}
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner());
	if (!IsValid(Character))
	{
		NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing Character"));
		return;
	}
	ULyraEquipmentManagerComponent* EquipmentManagerComponent = Character->FindComponentByClass<
		ULyraEquipmentManagerComponent>();
	if (!IsValid(EquipmentManagerComponent))
	{
		NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing EquipmentManagerComponent"));
		return;
	}

	ULyraInventoryItemInstance* ItemInstance = NewObject<ULyraInventoryItemInstance>();
	//todo::这部分现在有点多余需要合并进ItemDefinition。
	ItemInstance->SetItemDef(ItemDefinition);
	for (ULyraInventoryItemFragment* Fragment : GetDefault<ULyraInventoryItemDefinition>(ItemDefinition)->Fragments)
	{
		if (Fragment != nullptr)
		{
			Fragment->OnInstanceCreated(ItemInstance);
		}
	}
	
	if (AController* CurController = Character->GetController())
	{
		if (ULyraQuickBarComponent* QuickBar = CurController->FindComponentByClass<ULyraQuickBarComponent>())
		{
			//需要集成到基类。
			QuickBar->AddItemToSlot(0, ItemInstance);
			ULyraEquipmentInstance* EquipInstance = EquipmentManagerComponent->GetBarEquipmentIntance(
				QuickBar, 0);
			if (EquipInstance)
			{
				if (Cast<UNeonRocketWeaponInstance>(EquipInstance))
				{
					//NewObject<UNeonProjectileComponent>(Character,UNeonProjectileComponent::StaticClass());
				}
				EquipmentManagerComponent->AIPushEquipment(ENeonEquipmentStackID::MainHand,
				                                               ENeonEquipmentStackSource::QuickBar,
				                                               QuickBar, 0, QuickBar->GetSlots()[0],
				                                               EquipInstance);
				EquipmentManagerComponent->ChangeWeaponToHandAndShow(EquipInstance);
			}
			else
			{
				NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing ULyraEquipmentInstance"));
			}
		}
		else
		{
			NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing BarComponent"));
		}
	}else
	{
		NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Error,TEXT("CreateWeaponInstance Missing Controller"));
	}
}

void UNeonAIWeaponStateComponent::ServerAddComponent_Implementation(TSubclassOf<UActorComponent> NewComponent)
{
	
}


FNeonAIShootTargetInfo UNeonAIWeaponStateComponent::GetShootTargetInfo() const
{
	FNeonAIShootTargetInfo ShootTargetInfo;
	if (Target)
	{
		ShootTargetInfo.ShootTarget = Target;
		bool bLocationSet = false;
		if (!TargetBoneNames.IsEmpty())
		{
			if (USkeletalMeshComponent* SMC = Target->GetComponentByClass<USkeletalMeshComponent>())
			{
				int32 RandomIndex = FMath::RandRange(0, TargetBoneNames.Num() - 1);
            
				FName TargetBoneName = TargetBoneNames[RandomIndex];
            
				ShootTargetInfo.ShootTargetLocation = SMC->GetSocketLocation(TargetBoneName);
				bLocationSet = true;
			}
		}

		if (!bLocationSet)
		{
			ShootTargetInfo.ShootTargetLocation = Target->GetActorLocation();
		}
	}
	else
	{
		ShootTargetInfo.ShootTargetLocation = TargetPosition;
	}
	return ShootTargetInfo;
}

void UNeonAIWeaponStateComponent::AddWaitToHandleBullets(FNeonShootWeaponUploadSimulateBullet& Bullet)
{
	WaitToHandleBullets.Add(Bullet);
}

void UNeonAIWeaponStateComponent::AddWaitToHandleSimulateBulletHits(FShootWeaponBulletUploadInfo& Bullet)
{
	WaitToHandleSimulateBulletHits.Add(Bullet);
}

void UNeonAIWeaponStateComponent::ApplyShootDamage(FWeaponHitInfoData& HitInfoData , const FHitResult& HitResult)
{
	if (HitResult.bBlockingHit)
	{
		UNeonShootWeaponInstance* ActiveShootWeapon = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
		if (ensureAlways(ActiveShootWeapon))
		{

			if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset =Cast<UNeonShootWeaponDataAsset>(ActiveShootWeapon->GetWeaponData()))
			{
				float WeaponDamage = ActiveShootWeapon->GetDamage();
				FNeonDamageContext DamageContext;
				DamageContext.DamageHitResult = HitResult;
				DamageContext.Instigator = GetOwner();
				DamageContext.DamageCauser = GetOwner();
				DamageContext.DamageCausersAddtional = ActiveShootWeapon;
				DamageContext.Damage = WeaponDamage;
				DamageContext.DamageTypeTag = ShootWeaponDataAsset->DamageTypeTag;
				DamageContext.CommonDamageInfo = ActiveShootWeapon->GetCommonDamageConfig();
				UNeonHitCommon::ApplyDamage(HitResult.GetActor(), DamageContext);
			}
		}
	}
}

void UNeonAIWeaponStateComponent::InteractReload()
{
	CacheAddSpareAmmo = PreAddSpareAmmo;
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		OnRep_CacheAddSpareAmmo();
	}
}

// void UNeonAIWeaponStateComponent::InteractReload_Implementation()
// {
// 	ULyraWeaponInstance* WeaponInstance= GetActiveEquipItemInstance();
// 	if (WeaponInstance == nullptr)
// 	{
// 		return;
// 	}
// 	UObject* Instigator = WeaponInstance->GetInstigator();
// 	if (Instigator == nullptr)
// 	{
// 		return;
// 	}
// 	ULyraInventoryItemInstance* InventoryItem = Cast<ULyraInventoryItemInstance>(Instigator);
// 	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
// 	if (!IsValid(GlobalSettings)) return;
// 	
// 	if ( InventoryItem != nullptr )
// 	{
// 		InventoryItem->AddStatTagStack(GlobalSettings->SpareAmmoTag,-PreAddSpareAmmo);
// 	}
// }

void UNeonAIWeaponStateComponent::TickHandleWaitToHandleBullets(const float DeltaTime)
{
	if (!HasAuthority())
	{
		return;
	}

	if (WaitToHandleBullets.Num() <= 0) return;
	SendSimulateBulletHitResultToClient(WaitToHandleSimulateBulletHits);
	SendSimulateBulletArrayToClient(WaitToHandleBullets);
	if (ANeonCharacterBase* Character = GetPawn<ANeonCharacterBase>())
	{
		Character -> ForceNetUpdate();
	}
	WaitToHandleBullets.Reset();
	WaitToHandleSimulateBulletHits.Reset();
}

AActor* UNeonAIWeaponStateComponent::GetDamageInstigator()
{
	if (ANeonCharacterBase* Character = GetPawn<ANeonCharacterBase>())
	{
		return Character->GetInstigator();
	}
	return Super::GetDamageInstigator();
}
