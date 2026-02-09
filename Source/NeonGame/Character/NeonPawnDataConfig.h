// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NeonPawnDataConfig.generated.h"

class ANeonCharacterBase;
class ULyraPawnData;

/**
 * 
 */
UCLASS(BlueprintType)
class NEONGAME_API UNeonPawnDataConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(AssetBundles="Client,Server"))
	TMap<TSoftClassPtr<ANeonCharacterBase>, TSoftObjectPtr<ULyraPawnData>> PawnDataMap;
};
