// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonHadesDownloaderSubsystem.h"

#define ENABLE_HADES_DOWNLOADER (!UE_SERVER && PLATFORM_WINDOWS)
#if ENABLE_HADES_DOWNLOADER
#include "FHadesDownloadAPI.h"
#include "FhadesJsonUtil.h"
#include "FHadesTgrpAPI.h"
#endif

#include "IPlatformFilePak.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "NeonSystems/NeonGSDK/NeonGSDKSubsystem.h"
#include "Tools/NeonLogSetting.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeonHades, Log, All);

namespace NeonHadesPatchSubsystemInternal
{
bool MountPakFile(const FString& PakFilePath, int32 Priority = 0, const FString& MountPoint = FString());

static bool GEnableTgrp = true;

static FAutoConsoleCommandWithWorldArgsAndOutputDevice HadesPatchTestCommand(
	TEXT("hades.test.Download"),
	TEXT("HadesPatchTest download: url savePath"),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(
		[](const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
		{
			Output.Log(TEXT("HadesPatchTest"));
			for (int i = 0; i < Args.Num(); i++)
			{
				Output.Log(FString::Printf(TEXT("\t%d %s"), i, *Args[i]));
			}

			if (Args.Num() == 2 && World && World->GetGameInstance())
			{
				if (auto* PatchSubsystem = UGameInstance::GetSubsystem<UNeonHadesDownloaderSubsystem>(
					World->GetGameInstance()))
				{
					PatchSubsystem->Download(Args[0].TrimQuotes(), Args[1].TrimQuotes());
				}
			}
		}
	)
);

static FAutoConsoleVariableRef CVarHadesPatchTest(
	TEXT("hades.tgrp.enable"),
	GEnableTgrp,
	TEXT("whether enable tgrp download; 0 (default)"),
	ECVF_Default
);

static FAutoConsoleCommandWithArgsAndOutputDevice HadesTestMountPak(
	TEXT("hades.test.MountPak"),
	TEXT("hades.test.MountPak file/to/pak [mountPoint]"),
	FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(
		[](const TArray<FString>& Args, FOutputDevice& Output)
		{
			switch (Args.Num())
			{
				case 1:
					MountPakFile(Args[0]);
					break;
				case 2:
					MountPakFile(Args[0], 0, Args[1]);
					break;
				default:
					Output.Log(TEXT("HadesTestMountPak: Invalid args"));
					//UE_LOG(LogNeonHades, Error, TEXT("HadesTestMountPak: Invalid args"));
			}
		}
	)
);

bool MountPakFile(const FString& PakFilePath, int32 Priority, const FString& MountPoint)
{
	// IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	// Create a pak platform file and mount the feature pack file.
	FPakPlatformFile PakPlatformFile;
	PakPlatformFile.Initialize(&FPlatformFileManager::Get().GetPlatformFile(), TEXT(""));
	// PakPlatformFile.Unmount()
	return PakPlatformFile.Mount(*PakFilePath, Priority, *MountPoint);
}

FString ExtractPathFromUrl(const FString& FullUrl)
{
	// 查找协议结束的位置
	int32 ProtocolEnd = FullUrl.Find(TEXT("://"));
	if (ProtocolEnd != INDEX_NONE)
	{
		// 从协议结束后开始查找主机名结束的标记 "/"
		int32 HostStart = ProtocolEnd + 3;
		int32 PathStart = FullUrl.Find(TEXT("/"), ESearchCase::CaseSensitive, ESearchDir::FromStart, HostStart);
        
		if (PathStart != INDEX_NONE)
		{
			// 返回路径部分（包括查询参数）
			return FullUrl.Mid(PathStart);
		}
		// 如果没有路径，只返回根路径
		return TEXT("/");
	}
    
	// 如果不是标准 URL 格式，尝试查找第一个 "/"
	int32 FirstSlash = FullUrl.Find(TEXT("/"));
	if (FirstSlash != INDEX_NONE)
	{
		return FullUrl.Mid(FirstSlash);
	}
    
	return TEXT("/");
}

uint32 GetUrlHash(const FString& UrlString)
{
	auto UrlPath = ExtractPathFromUrl(UrlString);
	return GetTypeHash(UrlPath);
}

FString MakeUrlLinkTgrpId(const FString& UrlString)
{
	return FString::Printf(TEXT("Tgrp%u"), GetUrlHash(UrlString));
}

}

bool UNeonHadesDownloaderSubsystem::InitializeReal(const FString& AppId, const FString& AppChannel, const FString& DeviceId, int ServerRegion, bool HasGSDK)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s %s %s %s %d %d"), *FString(__FUNCTION__), *AppId, *AppChannel, *DeviceId, ServerRegion, HasGSDK);
	if (bInitialized)
	{
		return false;
	}
	FHadesDependParam Param{};
	Param.appId = AppId;
	Param.appChannel = AppChannel;
	Param.deviceId = DeviceId;
	Param.serverRegion = ServerRegion;
	Param.hasGSDK = HasGSDK;
	FHadesDownloadAPI::InitHades(Param);
	bInitialized = true;
#endif

