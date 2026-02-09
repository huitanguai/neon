// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonProjectileSubsystem.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "LyraLogChannels.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonWeaponDefine.h"
#include "Tools/NeonLogSetting.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

void UNeonProjectileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadBoneCheckConfigs();
}

void UNeonProjectileSubsystem::Deinitialize()
{
	ClearProjectilePool();

	Super::Deinitialize();
}

void UNeonProjectileSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	InWorld.GetTimerManager().SetTimer(
	  SpawnTimerHandle, 
	  this, 
	  &UNeonProjectileSubsystem::SpawnObjectsInFrame,
	  ObjectsPerFrameTime, // 每帧间隔时间(秒)
	  true
	);
}


void UNeonProjectileSubsystem::BeginDestroy()
{
	ClearProjectilePool();
	
	Super::BeginDestroy();
}

ANeonProjectileBase* UNeonProjectileSubsystem::GetProjectileLocally(const FTransform& SpawnTransform, AActor* InOwner, APlayerState* InInstigator)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonProjectileSubsystem::GetProjectileLocally);
	ANeonProjectileBase* ProjectileBase = nullptr;

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	ProjectilePool.RemoveAll([](const TObjectPtr<ANeonProjectileBase>& P)
	{
		return !IsValid(P.Get());
	});
	
	ENetMode NetMode = World->GetNetMode();
	if (ProjectilePool.Num() > 0 && !ProjectileBase)
	{
		ProjectileBase = ProjectilePool.Pop();
	}

	if (IsValid(ProjectileBase))
	{
		ProjectileBase->ActivateProjectile();
		NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("Get Projectile from pool num %d NetMode %d %p"),ProjectilePool.Num(),NetMode,ProjectileBase);
	}
	else
	{
		ProjectileBase = CreateNewProjectile(SpawnTransform);
		if (ProjectileBase)
		{
			ProjectileBase->ActivateProjectile();
		}
		NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("CreateNewProjectile Projectile pool num %d NetMode %d %p"),ProjectilePool.Num(),NetMode,ProjectileBase);
	}
	
	return ProjectileBase;
}

void UNeonProjectileSubsystem::RecycleProjectile(ANeonProjectileBase* Projectile)
{
	if (!IsValid(Projectile))
		return;

	UnregisterGuid(Projectile->GetProjectileGuid());
	Projectile->DeactivateProjectile();
	if (!ProjectilePool.Contains(Projectile))
	{
		ProjectilePool.Add(Projectile);
	}
	
	ENetMode NetMode = NM_Standalone;
	if (UWorld* World = GetWorld())
	{
		NetMode = World->GetNetMode();
	}
	NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("Projectile recycled to pool. Pool size: %d NetMode %d %p"), ProjectilePool.Num(), NetMode, Projectile);
}

const TArray<FName>* UNeonProjectileSubsystem::GetBoneCheckConfig(const UClass* ActorClass) const
{
	while (ActorClass)
	{
		if (const TArray<FName>* Config = CachedBoneCheckConfigs.Find(ActorClass))
		{
			return Config;
		}
		ActorClass = ActorClass->GetSuperClass();
	}

	return nullptr;
}

void UNeonProjectileSubsystem::RegisterGuidByBase(FProjectileLaunchParams& LaunchParams, ANeonProjectileBase* Projectile)
{
	InitSourceId();
	
	if (Projectile)
	{
		uint64 Guid = GenerateGuid();
		RegisterGuid(Guid, Projectile);
		Projectile->SetProjectileGuid(Guid);
		LaunchParams.ProjectileGuid = Guid;
		NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("UNeonProjectileSubsystem::RegisterGuidByBase: LaunchSourceId %d ProjectileGuid %lld NetMode %d  %p"), LaunchSourceId, Guid,Projectile->GetNetMode(),Projectile);
	}
}

void UNeonProjectileSubsystem::InitSourceId()
{
	if (bInitSourceId) return;
	
	if (UWorld* World = GetWorld())
	{
		ENetMode NetMode = World->GetNetMode();
		if (NetMode == NM_DedicatedServer)
		{
			LaunchSourceId = 0;
			bInitSourceId = true;
		}
		else
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (APlayerState* PlayerState = PC->PlayerState)
				{
					LaunchSourceId = PlayerState->GetPlayerId();
					bInitSourceId = true;
				}
			}
		}
		NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("UNeonProjectileSubsystem::InitSourceId: LaunchSourceId %d bInitSourceId %d NetMode %d"), LaunchSourceId ,bInitSourceId, World->GetNetMode());
	}
}

