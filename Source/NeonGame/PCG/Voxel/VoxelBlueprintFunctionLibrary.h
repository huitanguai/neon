#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/DataTable.h"
#include "LevelInstanceInfoTable.h"
#include "VoxelBlueprintFunctionLibrary.generated.h"

UCLASS(BlueprintType)
class NEONGAME_API UVoxelBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * 从给定的World中获取Landscape并填充LevelInstance信息
     * @param WorldContext - 世界上下文对象
     * @param OutInfo - 输出参数，用于接收Landscape信息
     * @return 是否成功找到Landscape并获取信息
     */
    UFUNCTION(BlueprintCallable, Category = "Landscape", meta = (WorldContext = "WorldContext"))
    static bool GetLandscapeInfoFromWorld(const UWorld* World, UPARAM(ref) FLevelInstanceInfoTable& OutInfo);

    UFUNCTION(BlueprintCallable, Category = "Actor", meta = (WorldContext = "WorldContextObject", DeterminesOutputType = "ActorClass", DynamicOutputParam = "OutActors"))
    static void GetAllActorsOfClass(const UWorld* World, UClass* Class, UPARAM(ref) TArray<AActor*>& OutActors);
};