// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Engine/DataAsset.h"
#include "Runtime/Engine/Classes/Engine/Texture2D.h"
#include "Runtime/Engine/Classes/GameFramework/Actor.h"
#include "Runtime/Landscape/Classes/LandscapeLayerInfoObject.h"
#include "PCGGeneratorManager.generated.h"




UCLASS()
class APCGGeneratorManager : public AActor
{
	GENERATED_BODY()
public:
	APCGGeneratorManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> PCG_TagBase;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> PCG_Blocking;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> PCG_LevelInstanceSpawner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> PCG_RuntimeMaster;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> BP_M4Material;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> BP_HoudiniAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> BP_LargeMapGenerator;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UMaterialInterface> LandScapeMat;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UMaterialInterface> LargeMapMat;

	UPROPERTY(EditAnywhere)
	TMap<FName, TObjectPtr<class ULandscapeLayerInfoObject> > LandcapeMaterialLayerInfos;

};
