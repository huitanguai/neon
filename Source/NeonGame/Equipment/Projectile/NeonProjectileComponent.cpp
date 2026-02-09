// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonProjectileComponent.h"
#include "DataRegistrySubsystem.h"
#include "NeonProjectileBase.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/PreviewEffectComponent.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/NeonAbilityPreviewTypes.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Subsystem/NeonProjectileSubsystem.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Fragments/ProjectileFragment_Explosion.h"
#include "Fragments/ProjectileFragment_Nuke.h"
#include "Fragments/ProjectileFragment_Damage.h"
#include "LyraLogChannels.h"
#include "Data/ProjectileDefinition.h"
#include "Weapons/NeonRocketWeaponInstance.h"
#include "Equipment/Projectile/NeonReplicatedProjectile.h"
#include "Fragments/ProjectileFragment_ExplosionWarning.h"
#include "Fragments/Replicated/ProjectileFragment_Replicated.h"
#include "Item/ItemData.h"


UNeonProjectileComponent::UNeonProjectileComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer), RealtimeVelocity(0), PreviousOpacity(0), AccumulatedAngle(0)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UNeonProjectileComponent::OwnerIsLocallyControlled() const
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		return Pawn->IsLocallyControlled(); 
	}

	return false;
}

void UNeonProjectileComponent::OnCharacterDeathStart()
{
	StopPathPreviewEffect();
	InitData();
	ICharacterCompHookInterface::OnCharacterDeathStart();
}

void UNeonProjectileComponent::OnCharacterDeathFinished()
{
	ICharacterCompHookInterface::OnCharacterDeathFinished();
}

void UNeonProjectileComponent::OnCharacterRespawn()
{
	InitData();
	ICharacterCompHookInterface::OnCharacterRespawn();
}

void UNeonProjectileComponent::LaunchProjectileImplement(const FProjectileLaunchParams& LaunchParams, ANeonProjectileBase* TargetProjectile)
{
	if (!TargetProjectile)
	{
		UE_LOG(LogNeonGrenade, Warning, TEXT("LaunchProjectileImplement: No available grenade in pool"));
		return;
	}

	TargetProjectile->SetActorTransform(LaunchParams.SpawnTransform);
	TargetProjectile->GrenadeMesh->SetHiddenInGame(false);
	TargetProjectile->SetActorEnableCollision(false);
	
	TargetProjectile->SetOwner(GetOwner());
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	TargetProjectile->SetInstigator(Character);
	TargetProjectile->WeaponInstance = LaunchParams.WeaponInstance;
	uint64 Guid = LaunchParams.ProjectileGuid;
	TargetProjectile->SetProjectileGuid(Guid);
	TargetProjectile->SetProjectileShootID(LaunchParams.ShootID);
	if (Guid > 0)
	{
		UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
		if (ProjectileSystem != nullptr)
		{
			ProjectileSystem->RegisterGuid(Guid, TargetProjectile);
		}
	}

	UE_LOG(LogNeonGrenade, Log, TEXT("LaunchProjectileImplement: ProjectileGuid %lld NetMode %d NetRole %d %p"),LaunchParams.ProjectileGuid,GetNetMode(),GetOwnerRole(),TargetProjectile);
	if (Character)
	{
		if (Character->GetCapsuleComponent())
		{
			Character->GetCapsuleComponent()->IgnoreActorWhenMoving(TargetProjectile, true);
		}
		if (Character->GetMesh())
		{
			Character->GetMesh()->IgnoreActorWhenMoving(TargetProjectile, true);
		}
		if (TargetProjectile->CollisionSphere)
		{
			TargetProjectile->CollisionSphere->IgnoreActorWhenMoving(Character, true);
		}
	}

	// SetCustomData() Async load target data.
	TargetProjectile->SetCustomData(LaunchParams.RegistryId, FProjectileDataLoadedDelegate::CreateLambda(
		[this, TargetProjectile, LaunchParams](bool bSuccess)
		{
			if (bSuccess)
			{
				SetProjectileDefinition(TargetProjectile, LaunchParams.RegistryId);
				
				TargetProjectile->LaunchProjectile(LaunchParams);
			}
			else
			{
				FDataRegistryId DefaultProjectileDataID = FDataRegistryId(FName("GrenadeType"), FName("10000"));
				SetProjectileDefinition(TargetProjectile, DefaultProjectileDataID);
				
				TargetProjectile->LaunchProjectile(LaunchParams);
			}
		}));
}

