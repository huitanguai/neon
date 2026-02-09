// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ToolRuntimeLibrary.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogTool, Log, All);

UCLASS()
class NEONGAME_API UToolRuntimeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
    UFUNCTION(BlueprintCallable, Category = "Neon|ToolLog")
    static void ToolLog(const FString& Message);
	
    UFUNCTION(BlueprintCallable, Category = "Neon|ToolLog")
    static void ToolLogScreen(const FString& Message, float Duration = 5.0f, FLinearColor Color = FLinearColor::Green);
	
};
