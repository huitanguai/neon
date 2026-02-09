// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NeonLogCategoryGameSetting.generated.h"

/**
 * Gameplay全局配置
 */
UCLASS(MinimalAPI, Config=Game, DefaultConfig, meta=(DisplayName="Neon LogCategory Settings"))
class UNeonLogCategoryGameSetting : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	//怪物类别的日志
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "MonsterLog")
	TSet<FName> MonsterLogCategories;
	
};