	return true;
}

FHadesDownloadTaskData UNeonHadesDownloaderSubsystem::Download(const FString& Url, const FString& RelativeSaveFolderPath)
{
	FHadesDownloadTaskData RetTaskData;
	RetTaskData.TaskID = 0;
	RetTaskData.DownloadUrl = Url;
	RetTaskData.RelativeSaveFolderPath = RelativeSaveFolderPath;
	
#if ENABLE_HADES_DOWNLOADER
	// static bool bInitHades = [World = InWorld]()->bool
	// {
	// 	if (World && World->GetGameInstance())
	// 	{
	// 		if (auto* PatchSubsystem = UGameInstance::GetSubsystem<UNeonHadesDownloaderSubsystem>(World->GetGameInstance()))
	// 		{
	// 			if (!PatchSubsystem->bInitialized)
	// 			{
	// 				PatchSubsystem->InitializeReal(TEXT("811577"), TEXT(""), TEXT("unknow-device"), 0, false);
	// 			}
	//
	// 			if (PatchSubsystem->bInitialized)
	// 			{
	// 				PatchSubsystem->BindingHadesCallbacks();
	// 			}
	// 		}
	// 	}
	// 	return true;
	// }();
	// (void)bInitHades;
	
	if (!bInitialized)
	{
		UE_LOG(LogNeonHades, Error, TEXT("NeonHades not initialized, can't download url:%s!!!!"), *Url);
		return RetTaskData;
	}
	
	BindingHadesCallbacks();
	
	// 1. url-ext for tgrp or normal downloading
	// 1. tgrpId from URL-path
	if (NeonHadesPatchSubsystemInternal::GEnableTgrp && Url.EndsWith(TEXT(".tgrp"), ESearchCase::IgnoreCase))
	{
		const FString SavedDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
		const FString AbsoluteSavedDir = IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*SavedDir);

		const auto TgrpName = NeonHadesPatchSubsystemInternal::MakeUrlLinkTgrpId(Url);
		const int32 TgrpId = FHadesTgrpAPI::ObtainTgrpDownloader(TgrpName, *AbsoluteSavedDir, RelativeSaveFolderPath);

		FHadesTgrpInitParam InitParam{};
		InitParam.url = Url;
		InitParam.checkLocalRes = true;
		// https://lf11-neoncdn-cn.dailygn.com/obj/sf-game-lf/gdl_app_811577/test/Maps/PCG/PCGMapsChunk-WindowsClient/client.tgrp tencent
		// https://lf26-neoncdn-cn.dailygn.com/obj/sf-game-lf/gdl_app_811577/test/Maps/PCG/PCGMapsChunk-WindowsClient/client.tgrp huawei
		// https://lf3-neoncdn-cn.dailygn.com/obj/sf-game-lf/gdl_app_811577/test/Maps/PCG/PCGMapsChunk-WindowsClient/client.tgrp aliyun
		InitParam.backupHosts.Add(TEXT("lf11-neoncdn-cn.dailygn.com"));
		InitParam.backupHosts.Add(TEXT("lf26-neoncdn-cn.dailygn.com"));
		InitParam.backupHosts.Add(TEXT("lf3-neoncdn-cn.dailygn.com"));
		InitParam.backupHosts.Add(TEXT("lf5-neoncdn-cn.dailygn.com"));
		
		FHadesTgrpAPI::InitTgrpDownloader(TgrpId, InitParam);
		TgrpTasks.Add(TgrpId, FNeonTgrpTaskData{Url, RelativeSaveFolderPath, ENeonHadesTgrpState::Initializing, FDateTime::Now()});
		
		RetTaskData.TaskID = TgrpId;
		RetTaskData.EngineSaveFolderPath = FPaths::Combine(SavedDir, RelativeSaveFolderPath);
		RetTaskData.AbsSaveFolderPath = FPaths::Combine(AbsoluteSavedDir, RelativeSaveFolderPath);
	}
	else
	{
		const FString SavedDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
		const FString PatchFile = FPaths::Combine(SavedDir, RelativeSaveFolderPath);
		IFileManager::Get().Delete(*PatchFile, false, true);
		auto FileName = FPaths::GetCleanFilename(PatchFile);

		FHadesDownloadTaskConfig taskConfig;
		taskConfig.url = Url;
		taskConfig.name = FileName;
		taskConfig.savePath = IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*SavedDir);
		taskConfig.overWrite = true;
		taskConfig.autoResume = true;
		taskConfig.notificationName = TEXT("DownLoad PatchVersion File");
		const int TaskId = FHadesDownloadAPI::Create(taskConfig);
		UE_LOG(LogNeonHades, Display, TEXT("download %s from %s, with taskId: %d"), *FileName, *Url, TaskId);
		UE_LOG(LogNeonHades, Display, TEXT("-> %s"), *taskConfig.savePath);
		
		RetTaskData.TaskID = TaskId;
		RetTaskData.EngineSaveFolderPath = FPaths::Combine(SavedDir, RelativeSaveFolderPath);
		RetTaskData.AbsSaveFolderPath = FPaths::Combine(taskConfig.savePath, RelativeSaveFolderPath);
		
		if (TaskId != 0)
		{
			FHadesDownloadAPI::Start(TaskId);
		}
	}
