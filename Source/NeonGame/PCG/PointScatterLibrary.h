#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/EngineSubsystem.h"
#include "Task/TaskStateTreeType.h"
#include "PointScatterLibrary.generated.h"


/*
 * 所有操作均基于结构：FScatterPoint
 */

USTRUCT(BlueprintType)
struct FScatterPoint
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    FVector Position = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    float Radius = 0.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    int32 POI_ID = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    FName PointName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    float YawRotation = 0.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    int32 ClusterID = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    TArray<FGameplayTag> POITags;

    // 可以包含多个等级标签
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scatter")
    TArray<int32> Grades;
};


UCLASS(Blueprintable)
class NEONGAME_API UPointScatterLibrary : public UEngineSubsystem
{
    GENERATED_BODY()

public:

    // =============================== 基础生成 ===============================

    // Shuffle point stream
    UFUNCTION(BlueprintCallable, Category = "Scatter|Utility")
    void ShufflePointStream(
        UPARAM(ref) TArray<FScatterPoint>& Points,
        int32 Seed
    );

    // 均匀（类似 Fibonacci Disk）
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void UniformScatterPoints(
        UPARAM(ref) TArray<FScatterPoint>& Points,
        float BoundaryRadius,
        const FVector& Center,
        int32 Seed = 123,
        float JitterStrength = 0.0f
    );

    // =============================== 松弛 ＆ 聚类 ===============================

    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void ClusterPointsByCenters(
        const TArray<FScatterPoint>& InPoints,
        const TArray<FVector>& Centers,
        float GatherStrength,
        TArray<FScatterPoint>& OutPoints
    );


    // =============================== 贴图生成 =============================== 

    UFUNCTION(BlueprintCallable, Category = "Scatter")
    UTexture2D* BuildScatterPointTexture(
        const TArray<FScatterPoint>& Points,
        float BoundaryRadius,
        const FVector& Center
    );

    // =============================== 特殊poifunction ======================

    // 临时：根据 ClusterID 修正 9xxx 景观 POI_ID
    UFUNCTION(BlueprintCallable, Category = "Scatter|Temp")
    void AdjustLandscapePOIIDByCluster(
        const TArray<FScatterPoint>& InPoints,
        TArray<FScatterPoint>& OutPoints
    );

    // =============================== Debug ===============================

    UFUNCTION(BlueprintCallable, Category = "Scatter|Debug", meta = (WorldContext = "WorldContextObject"))
    void DebugDrawScatterPoints(
        UObject* WorldContextObject,
        FVector Pos,
        float HeightOffset,
        float Radius,
        float Thickness,
        FColor Color
    );

    UFUNCTION(BlueprintCallable, Category = "Scatter|Debug", meta = (WorldContext = "WorldContextObject"))
    void ClearScatterDebugCircles(UObject* WorldContextObject);

    UFUNCTION(
        BlueprintCallable,
        Category = "Scatter|Debug",
        meta = (WorldContext = "WorldContextObject")
    )
    void DebugDrawScatterPointsName(
        UObject* WorldContextObject,
        const TArray<FScatterPoint>& Points,
        float HeightOffset = 50.f,
        float HorizontalOffset = 0.0f,
        float VerticalOffset = 0.0f,
        float FontSize = 700.f,
        FColor Textcolor = FColor::White
    );

    UFUNCTION(BlueprintCallable)
    void SortTagAndCountArray(TArray<FTagAndCount>& TagAndCounts, bool bDescendingOrder = true);
};