ANeonProjectileBase* UNeonProjectileComponent::PredictLaunchGrenade(FProjectileLaunchParams& LaunchParams)
{
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	if (ProjectileSystem == nullptr)
	{
		return nullptr;
	}
	ANeonProjectileBase* TargetGrenade = ProjectileSystem->GetProjectileLocally(LaunchParams.SpawnTransform);
	/*if (ShouldUseReplicatedProjectile(LaunchParams))
	{
		ServerSpawnAndLaunchReplicated(LaunchParams);
		return nullptr;
	}*/

	ENetMode NetMode = GetNetMode();
	ENetRole NetRole = GetOwnerRole();
	UE_LOG(LogNeonGrenade, Log, TEXT("PredictLaunchProjectile: NetMode %d NetRole %d TargetGrenade %p HasAuthority %d OwnerIsLocallyControlled %d"),NetMode,NetRole,TargetGrenade,HasAuthority(),OwnerIsLocallyControlled());
	// 发射一定会是Locally Controlled
	if (HasAuthority())
	{
		// 权威端: DS
		LaunchProjectileImplement(LaunchParams, TargetGrenade);
		ProjectileSystem->RegisterGuidByBase(LaunchParams, TargetGrenade);
		// standalone no more launch
		if (!IsNetMode(NM_Standalone))
		{
			MulticastLaunchGrenade(LaunchParams, true);
		}
	}
	
	// 怪物在服务器发射不能走OwnerIsLocallyControlled，服务器会发射两次
	else if (OwnerIsLocallyControlled())
	{
		// 自主代理端， 不会是Standalone
		LaunchProjectileImplement(LaunchParams, TargetGrenade);
		ProjectileSystem->RegisterGuidByBase(LaunchParams, TargetGrenade);
		ServerLaunchGrenade(LaunchParams);
	}
	
	return TargetGrenade;
}

bool UNeonProjectileComponent::ShouldUseReplicatedProjectile(const FProjectileLaunchParams& LaunchParams) const
{
	if (!LaunchParams.RegistryId.IsValid())
	{
		return false;
	}

	const UDataRegistrySubsystem* Registry = UDataRegistrySubsystem::Get();
	if (!Registry)
	{
		return false;
	}

	const FProjectileData* ProjectileData = Registry->GetCachedItem<FProjectileData>(LaunchParams.RegistryId);
	if (!ProjectileData || !ProjectileData->GrenadeDefinitionClass)
	{
		return false;
	}

	const UProjectileDefinition* Definition = GetDefault<UProjectileDefinition>(ProjectileData->GrenadeDefinitionClass);
	if (!Definition)
	{
		return false;
	}

	for (UProjectileFragment* Fragment : Definition->Fragments)
	{
		if (Fragment && Fragment->IsA<UProjectileFragment_Replicated>())
		{
			return true;
		}
	}

	return false;
}

void UNeonProjectileComponent::EnsureDiffParamsPresent(TArray<FProjectileLaunchDiffParams>& DiffParams)
{
	if (DiffParams.Num() == 0)
	{
		DiffParams.AddDefaulted();
	}
}

FProjectileLaunchParams UNeonProjectileComponent::BuildLaunchParamsWithDiff(const FProjectileLaunchParams& SharedParams, const FProjectileLaunchDiffParams& DiffParams)
{
	FProjectileLaunchParams LaunchParams = SharedParams;

	if (!DiffParams.SpawnTransform.Equals(FTransform::Identity))
	{
		LaunchParams.SpawnTransform = DiffParams.SpawnTransform;
	}

	if (DiffParams.TargetActor)
	{
		LaunchParams.TargetActor = DiffParams.TargetActor;
	}

	if (IsValid(DiffParams.UserData))
	{
		LaunchParams.UserData = DiffParams.UserData;
	}

	if (!DiffParams.HomingLocation.IsNearlyZero())
	{
		LaunchParams.HomingLocation = DiffParams.HomingLocation;
		LaunchParams.HomingSpec.HomingLocation = DiffParams.HomingLocation;
	}

	if (DiffParams.ProjectileGuid != static_cast<uint64>(-1))
	{
		LaunchParams.ProjectileGuid = DiffParams.ProjectileGuid;
	}

	return LaunchParams;
}