#endif
	return RetTaskData;
}

void UNeonHadesDownloaderSubsystem::Cancel(int TaskId, bool DeleteFile)
{
#if ENABLE_HADES_DOWNLOADER
	if (bInitialized)
	{
		FHadesDownloadAPI::Cancel(TaskId, DeleteFile);
	}
#endif
}

// 服务器禁止动态更新功能
bool UNeonHadesDownloaderSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if ENABLE_HADES_DOWNLOADER
	const auto* GameInstance = CastChecked<UGameInstance>(Outer);
	if (GameInstance && !GameInstance->IsDedicatedServerInstance())
	{
		return true;
	}

	return false;
#else
	return false;
#endif
}

void UNeonHadesDownloaderSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNeonHadesDownloaderSubsystem::BindingHadesCallbacks()
{
#if ENABLE_HADES_DOWNLOADER
	// 设置下载回调
	FHadesDownloadAPI::SetMultiDownloadCallback(FHadesMultiDownloadCallbackDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnLoadPatchInfoProgress));
	FHadesDownloadAPI::SetDownloadCallback(FHadesDownloadCallbackDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnDownLoadPatchFile));
	FHadesDownloadAPI::SetDownloadCallback(FHadesDownloadCallbackDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnLoadPatchInfo));
	FHadesDownloadAPI::SetEventCallback(FHadesEventCallbackDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnHadesEvent));
	FHadesDownloadAPI::SetDownloadCallback(FHadesDownloadCallbackDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnDownLoadPatchFiles));

	FHadesTgrpAPI::SetTgrpInitProgressCallback(FHadesTgrpInitProgressDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnHadesTgrpInitProgress));
	FHadesTgrpAPI::SetTgrpInitSuccCallback(FHadesTgrpInitSuccDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpInitSucceed));
	FHadesTgrpAPI::SetTgrpInitFailCallback(FHadesTgrpInitFailDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpInitFailed));
	
	FHadesTgrpAPI::SetTgrpBatchStartCallback(FHadesTgrpBatchStartDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpBatchStart));
	FHadesTgrpAPI::SetTgrpBatchProgressCallback(FHadesTgrpBatchProgressDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpBatchProgressInfo));
	FHadesTgrpAPI::SetTgrpBatchEndCallback(FHadesTgrpBatchEndDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpBatchEnd));
	
	FHadesTgrpAPI::SetTgrpResCheckStartCallback(FHadesTgrpResCheckStartDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpResCheckStart));
	FHadesTgrpAPI::SetTgrpResCheckProgressCallback(FHadesTgrpResCheckProgressDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpResCheckProgress));
	FHadesTgrpAPI::SetTgrpResCheckEndCallback(FHadesTgrpResCheckEndDelegate::CreateUObject(this, &UNeonHadesDownloaderSubsystem::OnTgrpResCheckEnd));