const FSurfaceImpactEffect* UNeonProjectileSubsystem::GetImpactEffectFromHit(const FHitResult& Hit, TObjectPtr<UDataTable> ImpactEffectTable) const
{
	if (!ImpactEffectTable)
		return nullptr;

	EPhysicalSurface SurfaceType = SurfaceType_Default;
	if (Hit.PhysMaterial.IsValid())
	{
		SurfaceType = UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get());
	}
    
	const FString Context(TEXT("SurfaceImpactEffectLookup"));
	FString SurfaceName = FString(TEXT("Default"));
	if (UEnum* PhysicalSurfaceEnum = StaticEnum<EPhysicalSurface>())
	{
		SurfaceName = PhysicalSurfaceEnum->GetDisplayNameTextByValue(SurfaceType).ToString();
	}

	// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UNeonProjectileSubsystem::GetImpactEffectFromHit SurfaceType %s"),*SurfaceName);
	if (const FSurfaceImpactEffect* Row = ImpactEffectTable->FindRow<FSurfaceImpactEffect>(FName(SurfaceName), Context, /*bWarnIfRowMissing*/ false))
	{
		return Row;
	}
	
	return ImpactEffectTable->FindRow<FSurfaceImpactEffect>(TEXT("Default"), Context, /*bWarnIfRowMissing*/ true);
}

void UNeonProjectileSubsystem::PlayImpactEffects(UWorld* World, const FHitResult& HitResult, TObjectPtr<UDataTable> ImpactEffectTable) const
{
	if (!ImpactEffectTable || !World)
		return;
	
	const FSurfaceImpactEffect* Effect = GetImpactEffectFromHit(HitResult, ImpactEffectTable);
	if (!Effect || !IsValid(HitResult.GetActor()))
	{
		return;
	}
    
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = World->GetSubsystem<UNeonGlobalWeaponSubsystem>())
	{
		WeaponSubsystem->PlayImpactEffects(HitResult.GetActor(), HitResult.GetComponent(), HitResult.BoneName, HitResult.Location, UKismetMathLibrary::MakeRotFromX(-HitResult.Normal), HitResult.Normal, FVector(1.f), *Effect, false,nullptr,false);
	}
}

void UNeonProjectileSubsystem::ClearProjectilePool()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}

	for (ANeonProjectileBase* ProjectileBase : ProjectilePool)
	{
		if (IsValid(ProjectileBase))
		{
			ProjectileBase->Destroy();
		}
	}
	
	ProjectilePool.Empty();
	GuidMap.Empty();
	LocalCounter = 0;
	LaunchSourceId = 0;
	bInitSourceId = false;
	SpawnedCount = 0;
	NewSpawnedCount = 0;
}

void UNeonProjectileSubsystem::SpawnObjectsInFrame()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if(SpawnedCount >= InitialPoolSize)
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
		for (TObjectPtr<ANeonProjectileBase>& ProjectileBase : ProjectilePool)
		{
			if (IsValid(ProjectileBase.Get()))
			{
				ProjectileBase->DeactivateProjectile();
			}
		}
		return;
	}

	ENetMode NetMode = World->GetNetMode();
	for(int32 i = 0; i < ObjectsPerFrame && SpawnedCount < InitialPoolSize; ++i)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ANeonProjectileBase* ProjectileBase = World->SpawnActor<ANeonProjectileBase>(ANeonProjectileBase::StaticClass(), FTransform::Identity, SpawnParams);
		if (IsValid(ProjectileBase))
		{
			ProjectileBase->DeactivateProjectile();
			ProjectilePool.Add(ProjectileBase);

			SpawnedCount++;
			// NEON_UE_LOG(this, LogNeonGrenade, Log, TEXT("UNeonProjectileSubsystem SpawnObjectsInFrame SpawnedCount %d ObjectsPerFrame %d NetMode %d"),SpawnedCount,ObjectsPerFrame,NetMode);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonGrenade, Warning, TEXT("UNeonProjectileSubsystem SpawnObjectsInFrame ProjectileBase nullptr"));
		}
	}
}

ANeonProjectileBase* UNeonProjectileSubsystem::CreateNewProjectile(const FTransform& SpawnTransform)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ANeonProjectileBase* ProjectileBase = World->SpawnActor<ANeonProjectileBase>(ANeonProjectileBase::StaticClass(), SpawnTransform, SpawnParams))
	{
		NewSpawnedCount++;
		return ProjectileBase;
	}
	
	return nullptr;
}

void UNeonProjectileSubsystem::LoadBoneCheckConfigs()
{
	const UNeonBoneCheckSettings* Settings = UNeonBoneCheckSettings::Get();
	if (Settings->BoneCheckDataTable.IsNull()) return;
	
	if (UDataTable* DataTable = Settings->BoneCheckDataTable.LoadSynchronous())
	{
		TArray<FNeonBoneCheckData*> AllRows;
		DataTable->GetAllRows<FNeonBoneCheckData>("", AllRows);

		for (const FNeonBoneCheckData* Row : AllRows)
		{
			if (Row->TargetActorClass.IsNull()) continue;
			if (UClass* ActorClass = Row->TargetActorClass.LoadSynchronous())
			{
				CachedBoneCheckConfigs.Add(ActorClass, Row->BoneNames);
			}
		}
	}
}