void UNeonProjectileComponent::ServerLaunchGrenade_Implementation(const FProjectileLaunchParams& LaunchParams)
{
	ANeonProjectileBase* TargetActor = nullptr;
	if (UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>())
	{
		TargetActor = ProjectileSystem->GetProjectileLocally(LaunchParams.SpawnTransform);
	}
	LaunchProjectileImplement(LaunchParams, TargetActor);
	MulticastLaunchGrenade(LaunchParams);
}

void UNeonProjectileComponent::MulticastLaunchGrenade_Implementation(const FProjectileLaunchParams& LaunchParams, bool ByServer)
{
	bool bShouldExecute = false;
	if (!OwnerIsLocallyControlled() && GetOwnerRole() == ROLE_SimulatedProxy)
	{
		bShouldExecute = true;
	}

	if (ByServer && GetNetMode() != NM_DedicatedServer)
	{
		bShouldExecute = true;
	}
	
	// ENetMode NetMode = GetNetMode();
	// ENetRole NetRole = GetOwnerRole();
	// UE_LOG(LogNeonGrenade, Log, TEXT("MulticastLaunchProjectile_Implementation: NetMode %d NetRole %d bShouldExecute %d ByServer %d"),NetMode,NetRole,bShouldExecute,ByServer);

	if (bShouldExecute)
	{
		ANeonProjectileBase* TargetActor = nullptr;
		if (UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>())
		{
			TargetActor = ProjectileSystem->GetProjectileLocally(LaunchParams.SpawnTransform);
		}
		
		LaunchProjectileImplement(LaunchParams, TargetActor);

		
		if (IsValid(LaunchParams.WeaponInstance))
		{
			if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner()))
			{
				if (UNeonWeaponStateComponent* WeaponStateComponent = Character->GetComponentByClass<UNeonWeaponStateComponent>())
				{
					if (!ByServer)
					{
						WeaponStateComponent->OnceShootNotify();
						if (UNeonRocketWeaponInstance* RocketWeaponInstance = Cast<UNeonRocketWeaponInstance>(LaunchParams.WeaponInstance))
						{
							RocketWeaponInstance->RocketPerformShoot(LaunchParams.WeaponInstanceLeftBulletNum);
						}
					}
				}
			}
		}
	}
}

void UNeonProjectileComponent::ServerSpawnAndLaunchReplicatedBatch_Implementation(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams)
{
	if (!HasAuthority())
	{
		return;
	}

	TArray<FProjectileLaunchDiffParams> LocalDiffParams = DiffParams;
	if (LocalDiffParams.Num() == 0)
	{
		EnsureDiffParamsPresent(LocalDiffParams);
	}

	for (const FProjectileLaunchDiffParams& DiffParam : LocalDiffParams)
	{
		const FProjectileLaunchParams LaunchParams = BuildLaunchParamsWithDiff(SharedParams, DiffParam);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ANeonReplicatedProjectile* Projectile = GetWorld()->SpawnActor<ANeonReplicatedProjectile>(
			ANeonReplicatedProjectile::StaticClass(),
			LaunchParams.SpawnTransform,
			SpawnParams);

		if (!Projectile)
		{
			UE_LOG(LogNeonGrenade, Warning, TEXT("ServerSpawnAndLaunchReplicatedBatch: failed to spawn replicated projectile Guid %lld"), LaunchParams.ProjectileGuid);
			continue;
		}

		Projectile->SetOwner(GetOwner());
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			Projectile->SetInstigator(Character);
		}

		Projectile->MulticastInitProjectile(LaunchParams);
	}
}

