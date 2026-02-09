// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonLoginModeSubsystem.generated.h"

UCLASS(Abstract)
class NEONGAME_API UNeonLoginModeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, Category = "LoginMode")
	void LoadJsonConfig(int32& InLoginMode, FString& InIp, int32& InPort);
};
