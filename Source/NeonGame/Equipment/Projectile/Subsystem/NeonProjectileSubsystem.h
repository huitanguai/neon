// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonProjectileSubsystem.generated.h"

struct FProjectileLaunchDiffParams;
struct FProjectileLaunchParams;
class ANeonProjectileBase;
class APlayerState;
struct FSurfaceImpactEffect;
struct FHitResult;
class UDataTable;
class UWorld;

UCLASS()
class NEONGAME_API UNeonProjectileSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category="Spawning")
	int32 InitialPoolSize = 50;
    
	UPROPERTY(EditDefaultsOnly, Category="Spawning")
	int32 ObjectsPerFrame = 5;

	UPROPERTY(EditDefaultsOnly, Category="Spawning")
	float ObjectsPerFrameTime = 0.1;
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	virtual void BeginDestroy() override;

	ANeonProjectileBase* GetProjectileLocally(const FTransform& SpawnTransform, AActor* InOwner=nullptr, APlayerState* InInstigator=nullptr);

	void RecycleProjectile(ANeonProjectileBase* Projectile);

	const TArray<FName>* GetBoneCheckConfig(const UClass* ActorClass) const;

	void RegisterGuidByBase(FProjectileLaunchParams& LaunchParams, ANeonProjectileBase* Projectile);

	void InitSourceId();

	TMap<uint64, ANeonProjectileBase*> GuidMap;

	bool bInitSourceId = false;
	uint64 LocalCounter = 0;
	uint8  LaunchSourceId = 0; // 高位标识发射者身份（0=DS，1~N=客户端PlayerId等）

	// 初始化时设置ID
	void InitLaunchSourceId(uint8 InId)
	{
		LaunchSourceId = InId;
	}

	//GetLaunchSourceId 匹配ID判断是否自己发出
	uint8 ExtractLaunchSourceId(uint64 Guid)
	{
		return static_cast<uint8>(Guid >> 56);
	}

	//LocalCounter
	uint64 ExtractLocalCounter(uint64 Guid)
	{
		return (Guid & 0x00FFFFFFFFFFFFFFULL);
	}

	uint64 GenerateGuid()
	{
		LocalCounter++;
		uint64 Guid = (static_cast<uint64>(LaunchSourceId) << 56) | (LocalCounter & 0x00FFFFFFFFFFFFFFULL);
		return Guid;
	}
	
	void RegisterGuid(uint64 Guid, ANeonProjectileBase* Projectile)
	{
		GuidMap.Add(Guid, Projectile);
	}
	
	ANeonProjectileBase* FindByGuid(uint64 Guid)
	{ 
		if (ANeonProjectileBase** Found = GuidMap.Find(Guid))
			return *Found;
		
		return nullptr;
	}
	
	void UnregisterGuid(uint64 Guid)
	{
		GuidMap.Remove(Guid);
	}
	
	const FSurfaceImpactEffect* GetImpactEffectFromHit(const FHitResult& Hit,TObjectPtr<UDataTable> ImpactEffectTable) const;

	void PlayImpactEffects(UWorld* World, const FHitResult& HitResult, TObjectPtr<UDataTable> ImpactEffectTable) const;
	
private:
	void ClearProjectilePool();

	int32 SpawnedCount = 0;
	int32 NewSpawnedCount = 0;
	
	FTimerHandle SpawnTimerHandle;
    
	void SpawnObjectsInFrame();
	
	ANeonProjectileBase* CreateNewProjectile(const FTransform& SpawnTransform);

	UPROPERTY()
	TArray<TObjectPtr<ANeonProjectileBase>> ProjectilePool;

	void LoadBoneCheckConfigs();

	TMap<UClass*, TArray<FName>> CachedBoneCheckConfigs;
};
