// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "InputMappingContext.h"
#include "InteractDeviceConfig.generated.h"

USTRUCT(BlueprintType)
struct FInteractDeviceConfig : public FTableRowBase
{
	GENERATED_BODY()

	/** ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|ID")
	int32 ID = 0;

	/** 名字 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Description")
	FText DeviceName;

	/** 描述 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Description")
	FText DeviceDesc;

	/* 触发交互Action变量 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Input")
	TSoftObjectPtr<UInputAction> InteractTriggerAction;

	/* 设备监听的输入IMC */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	/* 角色移动旋转曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Config")
	TSoftObjectPtr<UCurveFloat> LocationRotationFC;

	/** 设备自己的配置资产 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "InteractDevice|Config")
	TSoftObjectPtr<UDataAsset> DeviceConfig;
};