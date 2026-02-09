// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonLaserShootWeaponInstance.h"
#include "Particles/ParticleSystemComponent.h"
#include "NeonShootLaserWeaponDataAsset.h"
#include "NiagaraComponent.h"
#include "Animation/NeonAnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

void UNeonLaserShootWeaponInstance::OnStartFire()
{
	Super::OnStartFire();
}

void UNeonLaserShootWeaponInstance::OnStopFire()
{
	Super::OnStopFire();
	ReleaseLaserFX();
}

void UNeonLaserShootWeaponInstance::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateContinueLaserFX(DeltaSeconds);
}

void UNeonLaserShootWeaponInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_SimulatedOnly;
	SharedParams.RepNotifyCondition = ELifetimeRepNotifyCondition::REPNOTIFY_Always;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, LaserEndLocation, SharedParams);
}

void UNeonLaserShootWeaponInstance::SetLaserEndLocation(FVector& Location)
{
	if (!LaserEndLocation.Equals(Location,0.01))
	{
		LaserEndLocation = Location;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,LaserEndLocation,this);
	}
}

void UNeonLaserShootWeaponInstance::SegementFireLastShootInner()
{
	Super::SegementFireLastShootInner();
	UNeonShootLaserWeaponDataAsset* ShootLaserWeaponDataAsset =Cast<UNeonShootLaserWeaponDataAsset>(GetWeaponData());
	if (!ShootLaserWeaponDataAsset) return;

	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (!Mesh) return;
	UNeonAnimInstance* AnimInstance = Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;
	
	UNeonBlueprintFunctionLibrary::StopSoundEvent(ContinueLaserSoundID);
	if (ShootLaserWeaponDataAsset -> ContinueLaserFinalShootSoundEvent)
	{
		PostWeaponSoundEvent(ShootLaserWeaponDataAsset->ContinueLaserFinalShootSoundEvent);
	}

	if (UAnimMontage* FinalShootMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::SegmentFireLastShoot))
	{
		AnimInstance->Montage_Play(FinalShootMontage, 1.0f,
								   EMontagePlayReturnType::MontageLength, 0.0f, true);
	}
}

void UNeonLaserShootWeaponInstance::UpdateLaserEndLocation_Implementation(FVector& Location)
{
	UNeonShootLaserWeaponDataAsset* ShootLaserWeaponDataAsset =Cast<UNeonShootLaserWeaponDataAsset>(GetWeaponData());
	if (!ShootLaserWeaponDataAsset) return;
	
	if (IsValid(ContinueLaserFX))
	{
		if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(ContinueLaserFX))
		{
			Niagara->SetVariableVec3(ShootLaserWeaponDataAsset->DelayTraceLaserTailFXEndParamName,
									 Location);
		}
	}
}

void UNeonLaserShootWeaponInstance::CreateLaser_Implementation()
{
	USkeletalMeshComponent* ShowMesh = GetShowMeshComponent();
	if (!ShowMesh) return;
	
	UNeonShootLaserWeaponDataAsset* ShootLaserWeaponDataAsset =Cast<UNeonShootLaserWeaponDataAsset>(GetWeaponData());
	if (!ShootLaserWeaponDataAsset) return;
	
	if (bIsStartFire && !IsValid(ContinueLaserFX))
	{
		//Create
		ContinueLaserFX =  UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(ShootLaserWeaponDataAsset -> ContinueLaserFX, ShowMesh,
			ShootLaserWeaponDataAsset->FireSocketName,ShootLaserWeaponDataAsset->ContinueLaserFXOffset,
			FRotator::ZeroRotator, EAttachLocation::Type::KeepRelativeOffset,false);

		ContinueLaserSoundID = PostWeaponSoundEvent(ShootLaserWeaponDataAsset->ContinueLaserSoundEvent);

		FVector StartLocation = ShowMesh -> GetSocketLocation(ShootLaserWeaponDataAsset->FireSocketName);
		UpdateLaserEndLocation(StartLocation);
	}
}

void UNeonLaserShootWeaponInstance::OnRep_LaserEndLocation_Implementation()
{
	UpdateLaserEndLocation(LaserEndLocation);
}

void UNeonLaserShootWeaponInstance::UpLoadLaserEndLocationToServer_Implementation(FVector EndLocation)
{
	SetLaserEndLocation(EndLocation);
}

void UNeonLaserShootWeaponInstance::ReleaseLaserFX_Implementation()
{
	UNeonShootLaserWeaponDataAsset* ShootLaserWeaponDataAsset =Cast<UNeonShootLaserWeaponDataAsset>(GetWeaponData());
	if (!ShootLaserWeaponDataAsset) return;
	
	if (IsValid(ContinueLaserFX))
	{
		FDetachmentTransformRules DetachmentRules(EDetachmentRule::KeepWorld, true);
		ContinueLaserFX->DetachFromComponent(DetachmentRules);

		UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(ContinueLaserFX,ShootLaserWeaponDataAsset -> ContinueLaserReleaseDelayTime);
	}

	ContinueLaserFX = nullptr;

	UNeonBlueprintFunctionLibrary::StopSoundEvent(ContinueLaserSoundID);
}

void UNeonLaserShootWeaponInstance::UpdateContinueLaserFX_Implementation(float DeltaSeconds)
{
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	
	//纯DS不用更新
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(Owner))
	{
		return;
	}
	
	UNeonShootLaserWeaponDataAsset* ShootLaserWeaponDataAsset =Cast<UNeonShootLaserWeaponDataAsset>(GetWeaponData());
	if (!ShootLaserWeaponDataAsset) return;

	if (!ShootLaserWeaponDataAsset -> ContinueLaserFX) return;

	CreateLaser();

	if (!bIsStartFire && IsValid(ContinueLaserFX))
	{
		ReleaseLaserFX();
	}

	//tick仅仅刷新主端
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		return;
	}
	
	if (IsValid(ContinueLaserFX))
	{
		FVector FirePos = FVector(0, 0, 0);
		FVector FireDir = FVector(0, 0, 0);
		float HitDistance = -1;
		GetShootBeginPosAndDir(Owner, FirePos, FireDir, HitDistance);

		FHitResult HitResult;
		TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore = GetShootWeaponIgnoreActors(Owner);
		UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
			this, FirePos, FirePos + ShootLaserWeaponDataAsset ->BulletMaxFlyDistance * FireDir,
			1.0f, false, HitResult, ActorsToIgnore);
		FVector EndLocation = FVector::ZeroVector;
		if (HitResult.bBlockingHit)
		{
			EndLocation = HitResult.Location;
		}
		else
		{
			EndLocation = FirePos + ShootLaserWeaponDataAsset ->BulletMaxFlyDistance * FireDir;
		}
		
		UpdateLaserEndLocation(EndLocation);

		UpLoadTimer -= DeltaSeconds;
		if (UpLoadTimer <= 0.f)
		{
			UpLoadTimer = ShootLaserWeaponDataAsset -> ContinueLaserFXLocationUploadFor3PInterval;
			UpLoadLaserEndLocationToServer(EndLocation);
		}
	}
}
