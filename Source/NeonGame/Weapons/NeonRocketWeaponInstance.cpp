// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonRocketWeaponInstance.h"

#include "DataRegistrySubsystem.h"
#include "DrawDebugHelpers.h"
#include "NeonEquipmentShowActor.h"
#include "NeonRocketDataAsset.h"
#include "NeonWeaponStateComponent.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "AI/Component/NeonAIWeaponStateComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

bool UNeonRocketWeaponInstance::ShootBulletInner()
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
	if (!Character || !Character->IsLocallyControlled())
	{
		return false;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}

	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent)
	{
		return false;
	}

	ShootID++;
	//如果是蓄力炮，通知服务器蓄力值
	if (ShootWeaponData -> bIsStockpile)
	{
		WeaponStateComponent -> NotifyWeaponFireStockpile(this,StockpileValue,ShootID);
	}

	FVector FirePos = FVector(0, 0, 0);
	FVector FireDir = FVector(0, 0, 0);
	float HitDistance = -1;
	GetShootBeginPosAndDir(Character, FirePos, FireDir, HitDistance);

	//temp原创武器demo，男枪后坐力
	if(ShootWeaponData->bIsMoveRecoil)
	{
		MoveRecoil(-FireDir);
	}
	
	if (UNeonProjectileComponent* GrenadeComp = Character->GetComponentByClass<UNeonProjectileComponent>())
	{
		FProjectileLaunchParams Params = FProjectileLaunchParams(FTransform(FireDir.Rotation(), FirePos), ShootWeaponData->GrenadeRegistryID, 0.f, this);
		Params.WeaponInstanceLeftBulletNum = GetLeftBulletNum();
		Params.ShootID = ShootID;
		GrenadeComp->PredictLaunchGrenade(Params);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

		if (CvarShootWeaponDrawBulletLine.GetValueOnGameThread() > 0)
		{
			FVector Start = FirePos;
			FVector FireDirection = FireDir.GetSafeNormal();
			float Length = 1000.f;
			FVector End = Start + FireDirection * Length;

			DrawDebugDirectionalArrow(GetWorld(), Start, End, 80.f, FColor::Red, false, 2.f, 0, 3.f);
			DrawDebugSphere(GetWorld(), Start, 12.f, 16, FColor::Green, false, 2.f);
			DrawDebugSphere(GetWorld(), End,   12.f, 16, FColor::Yellow, false, 2.f);
		}
#endif
	}

	return true;
}