TArray<ANeonProjectileBase*> UNeonProjectileComponent::PredictLaunchProjectilesBatch(
	const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams)
{
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	TArray<ANeonProjectileBase*> Projectiles;
	TArray<FProjectileLaunchDiffParams> LocalDiffParams = DiffParams;
	if (!ProjectileSystem)
	{
		return Projectiles;
	}

	EnsureDiffParamsPresent(LocalDiffParams);

	for (auto& DiffParam : LocalDiffParams)
	{
		DiffParam.ProjectileGuid = ProjectileSystem->GenerateGuid();
	}

	if (ShouldUseReplicatedProjectile(SharedParams))
    {
		ServerSpawnAndLaunchReplicatedBatch(SharedParams, LocalDiffParams);
		return Projectiles;
    }

	
	if (HasAuthority())
	{
		// SERVER: 权威发射并广播，在Multicast发射
		ServerLaunchProjectilesBatch(SharedParams, LocalDiffParams, false);
	}

	else if (OwnerIsLocallyControlled())
	{
		// CLIENT: 预测发射
		Projectiles = LaunchProjectilesBatch(SharedParams, LocalDiffParams);
		ServerLaunchProjectilesBatch(SharedParams, LocalDiffParams, true);
	}

	return Projectiles;
}

TArray<ANeonProjectileBase*> UNeonProjectileComponent::LocalPredictLaunchProjectilesBatch(
	const FProjectileLaunchParams& SharedParams, TArray<FProjectileLaunchDiffParams>& DiffParams)
{
	return TArray<ANeonProjectileBase*>();
}

void UNeonProjectileComponent::RecycleProjectiles(TArray<ANeonProjectileBase*> Projectiles)
{
	for (auto& Projectile : Projectiles)
	{
		Projectile->RecycleProjectile();
	}
}

TArray<ANeonProjectileBase*> UNeonProjectileComponent::LaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams,
                                                                              const TArray<FProjectileLaunchDiffParams>&
                                                                              DiffParams)
{
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	TArray<ANeonProjectileBase*> Projectiles;
	if (!ProjectileSystem)
	{
		return Projectiles;
	}

	for (auto& Diff : DiffParams)
	{
		FProjectileLaunchParams LaunchParams = BuildLaunchParamsWithDiff(SharedParams, Diff);

		ANeonProjectileBase* Projectile = ProjectileSystem->GetProjectileLocally(LaunchParams.SpawnTransform);
		Projectiles.Add(Projectile);
		LaunchProjectileImplement(LaunchParams, Projectile);
	}
	return Projectiles;
}

void UNeonProjectileComponent::ServerLaunchProjectilesBatch_Implementation(const FProjectileLaunchParams& SharedParams,
                                                                           const TArray<FProjectileLaunchDiffParams>& DiffParams, bool bHasPredictedThisBatch)
{
	// Multicast管理发射
	MulticastLaunchProjectilesBatch(SharedParams, DiffParams, bHasPredictedThisBatch);
}

void UNeonProjectileComponent::MulticastLaunchProjectilesBatch_Implementation(const FProjectileLaunchParams& SharedParams,
                                                                          const TArray<FProjectileLaunchDiffParams>& DiffParams, bool bHasPredictedThisBatch)
{
	// 如果是本地，并且已经预测过了，那么才跳过
	if (OwnerIsLocallyControlled() && bHasPredictedThisBatch)
	{
		return;
	}

	// 服务器自己也会执行
	LaunchProjectilesBatch(SharedParams, DiffParams);
}

void UNeonProjectileComponent::EnablePathPrediction(bool bEnable, USkeletalMeshComponent* SkeletalMesh, FName SocketName, FDataRegistryId RegistryId, const FVector& InGrenadeOffset, bool ShowDebug)
{
	bPathPrediction = bEnable;
	bShowDebug = ShowDebug;
	if (!bPathPrediction)
	{
		// 关闭预瞄轨迹
		StopPathPreviewEffect();
		CacheSkeletalMesh = nullptr;
		CacheSocketName = FName();
		CacheRegistryId = FDataRegistryId();
		GrenadeOffset = FVector::ZeroVector;
	}
	else
	{
		//开启预瞄轨迹
		CacheSkeletalMesh = SkeletalMesh;
		CacheSocketName = SocketName;
		GrenadeOffset = InGrenadeOffset;
		if (RegistryId.IsValid())
		{
			CacheRegistryId = RegistryId;
		}
		StartPathPreviewEffect(ShowDebug);
	}
}

