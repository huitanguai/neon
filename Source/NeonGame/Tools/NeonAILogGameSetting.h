// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NeonAILogGameSetting.generated.h"

/**
 * 怪物AILog相关 全局配置
 */
UCLASS(MinimalAPI, Config=Game, DefaultConfig, meta=(DisplayName="NeonAI Log Settings"))
class UNeonAILogGameSetting : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	//怪物类别的日志
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "MonsterLog")
	TSet<FName> MonsterLogCategories;

	//射线检测命中怪物的类型
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CheckMonsterTraceType")
	TEnumAsByte<ETraceTypeQuery> TraceTypeQuery = ETraceTypeQuery::TraceTypeQuery1;
	
	//云服务器DS日志基础地址
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CheckMonsterTraceType")
	FString DSLogBasePath = "10.70.174.231:12308";

	//客户端筛选的怪物日志的日志文件名
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CheckMonsterTraceType")
	FString ClientMonsterLogFileName = "ClientMonsterLog";

	//服务器筛选的怪物日志的日志文件名
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CheckMonsterTraceType")
	FString ServerMonsterLogFileName = "ServerMonsterLog";
	
};
