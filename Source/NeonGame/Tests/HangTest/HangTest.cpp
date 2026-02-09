#include "HangTest.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "RenderCore.h"
#include "RHI.h"
#include "RenderingThread.h"
#include "Async/Async.h"

void UHangTest::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    UE_LOG(LogTemp, Log, TEXT("[HangTest] 初始化"));
    RegisterCommands();
}

void UHangTest::Deinitialize()
{
    UnregisterCommands();
    Super::Deinitialize();
}

void UHangTest::RunHangTest(const FString& ThreadType, float Seconds)
{
    Seconds = FMath::Clamp(Seconds, 0.1f, 300.0f); // 限制0.1-300秒

    UE_LOG(LogTemp, Log, TEXT("[HangTest] 开始测试: %s线程 %.1f秒"), *ThreadType, Seconds);

    double StartTime = FPlatformTime::Seconds();

    if (ThreadType.Equals(TEXT("Game"), ESearchCase::IgnoreCase))
    {
        HangGameThread(Seconds);
    }
    else if (ThreadType.Equals(TEXT("Render"), ESearchCase::IgnoreCase))
    {
        HangRenderThread(Seconds);
    }
    else if (ThreadType.Equals(TEXT("RHI"), ESearchCase::IgnoreCase))
    {
        HangRHIThread(Seconds);
    }
    else if (ThreadType.Equals(TEXT("TaskGraph"), ESearchCase::IgnoreCase) ||
        ThreadType.Equals(TEXT("Task"), ESearchCase::IgnoreCase))
    {
        HangTaskGraph(Seconds);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[HangTest] 未知线程类型: %s"), *ThreadType);
        return;
    }

    double ActualTime = FPlatformTime::Seconds() - StartTime;
    UE_LOG(LogTemp, Log, TEXT("[HangTest] 测试完成: 实际耗时 %.2f秒"), ActualTime);
}

void UHangTest::HangGameThread(float Seconds)
{
    UE_LOG(LogTemp, Log, TEXT("[GameThread] 开始Hang %.1f秒..."), Seconds);
    FPlatformProcess::Sleep(Seconds);
    UE_LOG(LogTemp, Log, TEXT("[GameThread] Hang完成"));
}

void UHangTest::HangRenderThread(float Seconds)
{
    UE_LOG(LogTemp, Log, TEXT("[RenderThread] 发送Hang命令 %.1f秒..."), Seconds);

    ENQUEUE_RENDER_COMMAND(FHangTest_RenderThread)(
        [Seconds](FRHICommandListImmediate& RHICmdList)
        {
            UE_LOG(LogTemp, Log, TEXT("[RenderThread] 开始Hang %.1f秒..."), Seconds);
            FPlatformProcess::Sleep(Seconds);
            UE_LOG(LogTemp, Log, TEXT("[RenderThread] Hang完成"));
        });

    FlushRenderingCommands();

    UE_LOG(LogTemp, Log, TEXT("[RenderThread] 命令执行完成"));
}

void UHangTest::HangRHIThread(float Seconds)
{
    UE_LOG(LogTemp, Log, TEXT("[RHIThread] 发送Hang命令 %.1f秒..."), Seconds);

    if (!GDynamicRHI)
    {
        UE_LOG(LogTemp, Warning, TEXT("[RHIThread] RHI未初始化"));
        return;
    }

    FRHICommandListImmediate& RHICmdList = GRHICommandList.GetImmediateCommandList();

    RHICmdList.EnqueueLambda([Seconds](FRHICommandListBase&)
        {
            UE_LOG(LogTemp, Log, TEXT("[RHIThread] 开始Hang %.1f秒..."), Seconds);
            FPlatformProcess::Sleep(Seconds);
            UE_LOG(LogTemp, Log, TEXT("[RHIThread] Hang完成"));
        });

    RHICmdList.ImmediateFlush(EImmediateFlushType::FlushRHIThread);

    UE_LOG(LogTemp, Log, TEXT("[RHIThread] 命令执行完成"));
}

void UHangTest::HangTaskGraph(float Seconds)
{
    UE_LOG(LogTemp, Log, TEXT("[TaskGraph] 创建Hang任务 %.1f秒..."), Seconds);

    TFuture<void> HangTask = Async(EAsyncExecution::ThreadPool,
        [Seconds]()
        {
            UE_LOG(LogTemp, Log, TEXT("[TaskGraph] 开始Hang %.1f秒..."), Seconds);
            FPlatformProcess::Sleep(Seconds);
            UE_LOG(LogTemp, Log, TEXT("[TaskGraph] Hang完成"));
        });

    HangTask.Wait();

    UE_LOG(LogTemp, Log, TEXT("[TaskGraph] 任务执行完成"));
}

