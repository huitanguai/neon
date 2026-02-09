// MemoryMonitorSubsystem.cpp
#include "MemoryMonitorSubsystem.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "PCGSubsystem.h"
#include "Data/PCGBasePointData.h"
#include "Data/PCGPointArrayData.h"
#include "PCGComponent.h"

static TAutoConsoleVariable<bool> CVarMemoryMonitorEnable(
    TEXT("MemoryMonitor"),
    true,  // 默认开启
    TEXT("Enable/Disable memory monitoring system\n")
    TEXT("0 - Disable all memory monitoring\n")
    TEXT("1 - Enable memory monitoring (default)"),
    ECVF_Default
);

// 获取器实现（在cpp文件中定义，不暴露头文件）
namespace ObjectGetters
{
    // 通过PCG子系统高效获取UPCGBasePointData
    static TArray<UObject*> GetPCGPointArrayDatas(UWorld* World)
    {
        TArray<UObject*> Result;

        //if (!World)

        {
            double StartTime = FPlatformTime::Seconds();
            // 没有World，回退到全局遍历
            TSet<UObject*> UniqueSet; // 使用Set去重
            for (TObjectIterator<UPCGPointArrayData> It; It; ++It)
            {
                if (IsValid(*It))
                {
                    UniqueSet.Add(*It);
                }
            }
            double DurationMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
            UE_LOG(LogMemory, Log, TEXT("PCG遍历耗时: %.2fms, 对象数: %d"), DurationMs, UniqueSet.Num());
            Result = UniqueSet.Array();
            return Result;
        }

        // 通过PCG子系统获取
        //if (UPCGSubsystem* PCGSubsystem = UPCGSubsystem::GetInstance(World))
        //{
        //    TSet<UPCGComponent*> AllComponents = PCGSubsystem->GetAllRegisteredComponents();
        //    TSet<UObject*> UniquePointDatas; // 使用TSet去重
        //
        //    for (UPCGComponent* Component : AllComponents)
        //    {
        //        if (!Component || !IsValid(Component)) continue;
        //
        //        // 收集组件中的所有数据（不去重，因为数量很少）
        //        TArray<UPCGData*> AllDataToCheck;
        //
        //        // 收集组件中的所有数据
        //        if (UPCGData* Data = Component->GetPCGData()) AllDataToCheck.Add(Data);
        //        if (UPCGData* InputData = Component->GetInputPCGData()) AllDataToCheck.Add(InputData);
        //        if (UPCGData* ActorData = Component->GetActorPCGData()) AllDataToCheck.Add(ActorData);
        //        if (UPCGData* LandscapeData = Component->GetLandscapePCGData()) AllDataToCheck.Add(LandscapeData);
        //        if (UPCGData* LandscapeHeightData = Component->GetLandscapeHeightPCGData()) AllDataToCheck.Add(LandscapeHeightData);
        //        if (UPCGData* OriginalActorData = Component->GetOriginalActorPCGData()) AllDataToCheck.Add(OriginalActorData);
        //
        //        // 检查所有数据
        //        for (UPCGData* Data : AllDataToCheck)
        //        {
        //            if (Data && IsValid(Data))
        //            {
        //                // 如果是BasePointData
        //                if (UPCGPointArrayData* PointData = Cast<UPCGPointArrayData>(Data))
        //                {
        //                    UniquePointDatas.Add(PointData);
        //                }
        //            }
        //        }
        //    }
        //
        //    // 将TSet转换为TArray
        //    Result = UniquePointDatas.Array();
        //}
        //else
        //{
        //    // 子系统不可用，回退到TObjectIterator并去重
        //    TSet<UObject*> UniqueSet;
        //    for (TObjectIterator<UPCGBasePointData> It; It; ++It)
        //    {
        //        if (*It && IsValid(*It))
        //        {
        //            UniqueSet.Add(*It);
        //        }
        //    }
        //    Result = UniqueSet.Array();
        //}

        return Result;
    }
    

    // StaticMesh获取器
    //static TArray<UObject*> GetStaticMeshes()
    //{
    //    TArray<UObject*> Result;
    //    for (TObjectIterator<UStaticMesh> It; It; ++It)
    //    {
    //        if (*It && IsValid(*It))
    //        {
    //            Result.Add(*It);
    //        }
    //    }
    //    return Result;
    //}
    
    // Texture2D获取器
    //static TArray<UObject*> GetTextures2D()
    //{
    //    TArray<UObject*> Result;
    //    for (TObjectIterator<UTexture2D> It; It; ++It)
    //    {
    //        if (*It && !(*It)->IsPendingKill())
    //        {
    //            Result.Add(*It);
    //        }
    //    }
    //    return Result;
    //}
    
