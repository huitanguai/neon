// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonProjectileBase.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "DataRegistrySubsystem.h"
#include "LyraLogChannels.h"
#include "Fragments/ProjectileFragment_Trail.h"
#include "NeonProjectileComponent.h"
#include "NeonProjectileMovementComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "StaticMeshResources.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMesh.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "AI/Character/NeonAICharacter.h"
#include "Audio/NeonMusicSubsystem.h"
#include "Character/LyraCharacter.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "Data/ProjectileDefinition.h"
#include "Fragments/ProjectileFragment_Damage.h"
#include "Fragments/ProjectileFragment_Detonation.h"
#include "Fragments/ProjectileFragment_JumpOnHit.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonBulletManager.h"
#include "Subsystem/NeonProjectileSubsystem.h"
#include "Tools/NeonLogSetting.h"

bool ANeonProjectileBase::bDebugTrace = false;

ANeonProjectileBase::ANeonProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	GrenadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));

	if (CollisionSphere)
	{
		RootComponent = CollisionSphere;
		CollisionSphere->SetSphereRadius(16.0f);
		CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
		CollisionSphere->SetCanEverAffectNavigation(false);
	}
	
	if (GrenadeMesh)
	{
		GrenadeMesh->SetupAttachment(CollisionSphere);
		GrenadeMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
		GrenadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GrenadeMesh->SetSimulatePhysics(false);
		GrenadeMesh->SetCanEverAffectNavigation(false);
		GrenadeMesh->SetNotifyRigidBodyCollision(true);
	}

	
	ProjectileMovement = CreateDefaultSubobject<UNeonProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetIsReplicated(false);
	ProjectileMovement->bAutoActivate = false;
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = 2500.0f;
	ProjectileMovement->MaxSpeed = 2500.0f;
	ProjectileMovement->bRotationFollowsVelocity = false;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.3f;
	ProjectileMovement->ProjectileGravityScale = 1.0f;

	SetReplicates(false);
	bAlwaysRelevant = true;
}

void ANeonProjectileBase::InitPerspective()
{
	if (ACharacter* Character = Cast<ACharacter>(GetInstigator()))
	{
		const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
		if (Character->IsLocallyControlled())
		{
			if (!Settings->FirstPersonEvent.IsNull())
			{
				UAkGameplayStatics::PostEvent(
					Settings->FirstPersonEvent.LoadSynchronous(),
					this,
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
					this,
					0,
					FOnAkPostEventCallback(),
					true
				);
			}
		}
	}
}

void ANeonProjectileBase::LaunchProjectile(const FProjectileLaunchParams& LaunchParams)
{
	float Velocity = ProjectileData.ThrowSpeed + LaunchParams.LaunchVelocity;
	CurrentSpinAngle = 0.f;
	SetActorEnableCollision(true);
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = ProjectileData.ThrowSpeed;
	ProjectileMovement->MaxSpeed = ProjectileData.MaxSpeed; // 投掷速度设有上限
	ProjectileMovement->Velocity = GetActorForwardVector() * Velocity;
	ProjectileMovement->Bounciness = ProjectileData.Restitution;
	ProjectileMovement->Friction = ProjectileData.FrictionCoefficient;
	ProjectileMovement->ProjectileGravityScale = ProjectileData.GravityScale;
	CollisionSphere->SetSphereRadius(ProjectileData.SphereRadius);
	bShouldSimulateRotation = true;
	InitialBaseRotation = GetActorForwardVector().Rotation();
	ImpactCount = 0;
	bDetonate = false;
	bActive = true;
	if (GrenadeMesh && GrenadeMesh->GetStaticMesh())
	{
		FVector Pivot = GrenadeMesh->GetStaticMesh()->GetBounds().Origin;
		FBox BoundingBox = GrenadeMesh->GetStaticMesh()->GetBoundingBox();
		FVector RelativeLocation = BoundingBox.GetCenter() - Pivot;
		GrenadeMesh->SetRelativeLocation(RelativeLocation);
	}
	
	InitPerspective();

	if (LaunchParams.LaunchGravityOverride >= 0.f)
	{
		ProjectileMovement->ProjectileGravityScale = LaunchParams.LaunchGravityOverride / 980.f;
	}

	// 调用所有Fragment的OnGrenadeLaunched方法
	for (UProjectileFragment* Fragment : InstancedFragments)
	{
		if (Fragment)
		{
			Fragment->OnProjectileLaunched(this, LaunchParams);
		}
	}

	ProjectileMovement->Activate(true);

	//初始化位置
	LastLocation = GetActorLocation();
	CurDistance = 0;
}

