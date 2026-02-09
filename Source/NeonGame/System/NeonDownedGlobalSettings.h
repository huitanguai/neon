// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "NeonDownedGlobalSettings.generated.h"

class UNeonDownedSettings;

/**
 * UNeonDownedGlobalSettings
 *
 *  Developer settings pointing to the global Downed Settings DataAsset.
 */
UCLASS(config=Game, defaultconfig)
class NEONGAME_API UNeonDownedGlobalSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    UNeonDownedGlobalSettings()
    {
        CategoryName = TEXT("Game");
        SectionName = TEXT("Downed");
    }

    // Global Downed Settings Asset reference
    UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category="Downed")
    TSoftObjectPtr<UNeonDownedSettings> DownedSettingsAsset;

    static const UNeonDownedGlobalSettings* Get()
    {
        return GetDefault<UNeonDownedGlobalSettings>();
    }
};

