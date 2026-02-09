// NeonAtmosphereTable.h
#pragma once

#include "CoreMinimal.h"
#include "Engine/Blueprint.h"
#include "Engine/DataAsset.h"
#include "NeonAtmosphereDataAsset.generated.h"

//-----------------------------------------------------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct FAtmosphereSkyTag
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Skybox"), DisplayName = "Sky")
    FGameplayTag SkyTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (ClampMin = 0), DisplayName = "Weight")
    float Weight = 1.0;

};

USTRUCT(BlueprintType)
struct FAtmosphereWeatherTag
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Weather"), DisplayName = "Weather")
    FGameplayTag WeatherTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (ClampMin = 0), DisplayName = "Weight")
    float Weight = 1.0;

};

USTRUCT(BlueprintType)
struct FAtmosphereFogTag
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Fog"), DisplayName = "Fog")
    FGameplayTag FogTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (ClampMin = 0), DisplayName = "Weight")
    float Weight = 1.0;

};

USTRUCT(BlueprintType)
struct FAtmosphereTagArray
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sky Tag Array")
    TArray<FAtmosphereSkyTag> SkyTags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather Tag Array")
    TArray<FAtmosphereWeatherTag> WeatherTags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Tag Array")
    TArray<FAtmosphereFogTag> FogTags;
};

//-------------------------------------------------------------------------------------------------------------
// Skybox Module Configuration Unit
USTRUCT(BlueprintType)
struct FNeonSkyTable
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkyConfig")
    FName VariantName; // "ClearSky"、"StormySky"

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkyResource",meta = (AllowedClasses = "/Script/Engine.Blueprint", DisplayName = "Sky BP Path"))
    TSoftObjectPtr<UBlueprint> BlueprintPtr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Skybox"), DisplayName = "SkyTags")
    TArray<FGameplayTag> SkyTags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkyConfig")
    bool bIsEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkySpecific", meta = (ClampMin = 0))
    float DayNightCycleLength = 1200.0f; // 昼夜周期（秒）
};

// Weather Module Configuration Unit
USTRUCT(BlueprintType)
struct FNeonWeatherTable
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeatherConfig")
    FName VariantName; //"Rainy"、"Snowy"

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeatherResource", meta = (AllowedClasses = "/Script/Engine.Blueprint", DisplayName = "Weather BP Path"))
    TSoftObjectPtr<UBlueprint> BlueprintPtr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Weather"), DisplayName = "WeatherTags")
    TArray<FGameplayTag> WeatherTags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeatherConfig")
    bool bIsEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeatherSpecific", meta = (ClampMin = 0, ClampMax = 100))
    int32 PrecipitationIntensity = 50;  
};

// Fog Module Configuration Unit
USTRUCT(BlueprintType)
struct FNeonFogTable
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FogConfig")
    FName VariantName; // "DenseFog"、"MorningMist"

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FogResource", meta = (AllowedClasses = "/Script/Engine.Blueprint", DisplayName = "Fog BP Path"))
    TSoftObjectPtr<UBlueprint> BlueprintPtr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta = (GameplayTagFilter = "POI.Atmosphere.Fog"), DisplayName = "FogTags")
    TArray<FGameplayTag> FogTags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FogConfig")
    bool bIsEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FogSpecific", meta = (ClampMin = 100, ClampMax = 2000))
    float VisibilityRange = 500.0f; 
};

// Atmosphere Configuration Master Table
USTRUCT(BlueprintType)
struct FNeonAtmosphereTable
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sky Table")
    TArray<FNeonSkyTable> SkyBlueprints;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather Table")
    TArray<FNeonWeatherTable> WeatherBlueprints;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Table")
    TArray<FNeonFogTable> FogBlueprints;
};

UCLASS()
class UNeonAtmosphereDataAsset : public UDataAsset
{
    GENERATED_BODY()
public:
    // 大气配置总表（直接引用你定义的 FNeonAtmosphereTable 结构 
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere Config", meta = (ShowOnlyInnerProperties))
    FNeonAtmosphereTable AtmosphereMasterTable;
};

