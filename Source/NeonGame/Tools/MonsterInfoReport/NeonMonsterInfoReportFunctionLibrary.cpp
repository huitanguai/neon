// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonMonsterInfoReportFunctionLibrary.h"

#include "AI/Character/NeonAICharacter.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NeonSystems/NeonHttp/NeonHttpGameSystem.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Tests/AutomationCommon.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonAILogGameSetting.h"

FString DSLogFullPath;
double ClientLastReportTime = .0f;

double ServerLastReportTime = .0f;

//每个客户端上报日志时间间隔限制  客户端上报日志频率由机器人那边限制
#define ClientReportTimeLimit 8

//服务器上报日志时间间隔限制
#define ServerReportTimeLimit 8

int32 LogIndex = 0;

bool UNeonMonsterInfoReportFunctionLibrary::SetDSLogFullPath(FString DSLogURL)
{
	DSLogFullPath = DSLogURL;
	return true;
}

void UNeonMonsterInfoReportFunctionLibrary::ClientReportMonsterInfoByViewCenter(const UObject* WorldContextObject)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	APlayerController* LocalController = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	if (!LocalController)
	{
		return;
	}

	int32 ViewportSizeX, ViewportSizeY;
	LocalController->GetViewportSize(ViewportSizeX, ViewportSizeY);
	FVector2D CenterLocation(ViewportSizeX * 0.5f, ViewportSizeY * 0.5f);

	FVector WorldLocation;
	FVector WorldDir;
	UGameplayStatics::DeprojectScreenToWorld(LocalController, CenterLocation, WorldLocation, WorldDir);
	FVector EndPos = WorldLocation + WorldDir.GetSafeNormal() * 100000.0f;

	TArray<AActor*> IgnoreTargets;
	APawn* LocalPawn = LocalController->K2_GetPawn();
	IgnoreTargets.Add(LocalPawn);
	TArray<FHitResult> HitResults;
	//屏幕中心位置 打射线命中的第一个怪

	ETraceTypeQuery TraceTypeQuery = ETraceTypeQuery::TraceTypeQuery1;
	if (const UNeonAILogGameSetting* LogCategoryConfig = GetDefault<UNeonAILogGameSetting>())
	{
		TraceTypeQuery = LogCategoryConfig->TraceTypeQuery;
	}
	
	UKismetSystemLibrary::LineTraceMulti(WorldContextObject, WorldLocation, EndPos, TraceTypeQuery, false, IgnoreTargets, EDrawDebugTrace::None, HitResults, true);

	ANeonAICharacter* HitMonster = nullptr;
	for (auto& Ele : HitResults)
	{
		if (ANeonAICharacter* HitTarget = Cast<ANeonAICharacter>(Ele.GetActor()))
		{
			HitMonster = HitTarget;
			break;
		}
	}

	if (!HitMonster)
	{
		return;
	}

	if (ClientLastReportTime > .0f)
	{
		double DeltaTime = LocalController->GetWorld()->GetTimeSeconds() - ClientLastReportTime;
		if (DeltaTime < ClientReportTimeLimit)
		{
			//客户端上报太频繁
			return;
		}
	}
	ClientLastReportTime = LocalController->GetWorld()->GetTimeSeconds();

	//客户端日志路径
	FString LogDir = FPaths::ProjectLogDir();
	TArray<FString> LogFiles;
	IFileManager::Get().FindFiles(LogFiles, *LogDir, TEXT("log"));

	FDateTime MaxTime;
	FString LatestLogFile;
	for (const FString& LogFileName : LogFiles)
	{
		FString FullPath = LogDir / LogFileName;
		FDateTime FileTime = IFileManager::Get().GetTimeStamp(*FullPath);
		if (FileTime > MaxTime)
		{
			MaxTime = FileTime;
			LatestLogFile = FullPath;
		}
	}
	
	FString NeonLogPath = FPaths::ConvertRelativePathToFull(LatestLogFile);
	

	//客户端玩家名字
	FString ComputeName = FString(FPlatformProcess::ComputerName());
	FString Title = "ClientComputerName:" + ComputeName;

	if (ALyraPlayerState* PlayerState = LocalController->GetPlayerState<ALyraPlayerState>())
	{
		Title = "PlayerName:" + PlayerState->GetPlayerName();
	}
	
	//客户端上报
	if (const UNeonAILogGameSetting* LogCategoryConfig = GetDefault<UNeonAILogGameSetting>())
	{
		ReportInfoByPython(WorldContextObject, NeonLogPath, Title, "Neon_MonsterInfoReportWithLog", HitMonster->GetName(), LogCategoryConfig->ClientMonsterLogFileName + "_" +FString::FromInt(LogIndex));
		LogIndex++;
	}
	
	if (LocalController->GetWorld()->IsNetMode(NM_Standalone))
	{
		return;
	}

	if (!DSLogFullPath.IsEmpty())
	{
		//获取怪物在云服务器上的名字
		if (ALyraPlayerController* RpcController = Cast<ALyraPlayerController>(LocalController))
		{
			RpcController->ReqGetServerMonsterName(HitMonster);
		}	
	}
	
