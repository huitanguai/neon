// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonLocalizedDataSubsystem.h"

#include "JsonObjectConverter.h"
#include "BlueprintNodes/PostEventAtLocationAsync.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void UNeonLocalizedDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	OnAngelScriptInit();
}

void UNeonLocalizedDataSubsystem::Deinitialize()
{
	Super::Deinitialize();
	
	OnAngelScriptDeInit();
}

bool UNeonLocalizedDataSubsystem::EnsureDirectoryExists(const FString& Directory)
{
	if (Directory.IsEmpty()) return false;
		
	FPlatformFileManager& PlatformFileManager = FPlatformFileManager::Get();
	if (!PlatformFileManager.GetPlatformFile().DirectoryExists(*Directory))
	{
		return PlatformFileManager.GetPlatformFile().CreateDirectoryTree(*Directory);
	}
	return true;
}

// bool UNeonLocalizedDataSubsystem::LoadJson(UNeonLocalDataBase* OutData, const FString& JsonFileName)
// {
// 	FString JsonStr;
// 	if (!FFileHelper::LoadFileToString(JsonStr, *JsonFileName) || JsonStr.IsEmpty())
// 	{
// 		UE_LOG(LogTemp, Warning, TEXT("[UNeonLocalizedDataSubsystem::LoadJson] Failed to load or empty JSON file: %s"), *JsonFileName);
// 		return false;
// 	}
// 	
// 	const bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct(JsonStr, OutData);
// 	if (bSuccess)
// 	{
// 		UE_LOG(LogTemp, Log, TEXT("[UNeonLocalizedDataSubsystem::LoadJson] Load JSON success: %s"), *JsonFileName);
// 	}
// 	else
// 	{
// 		UE_LOG(LogTemp, Error, TEXT("[UNeonLocalizedDataSubsystem::LoadJson] Failed to parse JSON: %s"), *JsonFileName);
// 	}
// 	return bSuccess;
// }
//
// bool UNeonLocalizedDataSubsystem::SaveJson(const UNeonLocalDataBase* InData, const FString& JsonFileName)
// {
// 	const FString Directory = FPaths::GetPath(JsonFileName);
// 	EnsureDirectoryExists(Directory);
// 	
// 	const UClass* ActualClass = InData->GetClass();
// 	FString JsonStr;
// 	if (!FJsonObjectConverter::UStructToJsonObjectString(*ActualClass, JsonStr) || JsonStr.IsEmpty())
// 	{
// 		UE_LOG(LogTemp, Warning, TEXT("[UNeonLocalizedDataSubsystem::SaveJson] Converted JSON string is empty: %s"), *JsonFileName);
// 		return false;
// 	}
// 	
// 	const bool bSuccess = FFileHelper::SaveStringToFile(JsonStr, *JsonFileName);
// 	if (bSuccess)
// 	{
// 		UE_LOG(LogTemp, Verbose, TEXT("[UNeonLocalizedDataSubsystem::SaveJson] Successfully saved JSON to file: %s"), *JsonFileName);
// 	}
// 	else
// 	{
// 		UE_LOG(LogTemp, Error, TEXT("[UNeonLocalizedDataSubsystem::SaveJson] Failed to save JSON to file: %s. Error: %u"), *JsonFileName, FPlatformMisc::GetLastError());
// 	}
// 	
// 	return bSuccess;
// }

void UNeonLocalizedDataSubsystem::SaveLargeJsonAsync(const TSharedPtr<FJsonObject>& JsonObject, const FString& FilePath)
{
	// 先在游戏线程序列化（避免线程问题）
	FString JsonString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer, true);

	// 异步写入
	Async(EAsyncExecution::ThreadPool, [JsonString, FilePath]()
	{
		FFileHelper::SaveStringToFile(JsonString, *FilePath);
	});
}
