// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"

#include "LevelInstance/LevelInstanceActor.h"
#include "LevelInstance/LevelInstanceSubsystem.h"
#include "LevelInstance/LevelInstanceComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "PCG/PointScatterLibrary.h"
#include "Engine/LevelStreamingDynamic.h"
#include "NeonAISpawnLevelActor.generated.h"


UCLASS(BlueprintType, Abstract, ClassGroup = NeonAI)
class AScriptSpawnLevelPoint : public AActor
{
	GENERATED_BODY()
public:
};

UCLASS(BlueprintType, ClassGroup = NeonAI)
class NEONGAME_API AScriptNeonAISpawnLevelInstance : public ALevelInstance
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void SetLevelMap(TSoftObjectPtr<UWorld> LocalWorldAsset);

	UFUNCTION(BlueprintCallable)
	void UnSetLevelMap();

	UPROPERTY()
	TObjectPtr<ULevelStreamingDynamic> DynamicLevel;
};

UCLASS(BlueprintType, Abstract, ClassGroup=NeonAI)
class NEONGAME_API AScriptNeonAISpawnLevelActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AScriptNeonAISpawnLevelActor();

protected:
	// Called when the game starts or when spawned
	//virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray< FScatterPoint> FinalScatterPoint;

	UFUNCTION(BlueprintNativeEvent)
	void SpawnLevels();

	UFUNCTION(BlueprintNativeEvent)
	void SpawnSecondLevels();

	UFUNCTION(BlueprintNativeEvent)
	void SetGlobalSeed(int Seed);

	UFUNCTION(BlueprintNativeEvent)
	void SetModeMapDifficultID(int32 Difficulty);

	UFUNCTION(BlueprintNativeEvent)
	void SetPOILocationCSVPath(const FString& CSVPath);

	virtual void PostInitializeComponents() override;

	UFUNCTION(BlueprintImplementableEvent)
	void BP_PostInitializeComponents();
};