bool UNeonRocketWeaponInstance::ShootBulletOnceInner(FNeonAIShootTargetInfo& ShootTargetInfo)
{

	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetPawn());
	if (!Character || !Character->IsLocallyControlled())
	{
		return false;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}

	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent)
	{
		return false;
	}
	UNeonAIWeaponStateComponent* AIWeaponStateComponent = Cast<UNeonAIWeaponStateComponent>(WeaponStateComponent);
	if (!AIWeaponStateComponent)
	{
		return false;
	}

	ShootID++;

	FVector StartLocation = FVector(0, 0, 0);
	FRotator FireRotator = AIWeaponStateComponent->GetShootRotator();
	FRotator ActorRotator = Character->GetActorRotation();
	FireRotator += ActorRotator;
	 if (AIWeaponStateComponent->GetShootLocationOffset() != FVector::ZeroVector)
	 {
		 StartLocation = Character->GetActorLocation() + AIWeaponStateComponent->GetShootLocationOffset();
	 }else if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		if (USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh())
		{
			StartLocation = WeaponMesh->GetSocketTransform(ShootWeaponData->FireSocketName).GetLocation();
		}
	}

	if (!ShootTargetInfo.IsValid())
	{
		if (!AIWeaponStateComponent->Target)
		{
			return false;
		}
		ShootTargetInfo =AIWeaponStateComponent->GetShootTargetInfo();
	}
	FVector EndLocation = ShootTargetInfo.ShootTargetLocation;
	if (!StartLocation.IsNearlyZero() && !EndLocation.IsNearlyZero())
	{
		float ShootAngle = FireRotator.Pitch;
		
		if (UNeonProjectileComponent* GrenadeComp = Character->GetComponentByClass<UNeonProjectileComponent>())
		{
			FTransform SpawnTransform;
			SpawnTransform.SetLocation(StartLocation);
			SpawnTransform.SetRotation(FQuat(FireRotator));

			float ShootSpeed = 0.f;
			//让投掷物那边给接口，不要在这个地方自己取
			const FProjectileData* ProjectileData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(
				ShootWeaponData->GrenadeRegistryID);
			if (AIWeaponStateComponent->GetProjectileMode() == ECalculateProjectileMode::FixedLaunchAngle)
			{
				 ShootSpeed = UNeonBlueprintFunctionLibrary::CalculateProjectileSpeed(
					StartLocation, EndLocation, ShootAngle, ProjectileData->GravityScale * 980);
				NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log,TEXT("%f"),ShootSpeed);
			}
			FProjectileLaunchParams Params = FProjectileLaunchParams(SpawnTransform,
			                                                         ShootWeaponData->GrenadeRegistryID,
			                                                         ShootSpeed,
			                                                         this);
			Params.WeaponInstanceLeftBulletNum = GetLeftBulletNum();
			Params.ShootID = ShootID;
			GrenadeComp->ServerLaunchGrenade(Params);
			if (ShootTargetInfo.ShootTarget.Get())
			{
				FString TargetName = ShootTargetInfo.ShootTarget->GetName();
				NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("[%s]Target: %s | AngleDeg: %f | "),*GetName(), 
					*TargetName, 
					FireRotator.Yaw);
			}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
			{
				float LineLength = 1000.0f; // 线的长度
				FVector EndLineLocation = StartLocation + FQuat(FireRotator).GetForwardVector() * LineLength; // 计算终点
				DrawDebugLine(
					GetWorld(), 
					StartLocation, 
					EndLineLocation,
					FColor::Red,
					false, 
					5.0f, 
					0, 
					5.0f 
				);
				DrawDebugSphere(GetWorld(), StartLocation, 50.f, 15, FColor::Red, false, 5.0f);
				DrawDebugSphere(GetWorld(), EndLocation, 50.f, 15, FColor::Green, false, 5.0f);
			}
#endif
			
		}
	}

	return true;
	
}

void UNeonRocketWeaponInstance::PlayFireEffectInner()
{
	Super::PlayFireEffectInner();

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
		if (!IsValid(ShootWeaponData->NeonFireMuzzleFlashFX))
		{
			return;
		}

		UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
			ShootWeaponData->ExhaustFX, WeaponMesh, ShootWeaponData->ExhaustSocketName,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset);
	}
}

void UNeonRocketWeaponInstance::UpdateAmmunitionBones(int32 CurrentLeftBulletNum)
{
	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor)
	{
		return;
	}

	USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
	if (!WeaponMesh)
	{
		return;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}
	EPhysBodyOp BodyOp = {};
	for (int32 i = 0; i < ShootWeaponData->AmmoBoneNames.Num(); i++)
	{
		if (i >= CurrentLeftBulletNum)
		{
			WeaponMesh->HideBoneByName(ShootWeaponData->AmmoBoneNames[i], BodyOp);
		}
		else
		{
			WeaponMesh->UnHideBoneByName(ShootWeaponData->AmmoBoneNames[i]);
		}
	}
	if (CurrentLeftBulletNum > 0)
	{
		WeaponMesh->UnHideBoneByName(ShootWeaponData->DisplayBoneName);
	}
	else
	{
		WeaponMesh->HideBoneByName(ShootWeaponData->DisplayBoneName, BodyOp);
	}
}

