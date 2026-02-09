#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAISettings.h"
#include "NeonAIEnvironmentSettings.generated.h"

class UNeonAIEnvironmentConfigDataAsset;

UCLASS(DisplayName = "AIEnvironmentSettings")
class UNeonAIEnvironmentSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAIEnvironmentSettings* Get()
	{
		return GetDefault<UNeonAIEnvironmentSettings>();
	}

	UPROPERTY(EditAnywhere, config, Category = "Config", meta = (ToolTip = "环境配置表，使用 UNeonAIEnvironmentConfigDataAsset 承载环境->刷怪规则。"))
	TSoftObjectPtr<UNeonAIEnvironmentConfigDataAsset> EnvironmentConfig;

	// 天气与环境Tag映射
	UPROPERTY(EditAnywhere, config, Category = "Map", meta = (ToolTip = "天气系统输出的 Tag -> 环境系统 Tag 的映射（例如 AI.Environment.Weather.Thunderstorm）。"))
	TMap<FGameplayTag, FGameplayTag> WeatherToEnvironmentMap;

	UPROPERTY(EditAnywhere, config, Category = "PseudoRandom", meta = (ClampMin = "1", UIMin = "1", ToolTip = "默认伪随机袋子大小。未在规则单独配置时使用。数值越大越稳定，越小越随机。"))
	int32 DefaultBagSize = 20;

	UPROPERTY(EditAnywhere, config, Category = "PseudoRandom", meta = (ClampMin = "1", UIMin = "1", ToolTip = "允许缓存的伪随机状态上限。超出后将进行清理。"))
	int32 MaxPseudoRandomEntries = 2048;

	UPROPERTY(EditAnywhere, config, Category = "PseudoRandom", meta = (ClampMin = "0.0", ToolTip = "伪随机状态的最大保活时间（秒），超过将回收。"))
	float PseudoRandomEntryMaxAge = 120.f;

	UPROPERTY(EditAnywhere, config, Category = "PseudoRandom", meta = (ClampMin = "0.1", ToolTip = "伪随机状态清理的周期（秒）。"))
	float PseudoRandomCleanupInterval = 10.f;

	UPROPERTY(EditAnywhere, config, Category = "InfluenceArea", meta = (ClampMin = "1.0", ToolTip = "影响区域网格单元尺寸（单位: cm），数值越小精度越高但开销越大。"))
	float InfluenceGridCellSize = 2000.f;

	UPROPERTY(EditAnywhere, config, Category = "InfluenceArea", meta = (ToolTip = "为真时按固定排序挑选区域（便于复现）；为假时省略排序以降低开销。"))
	bool bDeterministicAreaSelection = true;

	UPROPERTY(EditAnywhere, config, Category = "Debug", meta = (ToolTip = "开启后打印环境系统刷怪覆盖的详细日志。"))
	bool bEnableDebugLog = true;

	UPROPERTY(EditAnywhere, config, Category = "Debug", meta = (ToolTip = "开启后在可视化日志里标记刷怪覆盖信息（编辑器/开发构建有效）。"))
	bool bEnableVisualLog = true;
};