void UNeonProjectileComponent::UpdateRealtimeVelocity(float DeltaVelocity)
{
	RealtimeVelocity = DeltaVelocity;
	if (PathPreviewEffectComponent.IsValid() && bPathPrediction)
	{
		StartPathPreviewEffect(bShowDebug);
	}
}

FVector UNeonProjectileComponent::GetOffsetAppliedSpawnLocation(const ACharacter* Character, const bool& bNuke) const
{
	return FVector::ZeroVector;
}

FVector UNeonProjectileComponent::GetDefaultLaunchPoint() const
{
	if (!PathDataAsset)
	{
		return FVector::ZeroVector;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return FVector::ZeroVector;
	}

	const FRotator ControlRotation = Character->GetControlRotation();
	const FVector ForwardVector = ControlRotation.Vector();
	const FVector RightVector = FRotationMatrix(ControlRotation).GetScaledAxis(EAxis::Y);
	FVector UpVector = FRotationMatrix(ControlRotation).GetScaledAxis(EAxis::Z) * PathDataAsset->DefaultSpawnPoint.Z;
	if (Character->bIsCrouched)
	{
		UpVector *= PathDataAsset->CrouchRatio;
	}

	FVector SpawnPoint = Character->GetActorLocation()
		+ ForwardVector * PathDataAsset->DefaultSpawnPoint.X
		+ RightVector * PathDataAsset->DefaultSpawnPoint.Y
		+ UpVector;

	return SpawnPoint;
}

FRotator UNeonProjectileComponent::GetSpawnRotation(const ACharacter* InCharacter)
{
	return InCharacter->GetControlRotation();
}

void UNeonProjectileComponent::BeginPlay()
{
	Super::BeginPlay();

	SetIsReplicated(true);
}

void UNeonProjectileComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopPathPreviewEffect();
	Super::EndPlay(EndPlayReason);
}

void UNeonProjectileComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

FRotator UNeonProjectileComponent::GetIncrementAngle(FRotator ImpactRotation, float RotatorAngle)
{
	// 1. 使用浮点数容忍度判断表面类型
	constexpr float Tolerance = KINDA_SMALL_NUMBER; // UE默认容忍度 (1.e-4f)
	const bool bIsGroundOrCeiling = FMath::IsNearlyEqual(FMath::Abs(ImpactRotation.Pitch), 90.0f, Tolerance);
	const bool bIsWall = FMath::IsNearlyZero(ImpactRotation.Pitch, Tolerance);

	// 2. 非标准表面警告（斜面等）
	if (!bIsGroundOrCeiling && !bIsWall)
	{
		return ImpactRotation;
	}

	// 3. 持续累加角度并规范化到 [0, 360) 范围
	AccumulatedAngle = FMath::Fmod(AccumulatedAngle + RotatorAngle, 360.0f);
	if (AccumulatedAngle < 0)
	{
		AccumulatedAngle += 360.0f; // 确保角度为正
	}

	// 4. 应用角度到对应轴
	if (bIsGroundOrCeiling)
	{
		ImpactRotation.Yaw = AccumulatedAngle;
	}
	else // 墙壁
	{
		ImpactRotation.Yaw = 90.0f;
		ImpactRotation.Roll = AccumulatedAngle;
	}

	return ImpactRotation;
}

bool UNeonProjectileComponent::BuildPathPreviewParams(FNeonAbilityPreviewParams& OutParams, bool bDebug) const
{
	if (!PathDataAsset || !CacheRegistryId.IsValid())
	{
		return false;
	}

	const UDataRegistrySubsystem* Registry = UDataRegistrySubsystem::Get();
	if (!Registry)
	{
		return false;
	}

	const FProjectileData* ProjectileData = Registry->GetCachedItem<FProjectileData>(CacheRegistryId);
	if (!ProjectileData)
	{
		return false;
	}

	const FGrenadePathConfig PathConfig = PathDataAsset->GetSpecPathData(CacheRegistryId.ItemName);
	if (!PathConfig.PathNiagara)
	{
		return false;
	}

	OutParams = FNeonAbilityPreviewParams();
	OutParams.VisualFlags = static_cast<int32>(EPreviewVisualFlags::Path);
	OutParams.PreviewStartSocket = CacheSocketName;
	OutParams.PreviewOffset = GrenadeOffset;
	OutParams.PathPreview.PathEffect = PathConfig.PathNiagara;
	OutParams.PathPreview.LaunchSpeed = FMath::Clamp<float>(ProjectileData->ThrowSpeed + RealtimeVelocity, 0.f, ProjectileData->MaxSpeed);
	OutParams.PathPreview.GravityScale = ProjectileData->GravityScale;
	OutParams.PathPreview.ProjectileRadius = ProjectileData->SphereRadius;
	OutParams.PathPreview.MaxSimTime = PathDataAsset->SimTime;
	OutParams.PathPreview.SimFrequency = 20.f;
	OutParams.PathPreview.bShowDebug = bDebug;
	return true;
}

