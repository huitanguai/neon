// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAudioDataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "NeonAudioSettings.generated.h"
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Neon Audio Settings"))
class NEONGAME_API UNeonAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 脚步声数据资产
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Footstep Audio")
	TSoftObjectPtr<UNeonAudioDataAsset> NeonAudioData;
};
