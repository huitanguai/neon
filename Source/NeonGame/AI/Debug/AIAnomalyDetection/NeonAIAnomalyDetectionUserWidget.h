// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CommonUI/NeonCommonUserWidgetBase.h"
#include "NeonAIAnomalyDetectionUserWidget.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIAnomalyDetectionUserWidget : public UNeonCommonUserWidgetBase
{
	GENERATED_BODY()

public:
	/** 添加异常信息 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void AddAnomalyInfo(ENeonAIAnomalyType Type, const FString& MonsterName, const FString& AbnormalType, const FString& ReportString);
	/** 移除异常信息 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void RemoveAnomalyInfoByType(ENeonAIAnomalyType Type);
	
public:
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> OwnerActor;
};