// ========== 命令回调函数 ==========

void UHangTest::ExecuteHangTestCommand(const TArray<FString>& Args)
{
    if (Args.Num() < 1)
    {
        UE_LOG(LogTemp, Warning, TEXT("[HangTest] 用法: HangTest <Game|Render|RHI|TaskGraph> [秒数]"));
        return;
    }

    float Seconds = Args.Num() >= 2 ? FCString::Atof(*Args[1]) : 1.0f;
    RunHangTest(Args[0], Seconds);
}

void UHangTest::ExecuteHangGameCommand(const TArray<FString>& Args)
{
    float Seconds = Args.Num() >= 1 ? FCString::Atof(*Args[0]) : 1.0f;
    RunHangTest(TEXT("Game"), Seconds);
}

void UHangTest::ExecuteHangRenderCommand(const TArray<FString>& Args)
{
    float Seconds = Args.Num() >= 1 ? FCString::Atof(*Args[0]) : 1.0f;
    RunHangTest(TEXT("Render"), Seconds);
}

void UHangTest::ExecuteHangRHICommand(const TArray<FString>& Args)
{
    float Seconds = Args.Num() >= 1 ? FCString::Atof(*Args[0]) : 1.0f;
    RunHangTest(TEXT("RHI"), Seconds);
}

void UHangTest::ExecuteHangTaskCommand(const TArray<FString>& Args)
{
    float Seconds = Args.Num() >= 1 ? FCString::Atof(*Args[0]) : 1.0f;
    RunHangTest(TEXT("TaskGraph"), Seconds);
}

// ========== 命令注册 ==========

void UHangTest::RegisterCommands()
{
    IConsoleManager& Console = IConsoleManager::Get();

    // 主命令
    HangTestCmd = Console.RegisterConsoleCommand(
        TEXT("HangTest"),
        TEXT("执行Hang测试\n用法: HangTest <Game|Render|RHI|TaskGraph> [秒数=1.0]"),
        FConsoleCommandWithArgsDelegate::CreateUObject(this, &UHangTest::ExecuteHangTestCommand)
    );

    // 快捷命令
    HangGameCmd = Console.RegisterConsoleCommand(
        TEXT("HangGame"),
        TEXT("游戏线程Hang\n用法: HangGame [秒数=1.0]"),
        FConsoleCommandWithArgsDelegate::CreateUObject(this, &UHangTest::ExecuteHangGameCommand)
    );

    HangRenderCmd = Console.RegisterConsoleCommand(
        TEXT("HangRender"),
        TEXT("渲染线程Hang\n用法: HangRender [秒数=1.0]"),
        FConsoleCommandWithArgsDelegate::CreateUObject(this, &UHangTest::ExecuteHangRenderCommand)
    );

    HangRHICmd = Console.RegisterConsoleCommand(
        TEXT("HangRHI"),
        TEXT("RHI线程Hang\n用法: HangRHI [秒数=1.0]"),
        FConsoleCommandWithArgsDelegate::CreateUObject(this, &UHangTest::ExecuteHangRHICommand)
    );

    HangTaskCmd = Console.RegisterConsoleCommand(
        TEXT("HangTask"),
        TEXT("TaskGraph线程Hang\n用法: HangTask [秒数=1.0]"),
        FConsoleCommandWithArgsDelegate::CreateUObject(this, &UHangTest::ExecuteHangTaskCommand)
    );

    UE_LOG(LogTemp, Log, TEXT("[HangTest] 命令注册完成"));
}

void UHangTest::UnregisterCommands()
{
    IConsoleManager& Console = IConsoleManager::Get();

    if (HangTestCmd)
    {
        Console.UnregisterConsoleObject(HangTestCmd);
        HangTestCmd = nullptr;
    }

    if (HangGameCmd)
    {
        Console.UnregisterConsoleObject(HangGameCmd);
        HangGameCmd = nullptr;
    }

    if (HangRenderCmd)
    {
        Console.UnregisterConsoleObject(HangRenderCmd);
        HangRenderCmd = nullptr;
    }

    if (HangRHICmd)
    {
        Console.UnregisterConsoleObject(HangRHICmd);
        HangRHICmd = nullptr;
    }

    if (HangTaskCmd)
    {
        Console.UnregisterConsoleObject(HangTaskCmd);
        HangTaskCmd = nullptr;
    }
}