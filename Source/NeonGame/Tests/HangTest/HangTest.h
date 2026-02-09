#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "HAL/Thread.h"
#include "HAL/IConsoleManager.h"
#include "HangTest.generated.h"

/**
 * UE5核心线程Hang测试工具（使用秒为单位）
 */
UCLASS()
class UHangTest : public UEngineSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** 执行Hang测试 */
    UFUNCTION(BlueprintCallable, Category = "HangTest")
    void RunHangTest(const FString& ThreadType, float Seconds = 1.0f);

private:
    /** 线程测试 */
    void HangGameThread(float Seconds);
    void HangRenderThread(float Seconds);
    void HangRHIThread(float Seconds);
    void HangTaskGraph(float Seconds);

    /** 控制台命令回调函数 */
    void ExecuteHangTestCommand(const TArray<FString>& Args);
    void ExecuteHangGameCommand(const TArray<FString>& Args);
    void ExecuteHangRenderCommand(const TArray<FString>& Args);
    void ExecuteHangRHICommand(const TArray<FString>& Args);
    void ExecuteHangTaskCommand(const TArray<FString>& Args);

    /** 控制台命令 */
    void RegisterCommands();
    void UnregisterCommands();

private:
    /** 命令句柄 */
    IConsoleCommand* HangTestCmd = nullptr;
    IConsoleCommand* HangGameCmd = nullptr;
    IConsoleCommand* HangRenderCmd = nullptr;
    IConsoleCommand* HangRHICmd = nullptr;
    IConsoleCommand* HangTaskCmd = nullptr;
};