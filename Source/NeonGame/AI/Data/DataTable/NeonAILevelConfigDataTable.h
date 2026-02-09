#pragma once

#include "DataRegistry.h"
#include "AI/Delivery/NeonAIDeliverySettings.h"
#include "AI/Data/DataAsset/NeonAIInitialDeployConfigDataAsset.h"
#include "NeonAILevelConfigDataTable.generated.h"

USTRUCT(BlueprintType, DisplayName = "AI关卡配置表行结构")
struct FNeonAILevelConfigTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// TODO：接入 投放配置
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Delivery")
	TSoftObjectPtr<UNeonAIDeliveryConfigAsset> DeliveryConfig;

	// TODO：接入 入侵事件配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Invasion")
	TSoftObjectPtr<UNeonAIInvasionEventConfigAsset> InvasionEventConfig;

	// 初始布怪配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Initial Deploy")
	TSoftObjectPtr<UNeonAIInitialDeployConfigDataAsset> InitialDeployConfig;

	// 关卡描述
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;
};
