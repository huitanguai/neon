// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NeonDataReportSetting.generated.h"

/**
 * 
 */
UCLASS(MinimalAPI, Config = Game, DefaultConfig, meta = (DisplayName = "Neon Data Report Setting"))
class UNeonDataReportSetting : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	
	UNeonDataReportSetting(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	static const UNeonDataReportSetting* Get() { return GetDefault<UNeonDataReportSetting>(); }
	
	//全局Python路径(相对项目目录)
	UPROPERTY(EditDefaultsOnly,GlobalConfig)
	FString GlobalPythonPath = FString();
	
	//全局脚本目录(相对项目目录)
	UPROPERTY(EditDefaultsOnly,GlobalConfig)
	FString GlobalScriptPath = FString();
	
	//日志上报ServerUrl
	UPROPERTY(EditDefaultsOnly,GlobalConfig,Category = "LogReport | Client")
	FString LogReportServerUrl = FString();
	
	//日志上报UserName
	UPROPERTY(EditDefaultsOnly,GlobalConfig,Category = "LogReport | Client")
	FString LogReportUserName = FString();
	
	//日志上报PassWord
	UPROPERTY(EditDefaultsOnly,GlobalConfig,Category = "LogReport | Client")
	FString LogReportPassWord = FString();
	
	//日志上报脚本名称
	UPROPERTY(EditDefaultsOnly,GlobalConfig,Category = "LogReport | Client")
	FString LogReportPythonFileName = FString();
	
};
