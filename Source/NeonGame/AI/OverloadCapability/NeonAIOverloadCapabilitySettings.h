// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAISettings.h"
#include "NeonAIOverloadCapabilitySettings.generated.h"

class UNeonAIOverloadCapabilityDataAsset;
/**
 * 
 */
UCLASS(DisplayName="AIOverloadCapabilitySettings", Config=NeonAI, DefaultConfig)
class NEONGAME_API UNeonAIOverloadCapabilitySettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAIOverloadCapabilitySettings* Get()
	{
		return GetDefault<UNeonAIOverloadCapabilitySettings>();
	}
	
	// 重载AI能力的DA
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "Config")
	TSoftObjectPtr<UNeonAIOverloadCapabilityDataAsset> OverloadCapabilityDataAsset;
};
