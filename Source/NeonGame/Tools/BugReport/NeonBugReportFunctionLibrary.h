// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonBugReportFunctionLibrary.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class NEONGAME_API UNeonBugReportFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils",meta=(WorldContext="WorldContextObject",ToolTip = "截图上报Bug"))
	static void BugReportWithLog(UWorld* World);

	UFUNCTION()
	static void CopyLogAndReport(UWorld* World,FString PictureName);

	static FDelegateHandle CopyLogAndReportDelegate;
	
};
