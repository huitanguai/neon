// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "NeonAIOverloadCapabilityDataAsset.generated.h"

class UNeonAIOverloadCapabilityInstance;

USTRUCT(BlueprintType)
struct FNeonAIOverloadCapabilityConfig
{
	GENERATED_BODY()
	
	// 重载AI能力优先级
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int32 Priority = 0;
	
	// 重载能力归属于那个类型
	UPROPERTY(BlueprintReadOnly, EditAnywhere, meta = (GameplayTagFilter = "StatusTag.AI.Affiliation"))
	FGameplayTag AffiliationTag;
	
	// 重载AI能力的处理实例
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Instanced)
	TObjectPtr<UNeonAIOverloadCapabilityInstance> OverloadCapabilityInstance;
};

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIOverloadCapabilityDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Config")
	TArray<FNeonAIOverloadCapabilityConfig> OverloadCapabilityConfigs;
};
