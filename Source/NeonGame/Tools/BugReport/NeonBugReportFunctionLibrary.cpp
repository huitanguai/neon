// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"
#include "NeonBugReportFunctionLibrary.h"
#include "LyraLogChannels.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Runtime/Engine/Classes/Engine/Engine.h"
#include "Runtime/Engine/Classes/Engine/GameViewportClient.h"
#include "Runtime/Engine/Classes/Engine/World.h"
#include "Runtime/Engine/Public/UnrealClient.h"
#include "Tools/NeonDataReportSetting.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "Tools/NeonLogSetting.h"

FDelegateHandle UNeonBugReportFunctionLibrary::CopyLogAndReportDelegate;

void UNeonBugReportFunctionLibrary::BugReportWithLog(UWorld* World)
{
	FString FileName;
	FDateTime Now  = FDateTime::Now();
	FileName = Now.ToString(TEXT("%Y%m%d_%H%M%S"));
	
	FileName = FileName.Append(TEXT(".png"));
	
	if (!World) return;
	UGameViewportClient* Viewport = World->GetGameViewport();
	
	if (Viewport)
	{
		ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(World);
		if (IsValid(UIManagerSubsystem))
		{
			UIManagerSubsystem->ShowWidget(FName("BugReport"));
		}
		
		CopyLogAndReportDelegate = FScreenshotRequest::OnScreenshotRequestProcessed().AddStatic(&ThisClass::CopyLogAndReport,World,FileName);
		
		FScreenshotRequest::RequestScreenshot(FileName,true,false,false);
	}
}

void UNeonBugReportFunctionLibrary::CopyLogAndReport(UWorld* World, FString PictureName)
{
	FScreenshotRequest::OnScreenshotRequestProcessed().Remove(CopyLogAndReportDelegate);
	
	if (World)
	{
		ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(World);
		if (IsValid(UIManagerSubsystem))
		{
			UIManagerSubsystem->HideWidget(FName("BugReport"));
		}
	}
	

	FString ScreenshotPath = FPaths::ConvertRelativePathToFull(GetDefault<UEngine>()->GameScreenshotSaveDirectory.Path / PictureName);
	if (!FPaths::FileExists(ScreenshotPath))
	{
		NEON_UE_LOG(nullptr, LogNeonTool, Error, TEXT("Screenshot not found: %s"), *ScreenshotPath);
		return;
	}

	//查找log目录下最新的日志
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
	FString TempLogPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectLogDir() / TEXT("Neon_Temp.log"));
	
	if (const UNeonDataReportSetting* Setting = UNeonDataReportSetting::Get())
	{
		FString ServerUrl = "http://" + Setting->LogReportServerUrl;
		FString Username = Setting->LogReportUserName;
		FString Password = Setting->LogReportPassWord;

		if (FPaths::FileExists(ScreenshotPath))
		{
			NEON_UE_LOG(nullptr, LogNeonTool,Display,TEXT("Screenshot save file: %s"), *ScreenshotPath);

			if (!FPaths::FileExists(NeonLogPath))
			{
				NEON_UE_LOG(nullptr, LogNeonTool,Warning,TEXT("NeonLog file does not exist: %s"), *NeonLogPath);
			}

			FString DirectoryPath = FPaths::GetPath(TempLogPath);
			IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    
			if (!PlatformFile.DirectoryExists(*DirectoryPath))
			{
				PlatformFile.CreateDirectoryTree(*DirectoryPath);
			}

			FString PythonPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Setting->GlobalPythonPath);
			FString ScriptPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Setting->GlobalScriptPath / Setting->LogReportPythonFileName + ".py");

			FString Args = FString::Printf(
				TEXT("%s %s %s %s %s %s %s"),
				*ScriptPath,
				*NeonLogPath,
				*TempLogPath,
				*ScreenshotPath,
				*ServerUrl,
				*Username,
				*Password
			);

			NEON_UE_LOG(nullptr, LogNeonTool, Log, TEXT("Call python %s NeonLogPath is %s ScreenshotPath is %s"), *ScriptPath,*NeonLogPath,*ScreenshotPath);
		
			FPlatformProcess::CreateProc(
				*PythonPath,
				*Args,
				true, false, false, nullptr, 0, nullptr, nullptr
			);
		}
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonTool,Log,TEXT("UNeonDataReportSetting is Not Valid"));
	}
	

}


