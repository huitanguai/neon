#pragma once

#include "AI/NeonAIConfigAsset.h"
#include "Perception/AISense_Sight.h"
#include "NeonAIPerceptionConfigDataAsset.generated.h"

class UAISenseConfig;

USTRUCT(BlueprintType)
struct FNeonAIPerceptionTableConfig : public FTableRowBase
{
	GENERATED_BODY()

	// 感觉DA配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowInnerProperties), Category = "Config")
	TSoftObjectPtr<UNeonAIPerceptionConfigDataAsset> PerceptionConfig;
};

USTRUCT(BlueprintType)
struct FNeonAIPerceptionSenseConfig
{
	GENERATED_BODY()

	// 主感知配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UAISense> DominantSense = UAISense_Sight::StaticClass();

	// 感知配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced)
	TArray<TObjectPtr<UAISenseConfig>> SensesConfig;

	// 是否开天眼
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	uint8 bUseSkyEye : 1 = false;
	
	// 天眼范围是否考虑Z轴
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bUseSkyEye", EditConditionHides))
	uint8 bSkyEyeRangeConsiderZ : 1 = false;

	// 天眼范围
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bUseSkyEye", EditConditionHides, ClampMin = 100))
	float SkyEyeRange = 5000.f;
};

// USTRUCT(BlueprintType)
// struct FNeonAIBehaviorPerceptionConfig
// {
// 	GENERATED_BODY()
//
// 	UPROPERTY(BlueprintReadOnly, meta = (Categories = "AI.Behavior"))
// 	FGameplayTag BehaviorTag;
//
// 	UPROPERTY(BlueprintReadOnly)
// 	FNeonAIPerceptionSenseConfig SenseConfig;
// };

UCLASS(Const)
class UNeonAIPerceptionConfigDataAsset : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void ApplyConfig(AActor* InActor) override;

	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	bool HasSensesConfigForBehavior(const FGameplayTag& BehaviorTag) const;

	FNeonAIPerceptionSenseConfig GetSensesConfigForBehavior(const FGameplayTag& BehaviorTag) const;

protected:
	// void ComputeCachedValues();

	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (TitleProperty = "BehaviorTag"))
	// TArray<FNeonAIBehaviorPerceptionConfig> BehaviorPerceptionConfigs;

	// 默认感知配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIPerceptionSenseConfig DefaultSenseConfig;

	// 行为感知配置映射
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "AI.Behavior"))
	TMap<FGameplayTag, FNeonAIPerceptionSenseConfig> BehaviorSenseConfigMap;

private:
	// UPROPERTY(Transient)
	// TMap<FGameplayTag, FNeonAIPerceptionSenseConfig> BehaviorToSensesConfigMap;
};