void ANeonProjectileBase::SetCustomData(const FDataRegistryId& RegistryId, const FProjectileDataLoadedDelegate& OnDataLoaded)
{
	if (!RegistryId.IsValid() || bIsLoadingData)
	{
		OnDataLoaded.ExecuteIfBound(false);
		return;
	}

	UDataRegistrySubsystem* Registry = UDataRegistrySubsystem::Get();
	if (!Registry)
	{
		OnDataLoaded.ExecuteIfBound(false);
		return;
	}

	bIsLoadingData = true;

	const uint8* ItemMemory = nullptr;
	const UScriptStruct* ItemStruct = nullptr;
	FDataRegistryCacheGetResult Result = Registry->GetCachedItemRaw(ItemMemory, ItemStruct, RegistryId);
	ProjectileRegistryId = RegistryId;
	if (Result.WasFound() && ItemMemory)
	{
		const FProjectileData* Data = reinterpret_cast<const FProjectileData*>(ItemMemory);
		ApplyProjectileData(Data, RegistryId);
		bIsLoadingData = false;
		OnDataLoaded.ExecuteIfBound(true);
	}
	else
	{
		bool bIsValid = Registry->AcquireItem(RegistryId,
		                      FDataRegistryItemAcquiredCallback::CreateUObject(
			                      this, &ANeonProjectileBase::OnProjectileDataAcquired, OnDataLoaded));
		if (!bIsValid)
		{
			OnDataLoaded.ExecuteIfBound(false);
		}
	}
}

void ANeonProjectileBase::OnProjectileDataAcquired(const FDataRegistryAcquireResult& Result,
                                             FProjectileDataLoadedDelegate OnDataLoaded)
{
	bIsLoadingData = false;

	if (Result.Status == EDataRegistryAcquireStatus::AcquireFinished && Result.ItemMemory)
	{
		const FProjectileData* Data = reinterpret_cast<const FProjectileData*>(Result.ItemMemory);
		ApplyProjectileData(Data, Result.ItemId);
		OnDataLoaded.ExecuteIfBound(true);
	}
	else
	{
		OnDataLoaded.ExecuteIfBound(false);
	}
}

void ANeonProjectileBase::ApplyProjectileData(const FProjectileData* Data, const FDataRegistryId& RegistryId)
{
	if (!Data)
	{
		return;
	}

	ProjectileData = *Data;

	if (!Data->GrenadeMesh.IsNull())
	{
		if (auto Mesh = ProjectileData.GrenadeMesh.LoadSynchronous())
		{
			GrenadeMesh->SetStaticMesh(Mesh);
			if (ProjectileData.bUseMeshScale)
			{
				GrenadeMesh->SetWorldScale3D(ProjectileData.MeshScale);
			}
		}
	}
	else
	{
		GrenadeMesh->SetStaticMesh(nullptr);
	}
}

void ANeonProjectileBase::ActivateProjectile()
{
	CurJumpCount = 0;
	if (CollisionSphere)
	{
		CollisionSphere->ClearMoveIgnoreActors();
	}
	ResetAttachment();
	SetActorTickEnabled(true);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	if (ProjectileMovement)
	{
		ProjectileMovement->SetComponentTickEnabled(true); // 开启组件 Tick
		ProjectileMovement->Activate(true);                 // 启动运动
	}
	SetProjectileCollisionProfileName(TEXT("Projectile"));

}

void ANeonProjectileBase::DeactivateProjectile()
{
	SetShouldReturnPhysicalMaterial(false);
	SetActorEnableCollision(false);
	if (ProjectileMovement)
	{
		ProjectileMovement->StopMovementImmediately();      // 停止物理速度
		ProjectileMovement->Deactivate();                   // 禁用运动
		ProjectileMovement->SetComponentTickEnabled(false); // 禁用组件 Tick
	}
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	SetActive(false);
	ResetProjectileGuid();
	SetActorScale3D(FVector::OneVector); //重置Scale 初始传Scale
	CurJumpCount = 0;
	if (CollisionSphere)
	{
		CollisionSphere->ClearMoveIgnoreActors();
	}
}

