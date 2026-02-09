// Fill out your copyright notice in the Description page of Project Settings.


#include "PCGMapUtilsFunctionLibrary.h"
#include "IPlatformFilePak.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

TArray<FString> UPCGMapUtilsFunctionLibrary::FindPakFilesInFolder(const FString& PakFileFolderPath)
{
	TArray<FString> FoundPakFilePaths;
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	FString StandardDir = FPaths::ConvertRelativePathToFull(PakFileFolderPath);
	if (!PlatformFile.DirectoryExists(*StandardDir))
	{
		UE_LOG(LogTemp, Warning, TEXT("Pak查找失败：目录不存在 %s"), *PakFileFolderPath);
		return FoundPakFilePaths;
	}
	
	FString PakFilter = FString::Printf(TEXT("*.pak"));
	PlatformFile.FindFiles(FoundPakFilePaths, *StandardDir, TEXT(".pak"));
	
	return FoundPakFilePaths;
}

bool UPCGMapUtilsFunctionLibrary::MountPakFile(const FString& PakFilePath, int32 Priority, const FString& MountPoint)
{
	// IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	// Create a pak platform file and mount the feature pack file.
	FPakPlatformFile PakPlatformFile;
	PakPlatformFile.Initialize(&FPlatformFileManager::Get().GetPlatformFile(), TEXT(""));
	bool bSucc = PakPlatformFile.Mount(*PakFilePath, Priority, *MountPoint);
	return bSucc;
}

bool UPCGMapUtilsFunctionLibrary::DeleteFolder(const FString& FolderPath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	FString StandardDir = FPaths::ConvertRelativePathToFull(FolderPath);
	if (!PlatformFile.DirectoryExists(*StandardDir))
	{
		UE_LOG(LogTemp, Log, TEXT("[%hs]目标目录:'%s'不存在, 无需执行删除！"), __FUNCTION__, *FolderPath);
		return true;
	}
	
	const FString AbsoluteDir = IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*StandardDir);
	bool bSucc = IFileManager::Get().DeleteDirectory(*AbsoluteDir, false, true);
	UE_LOG(LogTemp, Log, TEXT("[%hs]目标目录:'%s', 删除结果IsSucc:%d！"), __FUNCTION__, *FolderPath, bSucc);
	
	return bSucc;
}
