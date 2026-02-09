// Fill out your copyright notice in the Description page of Project Settings.

#include "Utilities/ToolRuntimeLibrary.h"
#include "Engine/Engine.h"

DEFINE_LOG_CATEGORY(LogTool);

void UToolRuntimeLibrary::ToolLog(const FString& Message)
{
	UE_LOG(LogTool, Log, TEXT("%s"),*Message);
}

void UToolRuntimeLibrary::ToolLogScreen(const FString& Message, float Duration, FLinearColor Color)
{
	UE_LOG(LogTool, Log, TEXT("%s"),*Message);

	if (GEngine)
	{
		FColor DisplayColor = Color.ToFColor(true);
		GEngine->AddOnScreenDebugMessage(-1,Duration,DisplayColor,FString::Printf(TEXT("[ToolLog]%s"),*Message));
	}
}

