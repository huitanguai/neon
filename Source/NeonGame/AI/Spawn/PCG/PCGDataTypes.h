// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "Engine/Texture.h"
#include "Engine/DataTable.h"

#include "PCGDataTypes.generated.h"

#define WILDCARD_DATATIME		"%datatime%"
#define WILDCARD_MAPID			"%mapid%"
#define WILDCARD_SEED			"%seed%"
#define WILDCARD_POISEED		"%poiseed%"

UCLASS(BlueprintType, Abstract, ClassGroup = NeonAI)
class UScriptNeonAISpawnLevelData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:

};

UCLASS(BlueprintType, DefaultToInstanced, EditInlineNew, ClassGroup = NeonAI)
class UScriptPCGPipelineData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere)
	FString GeneratedRoot = "/NeonBaseGame/PCG/ToolsV3/Generated/" WILDCARD_DATATIME "/" WILDCARD_MAPID;

	UPROPERTY(EditAnywhere)
	FString PCGBaseMap = "/Script/Engine.World'/NeonBaseGame/PCG/ToolsV3/PCG_V3_Base.PCG_V3_Base'";///Script/Engine.World'

	UPROPERTY(EditAnywhere, meta = (FilePath, FilePathFilter = "Text files (*.png)|*.png"))
	FString AutoWeightMap = "../../../../NeonGame/Tools/PCG/houdini/heightmap/hou_heightmap_white.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString HeightMapPath = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_hmap.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString LandMaskMapPath = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_landmask.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString BlockingMaskMap = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_blocking.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString BlockingZoneMap = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_dualmask.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString RuntimeMasterZoneMap = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_dualmask.png";

	UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
	FString POILocationCSVPath = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME "/" WILDCARD_SEED "_POIlocation_bad.csv";

	UPROPERTY()
	FString GlobalDateTime = "20260106";

	UPROPERTY()
	FString GlobalMapID = "102004";

	UPROPERTY()
	int32 GlobalSeed = 0;

	UPROPERTY()
	int32 GlobalPOISeed = 0;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UTexture2D> AutoWeightMapTexture = nullptr;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UTexture2D> HeightMapTexture = nullptr;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UTexture2D> BlockingMaskMapTexture = nullptr;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UTexture2D> BlockingZoneMapTexture = nullptr;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UTexture2D> RuntimeMasterZoneMapTexture = nullptr;

	//UPROPERTY(VisibleInstanceOnly, Transient)
	//TObjectPtr<UDataTable> POILocationCSV = nullptr;
public:

	//UFUNCTION(BlueprintCallable)
	//bool Parse(FString Data, int32 Seed);
};