void ANeonProjectileBase::ResetAttachment()
{
	if (RootComponent && RootComponent->GetAttachParent())
	{
		// NEON_UE_LOG(this, LogNeonProjectile, Warning, TEXT(" %p %s : ANeonGrenadeBase::ResetAttachment Detaching from %s"),this,*GetName(),*RootComponent->GetAttachParent()->GetName());
		RootComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}
}

void ANeonProjectileBase::SetProjectileIgnoreActorWhenMoving(AActor* Actor, bool bShouldIgnore)
{
	if (CollisionSphere)
	{
		CollisionSphere->IgnoreActorWhenMoving(Actor, bShouldIgnore);
	}
}

void ANeonProjectileBase::SetProjectileCollisionProfileName(FName InCollisionProfileName, bool bUpdateOverlaps)
{
	if (CollisionSphere)
	{
		CollisionSphere->SetCollisionProfileName(InCollisionProfileName, bUpdateOverlaps);
	}
}

FName ANeonProjectileBase::GetProjectileCollisionProfileName() const
{
	if (CollisionSphere)
	{
		return CollisionSphere->GetCollisionProfileName();
	}
	return NAME_None;
}

void ANeonProjectileBase::NotifyJumpProjectile(bool bBlock) const
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	bool bIsClientOrStandalone = UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this);
	if (OwnerCharacter && OwnerCharacter->IsLocallyControlled() && bIsClientOrStandalone)
	{
		if (UNeonWeaponStateComponent* NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(OwnerCharacter))
		{
			NeonWeaponStateComponent->OnProjectileJumpAction(bBlock);
		}
	}
}

void ANeonProjectileBase::BeginPlay()
{
	Super::BeginPlay();
	if (ProjectileMovement)
	{
		ProjectileMovement->Deactivate();
		ProjectileMovement->OnProjectileStop.AddUniqueDynamic(this, &ANeonProjectileBase::OnProjectileStop);
		ProjectileMovement->OnProjectileBounce.AddUniqueDynamic(this, &ANeonProjectileBase::OnProjectileBounce);
	}
}

void ANeonProjectileBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (WhizzSoundPlayingID != AK_INVALID_PLAYING_ID)
	{
		UNeonBlueprintFunctionLibrary::StopSoundEvent(WhizzSoundPlayingID);
		WhizzSoundPlayingID = AK_INVALID_PLAYING_ID;
	}
}

