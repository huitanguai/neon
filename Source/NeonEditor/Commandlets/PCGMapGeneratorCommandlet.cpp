// Fill out your copyright notice in the Description page of Project Settings.


#include "PCGMapGeneratorCommandlet.h"

#include "Editor.h"
#include "ProfilingDebugging/ScopedTimers.h"
#include "Utilities/PCGMapGeneratorContext.h"
#include "Framework/Application/SlateApplication.h"

DEFINE_LOG_CATEGORY_STATIC(LogPCGMapGeneratorCommandlet, All, All);

int32 UPCGMapGeneratorCommandlet::Main(const FString& Params)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UPCGMapGeneratorCommandlet::Main);

	UE_SCOPED_TIMER(TEXT("Execution"), LogPCGMapGeneratorCommandlet, Display);
	
	TArray<FString> Tokens;
	TArray<FString> Switches;
	ParseCommandLine(*Params, Tokens, Switches);

	UE_LOG(LogPCGMapGeneratorCommandlet, Log, TEXT("%s"), *Params);

	for(const FString& Token : Tokens)
	{
		UE_LOG(LogPCGMapGeneratorCommandlet, Log, TEXT("%s"), *Token);
	}
	for (const FString& Switch : Switches)
	{
		UE_LOG(LogPCGMapGeneratorCommandlet, Log, TEXT("%s"), *Switch);
	}

	FEventRef GenerationCompletedEvent(EEventMode::AutoReset);

    int32 ReturnCode = 0;

    // 在 GameThread 上启动 Editor Tick 模拟
    AsyncTask(ENamedThreads::GameThread, [&]()
        {
            
        });

    //// 等待地图生成完成
    //GenerationCompletedEvent.Get();

    //// 清理
    //AsyncTask(ENamedThreads::GameThread, [&]()
    //    {
    //        ;
    //    });
	//FSlateApplication::Create();

	UPCGMapGeneratorContextV3::GeneratePCGMapFromAll();
	//while (UPCGMapGeneratorContextV3::IsGenerating())
	{
		//TickEngine行不通的,因为很多人任务在EditorTick
		//CommandletHelpers::TickEngine();
		//UPCGMapGeneratorContextV3::GetContext()->GetTaskManager().TickTasks();
	};
	return 0;// UPCGMapGeneratorContextV3::GetGeneratedResultCode();
}
