#include "VoxelBlueprintFunctionLibrary.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"


bool UVoxelBlueprintFunctionLibrary::GetLandscapeInfoFromWorld(const UWorld* World, FLevelInstanceInfoTable& OutInfo)
{
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("GetLandscapeInfoFromWorld: WorldContext is null"));
        return false;
    }

    //UWorld* World = WorldContext;
    //if (!World)
    //{
    //    UE_LOG(LogTemp, Error, TEXT("GetLandscapeInfoFromWorld: Cannot get World from WorldContext"));
    //    return false;
    //}

    // 查找World中的Landscape Actor
    ALandscape* Landscape = nullptr;
    for (TActorIterator<ALandscape> It(World); It; ++It)
    {
        Landscape = *It;
        break; // 只取第一个找到的Landscape
    }

    if (!Landscape)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetLandscapeInfoFromWorld: No Landscape found in World"));
        return false;
    }

    // 获取Landscape信息对象
    ULandscapeInfo* LandscapeInfo = Landscape->GetLandscapeInfo();
    if (!LandscapeInfo)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetLandscapeInfoFromWorld: Landscape has no LandscapeInfo"));
        return false;
    }

    // 1. 获取变换信息
    FTransform LandscapeTransform = Landscape->GetActorTransform();
    OutInfo.Location = LandscapeTransform.GetLocation();
    OutInfo.Rotation = LandscapeTransform.Rotator();
    OutInfo.Scale = LandscapeTransform.GetScale3D();

    // 2. 计算组件数量
    int32 MinX = TNumericLimits<int32>::Max();
    int32 MinY = TNumericLimits<int32>::Max();
    int32 MaxX = TNumericLimits<int32>::Min();
    int32 MaxY = TNumericLimits<int32>::Min();

    int32 ComponentCount = 0;
    for (const auto& ComponentPair : LandscapeInfo->XYtoComponentMap)
    {
        FIntPoint ComponentKey = ComponentPair.Key;
        
        MinX = FMath::Min(MinX, ComponentKey.X);
        MinY = FMath::Min(MinY, ComponentKey.Y);
        MaxX = FMath::Max(MaxX, ComponentKey.X);
        MaxY = FMath::Max(MaxY, ComponentKey.Y);
        
        ComponentCount++;
    }

    if (ComponentCount == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetLandscapeInfoFromWorld: Landscape has no components"));
        return false;
    }

    // 设置组件XY数量
    int32 ComponentNumX = MaxX - MinX + 1;
    int32 ComponentNumY = MaxY - MinY + 1;
    OutInfo.ComponentXY = FVector2D(static_cast<float>(ComponentNumX), static_cast<float>(ComponentNumY));

    // 3. 计算分辨率
    int32 ComponentSizeQuads = LandscapeInfo->ComponentSizeQuads;
    int32 ComponentNumSubsections = LandscapeInfo->ComponentNumSubsections;
    
    if (ComponentSizeQuads > 0 && ComponentNumSubsections > 0)
    {
        // 顶点数 = 组件数 * 每个组件的Quads数 * 子节数 + 1
        int32 TotalVerticesX = ComponentNumX * ComponentSizeQuads * ComponentNumSubsections + 1;
        int32 TotalVerticesY = ComponentNumY * ComponentSizeQuads * ComponentNumSubsections + 1;
        
        OutInfo.ResolutionXY = FVector2D(static_cast<float>(TotalVerticesX), static_cast<float>(TotalVerticesY));
    }
    else
    {
        // 如果没有有效的数据，使用默认值
        OutInfo.ResolutionXY = FVector2D(0.0f, 0.0f);
    }

    UE_LOG(LogTemp, Log, TEXT("Successfully extracted Landscape info:"));
    UE_LOG(LogTemp, Log, TEXT("  Location: %s"), *OutInfo.Location.ToString());
    UE_LOG(LogTemp, Log, TEXT("  Rotation: %s"), *OutInfo.Rotation.ToString());
    UE_LOG(LogTemp, Log, TEXT("  Scale: %s"), *OutInfo.Scale.ToString());
    UE_LOG(LogTemp, Log, TEXT("  ComponentXY: %s"), *OutInfo.ComponentXY.ToString());
    UE_LOG(LogTemp, Log, TEXT("  ResolutionXY: %s"), *OutInfo.ResolutionXY.ToString());

    return true;
}


void UVoxelBlueprintFunctionLibrary::GetAllActorsOfClass(const UWorld* World, UClass* Class, TArray<AActor*>& OutActors)
{
    UGameplayStatics::GetAllActorsOfClass(World, Class, OutActors);
}