void UNeonRocketWeaponInstance::OnShoot()
{
	Super::OnShoot();
	ServerHandleBackblastEffect();
	if (ALyraCharacter* Pawn = Cast<ALyraCharacter>(GetPawn()))
	{
		if (Pawn -> GetLocalRole() != ROLE_SimulatedProxy)
		{
			UpdateAmmunitionBones(GetLeftBulletNum());
		}
	}
}

void UNeonRocketWeaponInstance::OnInstigatorSet()
{
	Super::OnInstigatorSet();
	UpdateAmmunitionBones(GetLeftBulletNum());
}

void UNeonRocketWeaponInstance::OnEquipped()
{
	Super::OnEquipped();
	UpdateAmmunitionBones(GetLeftBulletNum());
}

void UNeonRocketWeaponInstance::OnReloadStartInner()
{
	Super::OnReloadStartInner();

	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor)
	{
		return;
	}

	USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
	if (!WeaponMesh)
	{
		return;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}

	EPhysBodyOp BodyOp = {};
	for (int32 i = 0; i < ShootWeaponData->AmmoBoneNames.Num(); i++)
	{
		WeaponMesh->HideBoneByName(ShootWeaponData->AmmoBoneNames[i], BodyOp);
	}

	WeaponMesh->UnHideBoneByName(ShootWeaponData->DisplayBoneName);
}

void UNeonRocketWeaponInstance::OnReload(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum)
{
	Super::OnReload(ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum);

	UpdateAmmunitionBones(ServerNotifyLeftBulletNum);
}

void UNeonRocketWeaponInstance::ServerHandleBackblastEffect()
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn());
	if (!Character || !Character->HasAuthority())
	{
		return;
	}
	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor)
	{
		return;
	}

	USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
	if (!WeaponMesh)
	{
		return;
	}

	auto DA = BackblastDataAsset.LoadSynchronous();
	if (!DA)
	{
		return;
	}

	FVector BackblastLocation = WeaponMesh->GetSocketTransform(DA->BackblastSocketName).GetLocation();
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));
	TArray<AActor*> IgnoreActors;
	TArray<AActor*> OutActors;
	IgnoreActors.Add(Character);
	UKismetSystemLibrary::SphereOverlapActors(this, BackblastLocation, DA->BackblastRadius, ObjectTypes, ACharacter::StaticClass(), IgnoreActors, OutActors);

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (DA->bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), BackblastLocation, DA->BackblastRadius, 12, FColor::Red, false, 2.0f);
	}
#endif

	for (AActor* Actor : OutActors)
	{
		if (!Actor) continue;

		FHitResult HitResult;
		HitResult.Location = BackblastLocation;

		FNeonDamageContext DamageContext;
		DamageContext.Instigator = Character;
		DamageContext.DamageCauser = ShootWeaponActor;
		DamageContext.DamageHitResult = HitResult;
		DamageContext.DamageCausersAddtional = this;
		DamageContext.Damage = DA->BackblastDamage;
		DamageContext.DamageCauserExtendInfo.CauserOrigin = BackblastLocation;
		DamageContext.DamageCauserExtendInfo.DamageRadius = DA->BackblastRadius;
		DamageContext.CommonDamageInfo = DA->CommonDamageConfig;

		UNeonHitCommon::ApplyDamage(Actor, DamageContext);
	}
}

bool UNeonRocketWeaponInstance::ServerCheckStockpileIsCanShoot(int32 RocketShootID)
{
	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}

	if (!ShootWeaponData -> bIsStockpile)
	{
		return true;
	}

	float RocketStockpileValue = GetFireStockpileValue(RocketShootID);
	RemoveFireStockpileValue(RocketShootID);
	
	return RocketStockpileValue >= ShootWeaponData -> StockpileThroldValue;
}

void UNeonRocketWeaponInstance::RocketPerformShoot_Implementation(int32 CurrentLeftBulletNum)
{
	UpdateAmmunitionBones(CurrentLeftBulletNum);
}