void ANeonProjectileBase::RotationSimulate(float DeltaTime)
{
	if (GetRootComponent() && bActive && ProjectileMovement && bShouldSimulateRotation)
	{
		FVector Velocity = ProjectileMovement->Velocity;
		FRotator FinalRotation = FRotator::ZeroRotator;

		if (!Velocity.IsNearlyZero(ProjectileMovement->InitialSpeed * .1f))
		{
			switch (ProjectileData.RotationMode)
			{
			case EGrenadeRotationMode::AlignWithVelocity:
				{
					FVector Direction = Velocity.GetSafeNormal();
					switch (ProjectileData.ForwardAxis)
					{
					case EGrenadeForwardAxis::Forward_X:
						FinalRotation = Direction.Rotation();
						break;
					case EGrenadeForwardAxis::Forward_Y:
						{
							FMatrix YMatrix = FRotationMatrix::MakeFromY(Direction);
							FinalRotation = YMatrix.Rotator();
						}
						break;
					case EGrenadeForwardAxis::Forward_Z:
						{
							FMatrix ZMatrix = FRotationMatrix::MakeFromZ(Direction);
							FinalRotation = ZMatrix.Rotator();
						}
						break;
					}
					break;
				}

			case EGrenadeRotationMode::FreeRotation:
				{
					float CurrentRotationRate = ProjectileData.RotationRate;

					if (ProjectileData.ForwardAxis == EGrenadeForwardAxis::Forward_X)
					{
						float Speed = Velocity.Size();
						if (Speed < (ProjectileMovement->InitialSpeed * .5f))
						{
							CurrentRotationRate *= .5f;
						}
					}

					if (ProjectileData.RotationDirection == EGrenadeRotationDirection::Clockwise)
					{
						CurrentSpinAngle -= CurrentRotationRate * DeltaTime;
					}
					else
					{
						CurrentSpinAngle += CurrentRotationRate * DeltaTime;
					}

					FRotator SpinRotation;
					switch (ProjectileData.ForwardAxis)
					{
					case EGrenadeForwardAxis::Forward_X:
						SpinRotation = FRotator(CurrentSpinAngle, 0.0f, 0.0f);
						break;
					case EGrenadeForwardAxis::Forward_Y:
						SpinRotation = FRotator(0.0f, CurrentSpinAngle, 0.0f);
						break;
					case EGrenadeForwardAxis::Forward_Z:
						SpinRotation = FRotator(0.0f, 0.0f, CurrentSpinAngle);
						break;
					}

					FinalRotation = InitialBaseRotation + SpinRotation;
					break;
				}

			default:
				FinalRotation = GetRootComponent()->GetComponentRotation();
				break;
			}
		}
		else
		{
			if (ProjectileData.RotationMode == EGrenadeRotationMode::FreeRotation &&
				ProjectileData.ForwardAxis == EGrenadeForwardAxis::Forward_X)
			{
				float TotalAngle = InitialBaseRotation.Pitch + CurrentSpinAngle;
				float NormalizedAngle = FMath::Fmod(TotalAngle, 360.0f);
				if (NormalizedAngle < 0)
					NormalizedAngle += 360.0f;

				float TargetAngle = FMath::RoundToFloat(NormalizedAngle / 90.0f) * 90.0f;

				if (FMath::Fmod(TargetAngle, 180.0f) == 0.0f)
				{
					if (ProjectileData.RotationDirection == EGrenadeRotationDirection::Clockwise)
					{
						TargetAngle -= 90.0f;
					}
					else
					{
						TargetAngle += 90.0f;
					}
				}

				float TargetSpinAngle = TargetAngle - InitialBaseRotation.Pitch;

				float AngleDifference = TargetSpinAngle - CurrentSpinAngle;
				if (AngleDifference > 180.0f)
				{
					TargetSpinAngle -= 360.0f;
				}
				else if (AngleDifference < -180.0f)
				{
					TargetSpinAngle += 360.0f;
				}

				CurrentSpinAngle = FMath::FInterpTo(
					CurrentSpinAngle,
					TargetSpinAngle,
					DeltaTime,
					30.0f
				);

				FRotator SpinRotation = FRotator(CurrentSpinAngle, 0.0f, 0.0f);
				FinalRotation = InitialBaseRotation + SpinRotation;
			}
			else
			{
				FinalRotation = GetRootComponent()->GetComponentRotation();
			}
		}
		GetRootComponent()->SetWorldRotation(FinalRotation);
	}
}

void ANeonProjectileBase::AccumulateDistance()
{
	for (UProjectileFragment* Fragment : InstancedFragments)
	{
		if (Fragment)
		{
			if (UProjectileFragment_Detonation* Fragment_Detonation = Cast<UProjectileFragment_Detonation>(Fragment))
			{
				if (Fragment_Detonation->DetonationType != EGrenadeDetonationType::Distance)
				{
					break;
				}
				CurDistance +=(GetActorLocation()-LastLocation).Length();
				//NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("Distance : %f"), CurDistance);
				LastLocation = GetActorLocation();
				//DrawDebugSphere(GetWorld(), GetActorLocation(), 100, 12, FColor::Red, false, 1.f);

			}
		}
	}

}

float ANeonProjectileBase::GetFlyDistance() const
{
	return  CurDistance;
}

void ANeonProjectileBase::SetShouldReturnPhysicalMaterial(bool bInShouldReturnPhysicalMaterial)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	
	if (CollisionSphere)
	{
		bool bReturnMaterialOnMove = CollisionSphere->bReturnMaterialOnMove;
		if (bReturnMaterialOnMove != bInShouldReturnPhysicalMaterial)
		{
			CollisionSphere->bReturnMaterialOnMove = bInShouldReturnPhysicalMaterial;
		}
	}
}

void ANeonProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bActive) return;
	
	RotationSimulate(DeltaTime);

	AccumulateDistance();
	
	// 调用所有Fragment的OnGrenadeTick方法
	if (bActive && !bDetonate)
	{
		for (UProjectileFragment* Fragment : InstancedFragments)
		{
			if (Fragment)
			{
				Fragment->OnProjectileTick(this, DeltaTime);
			}
		}
	}
}

void ANeonProjectileBase::BeginDestroy()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DetonationTimerHandle);
		World->GetTimerManager().ClearTimer(FallbackTimerHandle);

		if (ProjectileMovement)
		{
			ProjectileMovement->OnProjectileStop.RemoveDynamic(this, &ANeonProjectileBase::OnProjectileStop);
		}
	}
	Super::BeginDestroy();
}

void ANeonProjectileBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void ANeonProjectileBase::OnProjectileStop(const FHitResult& HitResult)
{
	TArray<UProjectileFragment*> Fragments = InstancedFragments;
	for (UProjectileFragment* Fragment : Fragments)
	{
		if (IsValid(Fragment))
		{
			Fragment->OnProjectileStop(this, HitResult);
		}
	}
}

void ANeonProjectileBase::OnProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("OnProjectileBounce %p Grenade: %s, Bounced, hit %s, with net mode %i  bDetonate %d"), this, *GetNameSafe(this), *GetNameSafe(ImpactResult.GetActor()), GetNetMode(),bDetonate);
	if (bDetonate)
	{
		return;
	}

	if (bool bIsClientOrStandalone = UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		if (auto DamageFragment = FindProjectileFragmentByClass<UProjectileFragment_Damage>())
		{
			if (IsValid(DamageFragment->SurfaceImpactEffectTable))
			{
				if (UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>())
				{
					ProjectileSystem->PlayImpactEffects(GetWorld(), ImpactResult, DamageFragment->SurfaceImpactEffectTable);
				}
			}
		}
	}

	TArray<UProjectileFragment*> Fragments = InstancedFragments;
	for (UProjectileFragment* Fragment : Fragments)
	{
		if (IsValid(Fragment))
		{
			Fragment->OnProjectileBounce(this, ImpactResult);
		}
	}
	// OnBounce.Broadcast(this, ImpactResult, ImpactVelocity);
	// NEON_UE_LOG(this, LogLyra, Log, TEXT("%p Grenade: %s, Bounced, hit %s, with net mode %i"), this, *GetNameSafe(this), *GetNameSafe(ImpactResult.GetActor()), GetNetMode());
}

void ANeonProjectileBase::OnTrailTimerComplete()
{
	bActive = false;
	if (TrailNiagaraComponent)
	{
		TrailNiagaraComponent->Deactivate();
		TrailNiagaraComponent->SetAutoDestroy(true);
	}
}

void ANeonProjectileBase::RecycleProjectile()
{
	if (UNeonProjectileSubsystem* GrenadeSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>())
	{
		GrenadeSystem->RecycleProjectile(this);
	}
}

void ANeonProjectileBase::InternalDetonate(EGrenadeDetonationType DetonationType, FHitResult HitResult)
{
	Detonate(DetonationType, HitResult);
}

void ANeonProjectileBase::DetonateEffect()
{
	if (ACharacter* Character = Cast<ACharacter>(GetInstigator()))
	{
		if (Character->GetCapsuleComponent())
		{
			Character->GetCapsuleComponent()->IgnoreActorWhenMoving(this, false);
		}
		if (Character->GetMesh())
		{
			Character->GetMesh()->IgnoreActorWhenMoving(this, false);
		}
		CollisionSphere->IgnoreActorWhenMoving(Character, false);
	}

	ProjectileMovement->Deactivate();

	// 兜底逻辑
	CleanAllNiagaraComponents();
}

void ANeonProjectileBase::Detonate(EGrenadeDetonationType DetonationType, const FHitResult& HitResult)
{
	// NEON_UE_LOG(this, LogLyra, Log, TEXT("%p Grenade: %s, Exploded, with net mode %i"), this, *GetNameSafe(this), GetNetMode());

	if (!bDetonate)
	{
		bDetonate = true;

		//服务器统计武器命中率上报
		if (WeaponInstance.Get())
		{
			if (auto Character = Cast<ALyraCharacter>(GetOwner()))
			{
				if (Character->GetLocalRole() == ROLE_Authority)
				{
					if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(HitResult.GetActor()))
					{
						WeaponInstance->ReportHitShoot(1);
					}
				}
			}
		}

		// 投掷物爆炸事件回调
		OnExploded.Broadcast(this, GetActorLocation(), GetActorRotation(), DetonationType, HitResult);

		// 调用所有Fragment的OnGrenadeExploded方法
		bool bHasTrailFragment = false;

		for (UProjectileFragment* Fragment : InstancedFragments)
		{
			if (Fragment)
			{
				if (Fragment->IsA<UProjectileFragment_Trail>())
				{
					bHasTrailFragment = true;
				}
				Fragment->OnProjectileExploded(this, GetActorLocation(), GetActorRotation(), DetonationType, HitResult);
			}
		}

		// 爆炸特效
		DetonateEffect();
		GetWorld()->GetTimerManager().ClearTimer(DetonationTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(FallbackTimerHandle);
		ProjectileMovement->Deactivate();
		GrenadeMesh->SetHiddenInGame(true);
		SetActorEnableCollision(false);
		if (DetonationType == EGrenadeDetonationType::Impact)
		{
			ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwner());

			if (OwnerCharacter)
			{
				if (UNeonWeaponStateComponent* NeonWeaponStateComponent =
					UNeonWeaponStateComponent::FindWeaponStateComponent(OwnerCharacter))
				{
					UNeonBlueprintFunctionLibrary::NeonShootWeaponHitNotify(NeonWeaponStateComponent, WeaponInstance.Get(), HitResult.GetActor());
				}
			}
		}

		if (bDebugTrace)
		{
			float Distance = (Owner->GetActorLocation() - GetActorLocation()).Size2D() / 100;
			// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("爆炸距离: %f米"), Distance);
		}

		// 伤害逻辑已移动到Fragment中，不再需要在这里处理
		WeaponInstance = nullptr;

		// 如果没有轨迹Fragment，则直接设置为非活动状态
		if (!bHasTrailFragment)
		{
			RecycleProjectile();
		}
	}
}

