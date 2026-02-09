#pragma once

#include "CoreMinimal.h"
#include "MassEntityHandle.h"
#include "MassEntityTemplate.h"
#include "MassEntityConfigAsset.h"
#include "MassSubsystemBase.h"
#include "NeonMassAICommon.h"
#include "UObject/SoftObjectPath.h"
#include "NeonMassAIEntitySubsystem.generated.h"

struct FNeonAISpawnRuntimeParameters;
class UMassSpawnerSubsystem;
class UMassEntityConfigAsset;
struct FNeonAISpawnParameters;
struct FNeonAISpawnParametersArray;
struct FMassEntityTemplate;
class UMassProcessor;

USTRUCT()
struct FNeonMassAIEntityActorSpawnListener
{
	GENERATED_BODY()
	
	FNeonMassAIActorSpawnedDelegate OnActorSpawned;
};

USTRUCT()
struct FNeonMassAIEntityActorDespawnListener
{
	GENERATED_BODY()
	
	FNeonMassAIActorDespawnedDelegate OnActorDespawned;
};

/** Handles Mass entity creation for Neon AI. */
UCLASS()
class NEONGAME_API UNeonMassAIEntitySubsystem : public UMassSubsystemBase
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	bool SpawnEntity(const FNeonAISpawnParameters& SpawnParams, FNeonMassAISpawnResult& OutSpawnResult);
	bool SpawnEntities(const TArray<FNeonAISpawnParameters>& SpawnParamsArray, TArray<FNeonMassAISpawnResult>& OutSpawnResults);

	UFUNCTION(BlueprintCallable)
	bool K2_SpawnEntity(const FGameplayTag& Type, const FNeonAISpawnRuntimeParameters& RuntimeParams, FNeonMassAISpawnResult& OutResult);
	
	FNeonAISpawnParameters MakeSpawnParametersSync(const FGameplayTag& Type, const FNeonAISpawnRuntimeParameters& SpawnParams) const;

	/** 客户端专用：使用本地 EntityConfig 生成 Mass 实体（含 Processing 期自动延后构建）。仅在客户端返回 true。 */
	bool SpawnClientEntitiesFromConfig(const FMassEntityConfig& EntityConfig, int32 Count, TArray<FMassEntityHandle>& OutSpawnResults, bool& bOutDeferred);

	UFUNCTION(BlueprintCallable)
	void BindEntityActorSpawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void UnbindEntityActorSpawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void BindEntityActorDespawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void UnbindEntityActorDespawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void BindActorSpawnedDelegate(UObject* Object, FName FunctionName);
	
	UFUNCTION(BlueprintCallable)
	void UnbindActorSpawnedDelegate(UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void BindActorDespawnedDelegate(UObject* Object, FName FunctionName);
	
	UFUNCTION(BlueprintCallable)
	void UnbindActorDespawnedDelegate(UObject* Object, FName FunctionName);
	
	UMassProcessor* GetOrCreateSpawnInitializer(UMassSpawnerSubsystem& SpawnerSubsystem, FMassEntityManager& EntityManager);
	UMassProcessor* GetOrCreateSpawnInitializer(UMassSpawnerSubsystem& SpawnerSubsystem, FMassEntityManager& EntityManager, TSubclassOf<UMassProcessor> InitializerClass);

	UFUNCTION(BlueprintCallable)
	bool K2_DespawnEntities(TArray<FMassEntityHandle>& EntitiesToDespawn);

protected:
	bool IsSpawnEnabled() const;
	
private:
	bool SpawnInternal(const TArray<FNeonAISpawnParameters>& SpawnParamsArray, TArray<FNeonMassAISpawnResult>& OutSpawnResults);
	bool ResolveEntityTemplate(const FNeonAISpawnParameters& SpawnParams, const FMassEntityTemplate*& OutTemplate, FMassEntityTemplateID& OutTemplateID);
	UMassSpawnerSubsystem* GetSpawnerSubsystem() const;
	bool IsClientWorld() const;

	UFUNCTION()
	void OnEntityActorSpawned(FMassEntityHandle EntityHandle, AActor* SpawnedActor);

	UFUNCTION()
	void OnEntityActorDespawned(FMassEntityHandle EntityHandle, AActor* DespawnedActor);

	UPROPERTY(Transient)
	TMap<FMassEntityHandle, FNeonMassAIEntityActorSpawnListener> EntityActorSpawnListeners;

	UPROPERTY(Transient)
	TMap<FMassEntityHandle, FNeonMassAIEntityActorDespawnListener> EntityActorDespawnListeners;

	UPROPERTY(Transient)
	FNeonMassAIActorSpawnedDelegate EntityActorSpawnedDelegate;

	UPROPERTY(Transient)
	FNeonMassAIActorDespawnedDelegate EntityActorDespawnedDelegate;

	UPROPERTY(Transient)
	TObjectPtr<UMassProcessor> SpawnInitializer = nullptr;
	
	struct FTemplateCacheEntry
	{
		TWeakObjectPtr<const UMassEntityConfigAsset> ConfigAsset;
		FMassEntityTemplateID TemplateID;
	};

	/** Cache entity templates per config asset to avoid re-loading templates. */
	TMap<FSoftObjectPath, FTemplateCacheEntry> TemplateCache;
};