bool UNeonProjectileComponent::StartPathPreviewEffect(bool bDebug)
{
	StopPathPreviewEffect();

	FNeonAbilityPreviewParams PreviewParams;
	if (!BuildPathPreviewParams(PreviewParams, bDebug))
	{
		return false;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return false;
	}

	UPreviewEffectComponent* PreviewComp = UPreviewEffectComponent::GetOrCreatePreviewEffectComponent(OwnerActor, false);
	if (!PreviewComp)
	{
		return false;
	}

	const bool bStarted = PreviewComp->StartPreview(PreviewParams);
	if (bStarted)
	{
		PathPreviewEffectComponent = PreviewComp;
	}
	return bStarted;
}

void UNeonProjectileComponent::StopPathPreviewEffect()
{
	if (PathPreviewEffectComponent.IsValid())
	{
		PathPreviewEffectComponent->CleanupPreview();
	}
	PathPreviewEffectComponent.Reset();
}

void UNeonProjectileComponent::SetProjectileDefinition(ANeonProjectileBase* Projectile, FDataRegistryId RegistryId)
{
	const FProjectileData* GrenadeData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(RegistryId);
	if (GrenadeData)
	{
		if (GrenadeData->GrenadeDefinitionClass)
		{
			Projectile->SetProjectileDefinition(GrenadeData->GrenadeDefinitionClass);
		}

		if (GrenadeData->ItemID.IsValid())
		{
			UDataRegistrySubsystem* Registry = UDataRegistrySubsystem::Get();
			if (!Registry)
			{
				return;
			}
			
			const uint8* ItemMemory = nullptr;
			const UScriptStruct* ItemStruct = nullptr;
			FDataRegistryCacheGetResult Result = Registry->GetCachedItemRaw(ItemMemory, ItemStruct, GrenadeData->ItemID);
			if (Result.WasFound() && ItemMemory)
			{
				const FItemData* Data = reinterpret_cast<const FItemData*>(ItemMemory);
				if (Data)
				{
					Projectile->SetProjectileItemData(*Data);
				}
				return;
			}
		}
	}
	
	UE_LOG(LogNeonGrenade, Warning, TEXT("No GrenadeDefinition configured for grenade ID: %s"), *RegistryId.ItemName.ToString());
}

void UNeonProjectileComponent::InitData()
{
	RealtimeVelocity = 0.f;
	PreviousOpacity = 0.f;
	AccumulatedAngle = 0.f;
}


#pragma region Attach Display
void UNeonProjectileComponent::ShowAttachedProjectileDisplay(TSubclassOf<AActor> DisplayActorClass, FName SocketName)
{
	// Dedicated server doesn't need visual actors
	if (IsNetMode(NM_DedicatedServer))
	{
		return;
	}
	
	ShowAttachedProjectileDisplay_Internal(DisplayActorClass, SocketName);

	if (OwnerIsLocallyControlled())
	{
		ServerShowAttachedProjectileDisplay(DisplayActorClass, SocketName);
	}
}

