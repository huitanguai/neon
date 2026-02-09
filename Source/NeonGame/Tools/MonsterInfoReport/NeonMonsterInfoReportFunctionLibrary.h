// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NeonMonsterInfoReportFunctionLibrary.generated.h"

class ANeonAICharacter;

/**
 * 
 */

UCLASS(Blueprintable)
class NEONGAME_API UNeonMonsterInfoReportFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintCallable)
	static bool SetDSLogFullPath(FString DSLogURL);

	UFUNCTION(BlueprintCallable)
	static void ClientReportMonsterInfoByViewCenter(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintCallable)
	static void ServerReportMonsterInfo(const UObject* WorldContextObject, FString MonsterName);

	UFUNCTION(BlueprintCallable, Category = "DataReport")
	static void ReportInfoByPython(const UObject* WorldContextObject, FString ChooseLogPath, FString Title, FString PythonScriptFileName, FString MonsterName, FString FileName);
	
	UFUNCTION(BlueprintCallable)
	static void DownloadFileAndReportInfo(const UObject* WorldContextObject, const FString& URL, const FString& SavePath, FString MonsterName);

};
