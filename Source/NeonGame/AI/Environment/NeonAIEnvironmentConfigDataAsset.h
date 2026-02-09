#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AI/NeonAICommon.h"
#include "Engine/DataAsset.h"
#include "NeonAIEnvironmentConfigDataAsset.generated.h"

UENUM(BlueprintType)
enum class ENeonAIEnvironmentProbabilityMode : uint8
{
	TrueRandom,
	PseudoBag,
	Accumulator
};

USTRUCT(BlueprintType)
struct FNeonAIEnvironmentSpawnRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (Categories = "AI.Environment", ToolTip = "环境状态 Tag，例如 AI.Environment.Weather.Thunderstorm。"))
	FGameplayTag EnvironmentTag;

	UPROPERTY(EditAnywhere, meta = (Categories = "AI.Type", ToolTip = "基础刷怪 Tag（原始怪物）。"))
	FGameplayTag BaseSpawnTag;

	UPROPERTY(EditAnywhere, meta = (Categories = "AI.Type", ToolTip = "环境影响后的刷怪 Tag（覆盖结果）。"))
	FGameplayTag OverrideSpawnTag;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "未命中 SpawnType 覆盖时使用的概率。0=永不生效，1=必定覆盖。"))
	float DefaultProbability = 0.f;

	UPROPERTY(EditAnywhere, meta = (ToolTip = "按生成类型覆盖概率。例如 Patrol/Delivery 单独概率。未配置则回退到 DefaultProbability。"))
	TMap<ENeonAISpawnType, float> SpawnTypeOverrides;

	UPROPERTY(EditAnywhere, meta = (ToolTip = "概率计算模式：TrueRandom=纯随机；PseudoBag=洗牌袋稳定分布；Accumulator=失败累加直至触发。"))
	ENeonAIEnvironmentProbabilityMode ProbabilityMode = ENeonAIEnvironmentProbabilityMode::PseudoBag;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "1", UIMin = "1", ToolTip = "伪随机袋子大小（PseudoBag 模式有效）；未配置时走 Settings.DefaultBagSize。"))
	int32 BagSize = 20;

	UPROPERTY(EditAnywhere, meta = (ToolTip = "是否启用该规则。关闭后忽略该行配置。"))
	bool bEnabled = true;
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonAIEnvironmentConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Environment")
	TArray<FNeonAIEnvironmentSpawnRule> SpawnRules;
};
