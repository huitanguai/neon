// LevelInstanceLandscapeData.h
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LevelInstanceInfoTable.generated.h"

/**
 * Level Instance中Landscape的基础数据
 */
USTRUCT(BlueprintType)
struct FLevelInstanceInfoTable : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    int32 POI_ID = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FString POI_Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FVector2D ComponentXY;
	
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FVector2D ResolutionXY;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FVector Location = FVector(0.0f, 0.0f, 0.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FVector Scale = FVector(100.0f, 100.0f, 100.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landscape")
    FRotator Rotation = FRotator(0.0f, 0.0f, 0.0f);

    // 默认构造函数
    FLevelInstanceInfoTable() = default;
};