void UNeonProjectileComponent::ShowAttachedProjectileDisplay_Internal(TSubclassOf<AActor> DisplayActorClass, FName SocketName)
{
	// If already exists, destroy first (e.g., ability re-activated quickly)
	if (AttachedProjectileDisplayActor_Internal)
	{
		AttachedProjectileDisplayActor_Internal->Destroy();
		AttachedProjectileDisplayActor_Internal = nullptr;
	}
	
	APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (OwningPawn && DisplayActorClass && SocketName != NAME_None)
	{
		USkeletalMeshComponent* PawnMesh = OwningPawn->FindComponentByClass<USkeletalMeshComponent>();
		// Often the mesh is GetMesh() for ACharacter, or a specific named component
		if (!PawnMesh && Cast<ACharacter>(OwningPawn))
		{
			PawnMesh = Cast<ACharacter>(OwningPawn)->GetMesh();
		}

		if (PawnMesh)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = OwningPawn;
			SpawnParams.Instigator = OwningPawn;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			FTransform AttachTransform = PawnMesh->GetSocketTransform(SocketName);
			AttachedProjectileDisplayActor_Internal = GetWorld()->SpawnActor<AActor>(DisplayActorClass, AttachTransform, SpawnParams);

			if (AttachedProjectileDisplayActor_Internal)
			{
				AttachedProjectileDisplayActor_Internal->AttachToComponent(PawnMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
			}
		}
	}
}

void UNeonProjectileComponent::ServerShowAttachedProjectileDisplay_Implementation(TSubclassOf<AActor> DisplayActorClass, FName SocketName)
{
	// Server relays to simulated proxies, but doesn't create its own visual if it's a dedicated server.
	MulticastShowAttachedProjectileDisplay(DisplayActorClass, SocketName);
}

void UNeonProjectileComponent::MulticastShowAttachedProjectileDisplay_Implementation(TSubclassOf<AActor> DisplayActorClass, FName SocketName)
{
	if (!OwnerIsLocallyControlled() && GetOwnerRole() == ROLE_SimulatedProxy)
	{
		ShowAttachedProjectileDisplay_Internal(DisplayActorClass, SocketName);
	}
}

void UNeonProjectileComponent::HideAttachedProjectileDisplay()
{
	HideAttachedProjectileDisplay_Internal();

	if (OwnerIsLocallyControlled())
	{
		ServerHideAttachedProjectileDisplay();
	}
}

void UNeonProjectileComponent::HideAttachedProjectileDisplay_Internal()
{
	if (AttachedProjectileDisplayActor_Internal)
	{
		AttachedProjectileDisplayActor_Internal->Destroy();
		AttachedProjectileDisplayActor_Internal = nullptr;
	}
}

void UNeonProjectileComponent::RequestDetonate(ANeonProjectileBase* Projectile, EGrenadeDetonationType DetonationType, FHitResult HitResult)
{
	if (Projectile)
	{

		if (HasAuthority())
		{
			// 权威端: DS
			Projectile->InternalDetonate(DetonationType, HitResult);

			// standalone no more launch
			if (!IsNetMode(NM_Standalone))
			{
				MulticastRequestDetonate(Projectile->GetProjectileGuid(), DetonationType, HitResult);
			}
		}
				
		// 怪物在服务器发射不能走OwnerIsLocallyControlled，服务器会发射两次
		/*else if (OwnerIsLocallyControlled())
		{
			// 自主代理端， 不会是Standalone
			LaunchProjectileImplement(LaunchParams, TargetGrenade);
			ServerLaunchGrenade(LaunchParams);
		}*/
	}
}

void UNeonProjectileComponent::MulticastRequestDetonate_Implementation(uint64 ProjectileGuid, EGrenadeDetonationType DetonationType, FHitResult HitResult)
{
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	if (ProjectileSystem != nullptr)
	{
		if (auto Grenade = ProjectileSystem->FindByGuid(ProjectileGuid))
		{
			Grenade->InternalDetonate(DetonationType, HitResult);
		}
	}
}

bool UNeonProjectileComponent::HasAuthority() const
{
	AActor* Owner = GetOwner();
	check(Owner);
	return Owner->HasAuthority();
}

void UNeonProjectileComponent::ServerHideAttachedProjectileDisplay_Implementation()
{
	MulticastHideAttachedProjectileDisplay();
}

void UNeonProjectileComponent::MulticastHideAttachedProjectileDisplay_Implementation()
{
	if (!OwnerIsLocallyControlled() && GetOwnerRole() == ROLE_SimulatedProxy)
	{
		HideAttachedProjectileDisplay_Internal();
	}
}
#pragma endregion Attach Display