#if !UE_BUILD_SHIPPING
FAutoConsoleCommand ANeonProjectileBase::DebugTraceCommand(
	TEXT("Grenade.DebugTrace"),
	TEXT("Enable/Disable grenade trace debug visualization (0=off, 1=on)"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&ANeonProjectileBase::ToggleDebugTrace)
);

void ANeonProjectileBase::ToggleDebugTrace(const TArray<FString>& Args)
{
	if (Args.Num() > 0)
	{
		bDebugTrace = FCString::Atoi(*Args[0]) != 0;
		// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("Grenade Trace Debug: %s"), bDebugTrace ? TEXT("Enabled") : TEXT("Disabled"));
	}
}
#endif

void ANeonProjectileBase::CleanAllNiagaraComponents()
{
	// 获取所有 Niagara 组件
	TArray<UNiagaraComponent*> NiagaraComponents;
	GetComponents(NiagaraComponents);
	for (UNiagaraComponent* NiagaraComp : NiagaraComponents)
	{
		// 清除拖尾之外的其余特效组件
		if (NiagaraComp && NiagaraComp != TrailNiagaraComponent)
		{
			NiagaraComp->DestroyComponent();
		}
	}
}

void ANeonProjectileBase::SetProjectileDefinition(TSubclassOf<UProjectileDefinition> InProjectileDefinition)
{
	ProjectileDefinitionClass = InProjectileDefinition;
	ApplyProjectileDefinition();
}

void ANeonProjectileBase::ApplyProjectileDefinition()
{
	if (!ProjectileDefinitionClass)
	{
		return;
	}

	const UProjectileDefinition* Definition = GetDefault<UProjectileDefinition>(ProjectileDefinitionClass);
	InstancedFragments.Empty();
	bool bReturnMaterialOnMove = false;
	for (UProjectileFragment* Fragment : Definition->Fragments)
	{
		if (Fragment)
		{
			if (Fragment->IsA<UProjectileFragment_JumpOnHit>())
			{
				InstancedFragments.Insert(Fragment, 0);
			}
			else
			{
				InstancedFragments.Add(Fragment);
			}
			
			if (const UProjectileFragment_Damage* DamageFragment = Cast<UProjectileFragment_Damage>(Fragment))
			{
				bReturnMaterialOnMove = DamageFragment->GetHasHit();
			}
		}
	}

	if (bReturnMaterialOnMove)
	{
		SetShouldReturnPhysicalMaterial(true);
	}
}

void ANeonProjectileBase::StartDetonationTimer(float Delay, EGrenadeDetonationType DetonationType,
                                               const FHitResult& HitResult)
{
	if (!GetWorld()) return;
	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &ANeonProjectileBase::InternalDetonate, DetonationType, HitResult);
	GetWorld()->GetTimerManager().SetTimer(DetonationTimerHandle, TimerDelegate, Delay, false);
}

void ANeonProjectileBase::StartFallbackTimer()
{
	if (!GetWorld())
	{
		return;
	}

	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &ANeonProjectileBase::InternalDetonate, EGrenadeDetonationType::Timer, FHitResult());
	GetWorld()->GetTimerManager().SetTimer(FallbackTimerHandle, TimerDelegate, 15.0f, false);
}
