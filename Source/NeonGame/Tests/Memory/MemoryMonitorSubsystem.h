// ObjectMemoryMonitorSubsystem.h
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MemoryMonitorSubsystem.generated.h"

// 监控项配置
USTRUCT()
struct FMonitorItem
{
    GENERATED_BODY()
    
    // 要监控的类名（完整路径，如"/Script/Engine.StaticMesh"）
    UPROPERTY()
    FString ClassName;
    
    // 内存警告阈值（MB），0表示不监控
    UPROPERTY()
    float MemoryThresholdMB = 100.0f;
    
    // 获取该类的所有对象（通过对应的获取器）
    TFunction<TArray<UObject*>()> GetObjectsFunc;
    
    // 当前内存使用（MB）
    UPROPERTY()
    float CurrentMemoryMB = 0.0f;
    
    // 当前对象数量
    UPROPERTY()
    int32 ObjectCount = 0;
    
    // 是否超过阈值
    UPROPERTY()
    bool bIsOverThreshold = false;
    
    FMonitorItem() = default;
    
    FMonitorItem(const FString& InClassName, float InThresholdMB, TFunction<TArray<UObject*>()> InFunc)
        : ClassName(InClassName)
        , MemoryThresholdMB(InThresholdMB)
        , GetObjectsFunc(InFunc)
    {}
    
    bool ShouldMonitor() const
    {
        return !ClassName.IsEmpty() && MemoryThresholdMB > 0.0f;
    }
};

/**
 * 简洁的UObject内存监控子系统
 */
UCLASS()
class UMemoryMonitorSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    
    // 注册监控项
    void RegisterMonitorItem(
        const FString& ClassName,
        float MemoryThresholdMB,
        TFunction<TArray<UObject*>()> GetObjectsFunc
    );
    
    // 更新监控阈值
    UFUNCTION(BlueprintCallable, Category = "Object Memory Monitor")
    void UpdateThreshold(const FString& ClassName, float NewThresholdMB);
    
    // 获取监控结果
    UFUNCTION(BlueprintCallable, Category = "Object Memory Monitor")
    TArray<FString> GetMonitorResults() const;
    
    // 执行内存检查
    UFUNCTION(BlueprintCallable, Category = "Object Memory Monitor")
    void CheckMemoryUsage();
    
    // 获取特定类的内存使用
    UFUNCTION(BlueprintCallable, Category = "Object Memory Monitor")
    bool GetClassMemoryInfo(const FString& ClassName, float& OutMemoryMB, int32& OutObjectCount) const;
    
    // 获取所有活动警告
    UFUNCTION(BlueprintCallable, Category = "Object Memory Monitor")
    TArray<FString> GetActiveWarnings() const;

 
    
private:
    // 计算对象的内存使用（MB）
    float CalculateObjectMemoryMB(UObject* Object) const;
    
    // 输出日志
    void LogMemoryInfo(const FMonitorItem& Item) const;
    
private:
    // 监控项列表
    TArray<FMonitorItem> MonitorItems;
    
    // 定时器句柄
    FTimerHandle CheckTimerHandle;
    
    // 检查间隔（秒）
    float CheckInterval = 10.0f;
};