#pragma once

#include "CoreMinimal.h"
#include "NeonAISpawnerBase.h"
#include "NeonAIDeliveryTypes.h"
#include "NeonAIDeliverySettings.h"
#include "NeonAIDeliverySubsystem.generated.h"

struct FGameplayTag;
class UDataTable;
class UNeonAIConfigAsset;
class ANeonAICharacter;

UCLASS(config = NeonAI, defaultconfig)
class NEONGAME_API UNeonAIDeliverySubsystem : public UNeonAISpawnerSubsystemBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	FNeonAIDeliverySpawnResult SpawnAI(const FNeonAIDeliverySpawnParam& SpawnParam,
	                                   const FNeonAIDeliverySpawnAdditionalParams& AdditionalParams);

	UFUNCTION(BlueprintCallable)
	int32 ResolveMonsterLevel(bool bOverrideMonsterLevel, int32 OverrideMonsterLevel, int32 DefaultLevel = 0) const;
	
	UFUNCTION(BlueprintCallable, Category = "NeonAI|DeliverySystem")
	void EnableDeliverySubsystem();
	
	UFUNCTION(BlueprintCallable, Category = "NeonAI|DeliverySystem")
	void DisableDeliverySubsystem();

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	
	virtual TStatId GetStatId() const override;
	virtual void Tick(float DeltaTime) override;

	bool InitializeDeliverySpawners();
	bool UninitializeDeliverySpawners();

private:
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<const UNeonAIConfigAsset>> CachedAIConfigAssets;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonAIDeliverySpawnerBase>> Spawners;

	uint8 bEnableDelivery : 1 = true;
};
