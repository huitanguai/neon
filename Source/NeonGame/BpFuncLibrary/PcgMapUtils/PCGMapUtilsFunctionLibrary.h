// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PCGMapUtilsFunctionLibrary.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UPCGMapUtilsFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
	UFUNCTION(BlueprintCallable)
	static TArray<FString> FindPakFilesInFolder(const FString& PakFileFolderPath);
	
	UFUNCTION(BlueprintCallable)
	static bool MountPakFile(const FString& PakFilePath, int32 Priority, const FString& MountPoint);
	
	UFUNCTION(BlueprintCallable)
	static bool DeleteFolder(const FString& FolderPath);
};