#endif
}

void UNeonHadesDownloaderSubsystem::LoadPatchInfo()
{
// 	const FString savedDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
// 	const FString patchFile = FPaths::Combine(savedDir, TEXT("PatchVersion.json"));
// 	IFileManager::Get().Delete(*patchFile, false, true);
// 
// 	FHadesDownloadTaskConfig taskConfig;
// 	taskConfig.url = PatchServerUrl;
// 	taskConfig.name = TEXT("PatchVersion.json");
// 	taskConfig.savePath = IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*savedDir);
// 	taskConfig.overWrite = true;
// 	taskConfig.autoResume = true;
// 	taskConfig.notificationName = TEXT("DownLoad PatchVersion File");
// 	const int TaskId = FHadesDownloadAPI::Create(taskConfig);
// 	if (TaskId == 0)
// 	{
// 		UE_LOG(LogHadesDownloader, Error, TEXT("failed to create task for downloading %s "), *patchFile);
// 		return;
// 	}
// 	FHadesDownloadAPI::Start(TaskId);
// 
// 	HadesPatchState = EHadesPatchState::LoadPatchVersion;
}

void UNeonHadesDownloaderSubsystem::OnLoadPatchInfoProgress(const FHadesDownloadMultiInfo& Info)
{
//	if (Info.status < FHadesDownloadStatus::Idle)
//	{
//		if (Info.status == FHadesDownloadStatus::Succeed)
//		{
//			if (const FLevelChunkInfo* LevelChunkInfo = LevelChunks.FindByPredicate([Info](const FLevelChunkInfo& levelChunkInfo) -> bool {
//				return  levelChunkInfo.GameLevel.Compare(Info.notificationName, ESearchCase::IgnoreCase) == 0; }))
//			{
//				const FString pakPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Paks"));
//				for (const FChunkFileInfo& ChunkFileInfo : LevelChunkInfo->LevelChunks)
//				{
//					if (ChunkFileInfo.PakFile.IsEmpty() == false)
//					{
//						const FString tmpFile = FPaths::Combine(pakPath, ChunkFileInfo.PakFile + TEXT(".tmp"));
//						if (FPaths::FileExists(*tmpFile))
//						{
//							// 下载完成后修改文件名称
//							FPlatformFileManager::Get().GetPlatformFile().MoveFile(*FPaths::Combine(pakPath, ChunkFileInfo.PakFile), *tmpFile);
//						}
//					}
//				}
//
//				const_cast<FLevelChunkInfo*>(LevelChunkInfo)->bIsReady = true;
//				// 挂载pak文件
//				FPakPlatformFile* PakPlatform = static_cast<FPakPlatformFile*>(FPlatformFileManager::Get().FindPlatformFile(TEXT("PakFile")));
//				if (PakPlatform != nullptr)
//				{
//					TArray<FString> PakFolders;
//					PakPlatform->GetPakFolders(FCommandLine::Get(), PakFolders);
//					FCoreDelegates::OnMountAllPakFiles.Execute(PakFolders);
//				}
//			}
//		}
//		else
//		{
//			// 下载失败
//		}
//
//		HadesPatchState = EHadesPatchState::Idle;
//	}
//	else
//	{
//		// 批量下载进行中
//		if (Info.status == FHadesDownloadStatus::Progress)
//		{
//			HadesDownloadProcess.Broadcast(Info.notificationName, float(Info.downloadedSize / (double)Info.totalSize));
//		}
//		else
//		{
//			HadesDownloadProcess.Broadcast(Info.notificationName, .0f);
//		}
//	}
}