    // 通用获取器模板
    template<typename T>
    static TArray<UObject*> GetObjectsByClass()
    {
        TArray<UObject*> Result;
        for (TObjectIterator<T> It; It; ++It)
        {
            if (*It && !(*It)->IsPendingKill())
            {
                Result.Add(*It);
            }
        }
        return Result;
    }
}


void UMemoryMonitorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    
    MonitorItems.Empty();

    RegisterMonitorItem(
        TEXT("/Script/PCG.PCGPointArrayData"),
        200.0f,
        [this]() { return ObjectGetters::GetPCGPointArrayDatas(this->GetWorld()); }
    );
    // 
    // 示例：注册内置监控项
    //RegisterMonitorItem(
    //    TEXT("/Script/Engine.StaticMesh"),
    //    200.0f,
    //    []() { return ObjectGetters::GetStaticMeshes(); }
    //);
    
    //RegisterMonitorItem(
    //    TEXT("/Script/Engine.Texture2D"),
    //    500.0f,
    //    []() { return ObjectGetters::GetTextures2D(); }
    //);
    
    // 启动定时检查
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            CheckTimerHandle,
            this,
            &UMemoryMonitorSubsystem::CheckMemoryUsage,
            CheckInterval,
            true,
            CheckInterval
        );
    }
    
    UE_LOG(LogMemory, Log, TEXT("ObjectMemoryMonitorSubsystem initialized"));
}

void UMemoryMonitorSubsystem::Deinitialize()
{
    Super::Deinitialize();
    
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(CheckTimerHandle);
    }
    
    MonitorItems.Empty();
    
    UE_LOG(LogMemory, Log, TEXT("ObjectMemoryMonitorSubsystem deinitialized"));
}

void UMemoryMonitorSubsystem::RegisterMonitorItem(
    const FString& ClassName,
    float MemoryThresholdMB,
    TFunction<TArray<UObject*>()> GetObjectsFunc)
{
    // 检查是否已存在
    for (FMonitorItem& Item : MonitorItems)
    {
        if (Item.ClassName == ClassName)
        {
            Item.MemoryThresholdMB = MemoryThresholdMB;
            Item.GetObjectsFunc = GetObjectsFunc;
            UE_LOG(LogMemory, Log, TEXT("Updated monitor item: %s"), *ClassName);
            return;
        }
    }
    
    // 添加新项
    MonitorItems.Add(FMonitorItem(ClassName, MemoryThresholdMB, GetObjectsFunc));
    UE_LOG(LogMemory, Log, TEXT("Registered monitor item: %s (Threshold: %.1fMB)"),
        *ClassName, MemoryThresholdMB);
}

void UMemoryMonitorSubsystem::UpdateThreshold(const FString& ClassName, float NewThresholdMB)
{
    for (FMonitorItem& Item : MonitorItems)
    {
        if (Item.ClassName == ClassName)
        {
            Item.MemoryThresholdMB = NewThresholdMB;
            if (NewThresholdMB <= 0.0f)
            {
                Item.bIsOverThreshold = false;
            }
            UE_LOG(LogMemory, Log, TEXT("Updated threshold for %s: %.1fMB"),
                *ClassName, NewThresholdMB);
            return;
        }
    }
    
    UE_LOG(LogMemory, Warning, TEXT("Class not found: %s"), *ClassName);
}

