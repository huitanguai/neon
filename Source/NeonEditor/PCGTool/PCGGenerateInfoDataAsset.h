// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Engine/DataAsset.h"
#include "Runtime/Engine/Classes/Engine/Texture2D.h"
#include "PCGGenerateInfoDataAsset.generated.h"



USTRUCT()
struct FBrushifyInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnyWhere)
	TObjectPtr<UTexture> BrushifyTexture;

	UPROPERTY(EditAnyWhere)
	float HeightRangeMax;

	UPROPERTY(EditAnyWhere)
	float HeightRangeMin;
};


UCLASS(BlueprintType, Blueprintable, Category = "Neon | PCG")
class UPCGGenerateInfoDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	UPCGGenerateInfoDataAsset();

	UPROPERTY(EditDefaultsOnly, Category = "Brushify")
	TArray<FBrushifyInfo> BrushifyInfos;

};