void UNeonHadesDownloaderSubsystem::OnDownLoadPatchFile(const FHadesDownloadInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	static FString Func{__FUNCTION__};
	if (Info.status < FHadesDownloadStatus::Idle)
	{
		// 测试sdk下载是否正常
		if (Info.status == FHadesDownloadStatus::Succeed)
		{
			// HadesPatchState = EHadesPatchState::Idle;
			UE_LOG(LogNeonHades, Display, TEXT("%s: %lld %s %s"), *Func, Info.downloadedSize, *Info.filePath, *Info.fileName);
			HadesDownloadProcess.Broadcast(Info.filePath, 0);
		}
		else if (Info.status == FHadesDownloadStatus::Failed)
		{
			UE_LOG(LogNeonHades, Error, TEXT("%s: %lld %s %s"), *Func, Info.downloadedSize, *Info.filePath, *Info.fileName);
			UE_LOG(LogNeonHades, Error, TEXT("errorMsg: %s"), *Info.errorMsg);
		}
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnDownLoadPatchFiles(const FHadesDownloadInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	if (Info.status < FHadesDownloadStatus::Idle)
	{
		/*// 版本文件下载成功
		if (Info.status == FHadesDownloadStatus::Succeed)
		{
			const FString patchVersionFile = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("PatchVersion.json"));
			// 加载json文件转换数据FLevelChunkInfo
			FString JsonString;
			FFileHelper::LoadFileToString(JsonString, *patchVersionFile);
			TSharedPtr<FJsonValue> JsonValue;
			TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonString);
			if (FJsonSerializer::Deserialize(JsonReader, JsonValue) && JsonValue.IsValid())
			{
				for (const TSharedPtr<FJsonValue>& CurrentJsonValue : JsonValue->AsArray())
				{
					const TSharedPtr<FJsonObject> JsonObject = CurrentJsonValue->AsObject();
					if (JsonObject.IsValid())
					{
						FLevelChunkInfo levelChunkInfo;
						levelChunkInfo.GameLevel = JsonObject->GetStringField(TEXT("GameLevel"));
						for (const TSharedPtr<FJsonValue>& LevelChunkJsonValue : JsonObject->GetArrayField(TEXT("LevelChunks")))
						{
							const TSharedPtr<FJsonObject> LevelChunkJsonObject = LevelChunkJsonValue->AsObject();
							if (LevelChunkJsonObject.IsValid())
							{
								FChunkFileInfo chunkFileInfo;
								chunkFileInfo.PakFile = LevelChunkJsonObject->GetStringField(TEXT("PakFile"));
								chunkFileInfo.ChunkUrl = LevelChunkJsonObject->GetStringField(TEXT("ChunkUrl"));
								chunkFileInfo.FileMD5Sum = LevelChunkJsonObject->GetStringField(TEXT("FileMD5Sum"));
								chunkFileInfo.FileLength = LevelChunkJsonObject->GetIntegerField(TEXT("FileLength"));

								levelChunkInfo.LevelChunks.Add(chunkFileInfo);
							}
						}

						LevelChunks.Add(levelChunkInfo);
					}
				}
			}
		}

		HadesPatchState = EHadesPatchState::Idle;

		// 测试sdk下载是否正常
		if (Info.status == FHadesDownloadStatus::Succeed)
		{
			if (CheckGameLevelReady(TEXT("PCG_Houdini_Base4")) == false)
			{
				DownloadGameLevel(TEXT("PCG_Houdini_Base4"));
			}
		} // */
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnLoadPatchInfo(const FHadesDownloadInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
// 	if (Info.status < FHadesDownloadStatus::Idle)
// 	{
// 		// 版本文件下载成功
// 		if (Info.status == FHadesDownloadStatus::Succeed)
// 		{
// 			const FString patchVersionFile = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("PatchVersion.json"));
// 			// 加载json文件转换数据FLevelChunkInfo
// 			FString JsonString;
// 			FFileHelper::LoadFileToString(JsonString, *patchVersionFile);
// 			TSharedPtr<FJsonValue> JsonValue;
// 			TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonString);
// 			if (FJsonSerializer::Deserialize(JsonReader, JsonValue) && JsonValue.IsValid())
// 			{
// 				for (const TSharedPtr<FJsonValue>& CurrentJsonValue : JsonValue->AsArray())
// 				{
// 					const TSharedPtr<FJsonObject> JsonObject = CurrentJsonValue->AsObject();
// 					if (JsonObject.IsValid())
// 					{
// 						FLevelChunkInfo levelChunkInfo;
// 						levelChunkInfo.GameLevel = JsonObject->GetStringField(TEXT("GameLevel"));
// 						for (const TSharedPtr<FJsonValue>& LevelChunkJsonValue : JsonObject->GetArrayField(TEXT("LevelChunks")))
// 						{
// 							const TSharedPtr<FJsonObject> LevelChunkJsonObject = LevelChunkJsonValue->AsObject();
// 							if (LevelChunkJsonObject.IsValid())
// 							{
// 								FChunkFileInfo chunkFileInfo;
// 								chunkFileInfo.PakFile = LevelChunkJsonObject->GetStringField(TEXT("PakFile"));
// 								chunkFileInfo.ChunkUrl = LevelChunkJsonObject->GetStringField(TEXT("ChunkUrl"));
// 								chunkFileInfo.FileMD5Sum = LevelChunkJsonObject->GetStringField(TEXT("FileMD5Sum"));
// 								chunkFileInfo.FileLength = LevelChunkJsonObject->GetIntegerField(TEXT("FileLength"));
// 
// 								levelChunkInfo.LevelChunks.Add(chunkFileInfo);
// 							}
// 						}
// 
// 						LevelChunks.Add(levelChunkInfo);
// 					}
// 				}
// 			}
// 		}
// 
// 		HadesPatchState = EHadesPatchState::Idle;
//
//		// 测试sdk下载是否正常
//
//		if (Info.status == FHadesDownloadStatus::Succeed)
//		{
//			if (CheckGameLevelReady(TEXT("PCG_Houdini_Base4")) == false)
//			{
//				DownloadGameLevel(TEXT("PCG_Houdini_Base4"));
//			}
//		}
//	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnHadesTgrpInitProgress(const FHadesTgrpInitProgressInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpInitProgressInfo(Info))
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpInitSucceed(const FHadesTgrpInitSuccInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpInitSuccInfo(Info))
	auto TaskPtr = TgrpTasks.Find(Info.tgrpId);
	if (TaskPtr != nullptr)
	{
		TaskPtr->State = ENeonHadesTgrpState::InitSucceed;

		TaskPtr->ResProgressMap.Empty();
		for (auto& ResId : Info.addResIds)
		{
			TaskPtr->ResProgressMap.Add(ResId, ENeonHadesTgrpResState::Waiting);
		}
		
		auto BatchId = FHadesTgrpAPI::CreateBatchByAllRes(Info.tgrpId);
		if (BatchId != 0)
		{
			FHadesTgrpAPI::StartDownload(Info.tgrpId, BatchId);
		}
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpInitFailed(const FHadesTgrpInitFailInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Error, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpInitFailInfo(Info));
	auto TaskPtr = TgrpTasks.Find(Info.tgrpId);
	if (TaskPtr != nullptr)
	{
		TaskPtr->State = ENeonHadesTgrpState::InitSucceed;
		HadesTgrpDownloadComplete.Broadcast(TaskPtr->Url, false);
		TgrpTasks.Remove(Info.tgrpId);
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpBatchStart(const FHadesTgrpBatchStartInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpBatchStartInfo(Info))
	
	auto TaskPtr = TgrpTasks.Find(Info.tgrpId);
	if (TaskPtr != nullptr)
	{
		HadesTgrpDownloadProcess.Broadcast(TaskPtr->Url, Info.curBytes, Info.totalBytes);
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpBatchProgressInfo(const FHadesTgrpBatchProgressInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpBatchProgressInfo(Info))
	auto TaskPtr = TgrpTasks.Find(Info.tgrpId);
	if (TaskPtr != nullptr)
	{
		HadesTgrpDownloadProcess.Broadcast(TaskPtr->Url, Info.curBytes, Info.totalBytes);
		
		for (auto& ResId : Info.succResIds)
		{
			TaskPtr->ResProgressMap.FindOrAdd(ResId, ENeonHadesTgrpResState::Ready);
		}
	}
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpBatchEnd(const FHadesTgrpBatchEndInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	if (Info.errCode == 0)
	{
		UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpBatchEndInfo(Info));
	}
	else
	{
		UE_LOG(LogNeonHades, Error, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpBatchEndInfo(Info));
	}
	auto TaskPtr = TgrpTasks.Find(Info.tgrpId);
	if (TaskPtr != nullptr)
	{
		HadesTgrpDownloadComplete.Broadcast(TaskPtr->Url, Info.errCode == 0);
	}
	
	TgrpTasks.Remove(Info.tgrpId);
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpResCheckStart(const FHadesTgrpResCheckStartInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpResCheckStartInfo(Info));
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpResCheckProgress(const FHadesTgrpResCheckProgressInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpResCheckProgressInfo(Info));
#endif
}

void UNeonHadesDownloaderSubsystem::OnTgrpResCheckEnd(const FHadesTgrpResCheckEndInfo& Info)
{
#if ENABLE_HADES_DOWNLOADER
	UE_LOG(LogNeonHades, Display, TEXT("%s: %s"), *FString{__FUNCTION__}, *FHadesJsonUtil::StringFromTgrpResCheckEndInfo(Info));
#endif
}

void UNeonHadesDownloaderSubsystem::OnHadesEvent(const FString &EventName, const FString &EventData) const
{
#if ENABLE_HADES_DOWNLOADER
	// UE_LOG(LogNeonHades, Display, TEXT("%s: %s, %s"), *FString{__FUNCTION__}, *Param1, *Param2);
	// eventName 参考
	//   https://bytedance.larkoffice.com/wiki/RsihwFDVUi0gHukrJsoc4Fdzn4d
	//   如果需要过滤的话，可以在这里处理上报的消息
	auto GsdkSubSystem = GetGameInstance()->GetSubsystem<UNeonGSDKSubsystem>();
	if (GsdkSubSystem)
	{
		GsdkSubSystem->WriteTrackEventRaw(EventName, EventData);
	}
#endif
}
