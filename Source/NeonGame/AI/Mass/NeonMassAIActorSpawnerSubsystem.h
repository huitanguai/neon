#pragma once

#include "MassActorSpawnerSubsystem.h"
#include "NeonMassAICommon.h"
#include "NeonMassAIActorSpawnerSubsystem.generated.h"

/**
 * Dedicated UMassActorSpawnerSubsystem subclass handling server-side Actor spawning for AI.
 */
UCLASS()
class UNeonMassAIServerActorSpawnerSubsystem : public UMassActorSpawnerSubsystem
{
	GENERATED_BODY()

	UNeonMassAIServerActorSpawnerSubsystem();

protected:
	//~ Begin USubsystem Overrides
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ Begin USubsystem Overrides
	
	//~ Begin UMassActorSpawnerSubsystem Overrides
	virtual ESpawnRequestStatus SpawnOrRetrieveFromPool(FConstStructView SpawnRequestView, TObjectPtr<AActor>& OutSpawnedActor) override;
	virtual ESpawnRequestStatus SpawnActor(FConstStructView SpawnRequestView, TObjectPtr<AActor>& OutSpawnedActor, FActorSpawnParameters& InOutSpawnParameters) const override;
	virtual bool ReleaseActorToPool(AActor* Actor) override;
	virtual void DestroyActor(AActor* Actor, bool bImmediate = false) override;
	//~ End UMassActorSpawnerSubsystem Overrides

	TSharedPtr<FMassEntityManager> EntityManager;

public:
	FNeonMassAIActorSpawnedDelegate& GetActorSpawnedDelegate() { return OnEntityActorSpawned; }

	FNeonMassAIActorDespawnedDelegate& GetActorDespawnedDelegate() { return OnEntityActorDespawned; }

protected:
	/** 实体Actor生成 广播 */
	UPROPERTY(BlueprintAssignable, Category = "Mass")
	FNeonMassAIActorSpawnedDelegate OnEntityActorSpawned;

	/** 实体Actor解绑 广播*/
	UPROPERTY(BlueprintAssignable, Category = "Mass")
	FNeonMassAIActorDespawnedDelegate OnEntityActorDespawned;

private:
	/** 缓存的Entity与Actor关联关系*/
	mutable TMap<TObjectKey<AActor>, FMassEntityHandle> SpawnedActors;
};

/**
 * Client UMassActorSpawnerSubsystem subclass handling client-side Actor spawning for AI.
 */
UCLASS()
class UNeonMassAIClientActorSpawnerSubsystem : public UMassActorSpawnerSubsystem
{
	GENERATED_BODY()

protected:
	//~ Begin USubsystem Overrides
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ Begin USubsystem Overrides
	
	//~ Begin UMassActorSpawnerSubsystem Overrides
	virtual ESpawnRequestStatus SpawnOrRetrieveFromPool(FConstStructView SpawnRequestView, TObjectPtr<AActor>& OutSpawnedActor) override;
	virtual ESpawnRequestStatus SpawnActor(FConstStructView SpawnRequestView, TObjectPtr<AActor>& OutSpawnedActor, FActorSpawnParameters& InOutSpawnParameters) const override;
	virtual bool ReleaseActorToPool(AActor* Actor) override;
	//~ End UMassActorSpawnerSubsystem Overrides
};
