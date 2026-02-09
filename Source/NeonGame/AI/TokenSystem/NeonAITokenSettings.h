// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAISettings.h"
#include "NeonAITokenSettings.generated.h"

USTRUCT(BlueprintType)
struct FNeonAITokenLODConfigItem
{
	GENERATED_BODY()

	// 对应的LOD
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LOD;
	// 对应的LOD的Token最大数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxNumber;
};

USTRUCT(BlueprintType)
struct FNeonAITokenLODConfig
{
	GENERATED_BODY()
	
	// LOD级别 -> 最大Token数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAITokenLODConfigItem> MaxTokensPerLOD; 
};

/**
 * 
 */
UCLASS(DisplayName="AITokenSettings", Config=NeonAI, DefaultConfig)
class NEONGAME_API UNeonAITokenSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAITokenSettings* Get()
	{
		return GetDefault<UNeonAITokenSettings>();
	}

	// TokenLOD配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "Config")
	TMap<FGameplayTag, FNeonAITokenLODConfig> TokenLODConfigs;
};
