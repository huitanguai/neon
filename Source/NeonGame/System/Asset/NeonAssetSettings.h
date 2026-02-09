// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "NeonAssetSettings.generated.h"

UCLASS(config = Game, defaultconfig)
class NEONGAME_API UNeonAsyncLoadSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonAsyncLoadSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Async Loading");
	}

	// 需要预加载的所有资源路径
	UPROPERTY(config, EditAnywhere, Category = "Preload Assets", meta = (AllowedClasses = "/Script/CoreUObject.Object"))
	TArray<FSoftObjectPath> PreloadAssetPaths;

	static const UNeonAsyncLoadSettings* Get()
	{
		return GetDefault<UNeonAsyncLoadSettings>();
	}
};