void UMemoryMonitorSubsystem::CheckMemoryUsage()
{
    // 获取控制台变量的值
    bool bEnabled = CVarMemoryMonitorEnable.GetValueOnGameThread();
    if (!bEnabled)
        return;

    double StartTime = FPlatformTime::Seconds();
    for (FMonitorItem& Item : MonitorItems)
    {
        if (!Item.ShouldMonitor() || !Item.GetObjectsFunc)
            continue;
        
        // 获取所有对象
        TArray<UObject*> Objects = Item.GetObjectsFunc();
        Item.ObjectCount = Objects.Num();
        Item.CurrentMemoryMB = 0.0f;
        
        // 计算总内存
        for (UObject* Obj : Objects)
        {
            Item.CurrentMemoryMB += CalculateObjectMemoryMB(Obj);
        }
        
        // 检查阈值
        Item.bIsOverThreshold = Item.CurrentMemoryMB > Item.MemoryThresholdMB;
        
        UE_LOG(LogMemory, Log, TEXT("[MEMORY] %s: %.1fMB <= %.1fMB (%d objects)"),
            *Item.ClassName,
            Item.CurrentMemoryMB,
            Item.MemoryThresholdMB,
            Item.ObjectCount);

        // 状态变化
        if (Item.CurrentMemoryMB > Item.MemoryThresholdMB)
        {
            if (Item.bIsOverThreshold)
            {
                UE_LOG(LogMemory, Warning, TEXT("[MEMORY WARNING] %s: %.1fMB > %.1fMB (%d objects)"),
                    *Item.ClassName,
                    Item.CurrentMemoryMB,
                    Item.MemoryThresholdMB,
                    Item.ObjectCount);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
                // 在游戏窗口显示红色错误消息
                if (GEngine)
                {
                    FString ErrorMsg = FString::Printf(TEXT("[MEMORY WARNING] %s: %.1fMB > %.1fMB (%d objects)"),
                        *Item.ClassName,
                        Item.CurrentMemoryMB,
                        Item.MemoryThresholdMB,
                        Item.ObjectCount);

                    GEngine->AddOnScreenDebugMessage(
                        -1,                    // Key (-1 表示不基于key，每次都会显示)
                        8.0f,                 // 显示时间（秒）
                        FColor::Red,           // 红色文字
                        ErrorMsg,              // 消息内容
                        false,                 // 是否不输出到日志（false表示同时输出到日志）
                        FVector2D(1.5f, 1.5f)  // 文字缩放
                    );
                }
#endif
            }
            else
            {
                UE_LOG(LogMemory, Log, TEXT("[MEMORY OK] %s: %.1fMB <= %.1fMB (%d objects)"),
                    *Item.ClassName,
                    Item.CurrentMemoryMB,
                    Item.MemoryThresholdMB,
                    Item.ObjectCount);
            }
        }
        
        // 定期输出
        static int32 CheckCount = 0;
        if (CheckCount++ % 5 == 0)
        {
            LogMemoryInfo(Item);
        }
    }
    double DurationMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
    UE_LOG(LogMemory, Log, TEXT("MEM CHECK耗时: %.2fms, 对象数: %d"), DurationMs, MonitorItems.Num());
}

float UMemoryMonitorSubsystem::CalculateObjectMemoryMB(UObject* Object) const
{
    if (!Object) return 0.0f;
    
    FResourceSizeEx ResSize;
    Object->GetResourceSizeEx(ResSize);
    
    // 计算总内存（系统内存 + 显存 + 未知内存）
    int64 TotalBytes = 
        ResSize.GetDedicatedSystemMemoryBytes() +
        ResSize.GetDedicatedVideoMemoryBytes() +
        ResSize.GetUnknownMemoryBytes();
    
    return TotalBytes / (1024.0f * 1024.0f);
}

TArray<FString> UMemoryMonitorSubsystem::GetMonitorResults() const
{
    TArray<FString> Results;
    
    for (const FMonitorItem& Item : MonitorItems)
    {
        if (!Item.ShouldMonitor()) continue;
        
        FString Status = Item.bIsOverThreshold ? TEXT("WARNING") : TEXT("OK");
        FString Result = FString::Printf(TEXT("%s: %s | Memory: %.1f/%.1fMB | Objects: %d"),
            *Item.ClassName,
            *Status,
            Item.CurrentMemoryMB,
            Item.MemoryThresholdMB,
            Item.ObjectCount);
        
        Results.Add(Result);
    }
    
    return Results;
}

bool UMemoryMonitorSubsystem::GetClassMemoryInfo(
    const FString& ClassName, 
    float& OutMemoryMB, 
    int32& OutObjectCount) const
{
    for (const FMonitorItem& Item : MonitorItems)
    {
        if (Item.ClassName == ClassName)
        {
            OutMemoryMB = Item.CurrentMemoryMB;
            OutObjectCount = Item.ObjectCount;
            return true;
        }
    }
    
    return false;
}

TArray<FString> UMemoryMonitorSubsystem::GetActiveWarnings() const
{
    TArray<FString> Warnings;
    
    for (const FMonitorItem& Item : MonitorItems)
    {
        if (Item.bIsOverThreshold && Item.ShouldMonitor())
        {
            Warnings.Add(FString::Printf(TEXT("%s: %.1fMB > %.1fMB"),
                *Item.ClassName,
                Item.CurrentMemoryMB,
                Item.MemoryThresholdMB));
        }
    }
    
    return Warnings;
}

void UMemoryMonitorSubsystem::LogMemoryInfo(const FMonitorItem& Item) const
{
    if (!Item.ShouldMonitor()) return;
    
    UE_LOG(LogMemory, Log, TEXT("[Monitor] %s: %.1fMB / %.1fMB | Objects: %d"),
        *Item.ClassName,
        Item.CurrentMemoryMB,
        Item.MemoryThresholdMB,
        Item.ObjectCount);
}