#endif
}

void UNeonMonsterInfoReportFunctionLibrary::ServerReportMonsterInfo(const UObject* WorldContextObject, FString MonsterName)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	//DS返回客户端怪物在DS上的Name 客户端去固定网站上下载对应DS日志  根据返回的Name做筛选
	if (ServerLastReportTime > .0f)
	{
		double DeltaTime = WorldContextObject->GetWorld()->GetTimeSeconds() - ServerLastReportTime;
		if (DeltaTime < ServerReportTimeLimit)
		{
			return;
		}
	}
	ServerLastReportTime = WorldContextObject->GetWorld()->GetTimeSeconds() - ServerLastReportTime;
	FString LogDir = FPaths::ProjectLogDir();
	LogDir = LogDir + "DSServer.log";
	
	//拼接日志网站, 下载日志到本地后再上报
	if (const UNeonAILogGameSetting* LogCategoryConfig = GetDefault<UNeonAILogGameSetting>())
	{
		FString Left, Right;
		DSLogFullPath.Split("NeonServerLog", &Left,  &Right);

		FString NewRight;
		Right.Split("DsLinux", &Left,  &NewRight);
		
		FString EncodedPath = FPlatformHttp::UrlEncode(NewRight);
		
		FString URL = "http://" + LogCategoryConfig->DSLogBasePath + "/NeonServerLog" + Left + "DsLinux" + EncodedPath;
		
		DownloadFileAndReportInfo(WorldContextObject, URL, LogDir, MonsterName);
	}

#endif
}


void UNeonMonsterInfoReportFunctionLibrary::ReportInfoByPython(const UObject* WorldContextObject, FString ChooseLogPath, FString Title, FString PythonScriptFileName, FString MonsterName, FString FileName)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	
	FString PythonPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("ThirdParty/Python/python.exe"));
	FString Temp = "Tools/DataReport/" + PythonScriptFileName + ".py";
	FString ScriptPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Temp);


	FString LogDir = FPaths::ProjectLogDir();
	FString WriteLogPath = LogDir + FileName + ".log";
	
	FString Args = FString::Printf(TEXT("%s %s %s %s %s"),
		*ScriptPath,
		*ChooseLogPath,
		*MonsterName,
		*Title,
		*WriteLogPath
		);

	void* ReadPipe = nullptr;
	void* WritePipe = nullptr;
	FPlatformProcess::CreatePipe(ReadPipe, WritePipe);

	
	FProcHandle ProcHandle = FPlatformProcess::CreateProc(
			*PythonPath,
			*Args,
			true, false, false, nullptr, 0, nullptr, WritePipe, ReadPipe
		);
	
#endif
}

void UNeonMonsterInfoReportFunctionLibrary::DownloadFileAndReportInfo(const UObject* WorldContextObject, const FString& URL, const FString& SavePath, FString MonsterName)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	// 创建HTTP请求
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> HttpRequest = FHttpModule::Get().CreateRequest();
	
	HttpRequest->SetURL(URL);
	HttpRequest->SetVerb("GET");
     
	// 设置回调函数
	HttpRequest->OnProcessRequestComplete().BindWeakLambda(WorldContextObject, [SavePath, WorldContextObject, MonsterName](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess)
	{
		if (bSuccess && Response.IsValid())
		{
			const TArray<uint8>& Data = Response->GetContent();
			FFileHelper::SaveArrayToFile(Data, *SavePath);
			
			if (const UNeonAILogGameSetting* LogCategoryConfig = GetDefault<UNeonAILogGameSetting>())
			{
				//客户端玩家名字
				if (APlayerController* LocalController = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
				{
					if (ALyraPlayerState* PlayerState = LocalController->GetPlayerState<ALyraPlayerState>())
					{
						FString Title = "PlayerName:" + PlayerState->GetPlayerName();
						ReportInfoByPython(WorldContextObject, SavePath, Title, "Neon_MonsterInfoReportWithLog", MonsterName, LogCategoryConfig->ServerMonsterLogFileName + "_" + FString::FromInt(LogIndex));
					}
				}
			}
		}
	});
     
	HttpRequest->ProcessRequest();
	
#endif
}
