#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAISettings.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "NeonAIBehaviorSettings.generated.h"

enum class ENeonBuffType : uint8;

USTRUCT(BlueprintType)
struct FNeonAIBlockDetectionProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MoveTo")
	float DistanceThreshold = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MoveTo")
	float Interval = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MoveTo")
	int32 NumSamples = 10;
};

UCLASS()
class UNeonAIBehaviorSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAIBehaviorSettings* Get()
	{
		return GetDefault<UNeonAIBehaviorSettings>();
	}
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior", config, meta = (EditCondition = bUseStateManageComponent))
	TMap<FGameplayTag, FNeonAIBehaviorStateDescription> BehaviorStateInformationMap;

	// 黑板中目标Actor的KeyName
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BehaviorTree", config)
	FName TargetKeyName = TEXT("TargetActor");

	// 黑板中状态的KeyName
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BehaviorTree", config)
	FName BehaviorStateKeyName = TEXT("BehaviorType");

	// 黑板中目标距离的KeyName
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BehaviorTree", config)
	FName DistanceToTargetKeyName = TEXT("DistToTarget");
	
	// 黑板中移动位置的KeyName
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BehaviorTree", config)
	FName MoveLocationKeyName = TEXT("MoveLocation");

	// 默认的行为树对象
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	TSoftObjectPtr<UBehaviorTree> DefaultBehaviorTree;

	// 默认AI战斗状态
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorCombatTag;

	// 巡逻到区域行为Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorPatrolToAreaTag;

	// 巡逻队行为Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorPatrolPartyTag;

	// 强制搜索Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorForceSearchTag;

	// 警戒行为Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorAlertTag;

	// 强制战斗Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	FGameplayTag BehaviorForceCombatTag;

	// 警戒持续时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BehaviorTree", Config)
	float AlertDuration = 5.f;

	// Enable staged fallback logic in Neon MoveTo.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bEnableComplexNavFallback = true;

	// Use Neon project helpers for goal validation.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bUseNeonProjectPointToNavigation = true;

	// Keep default loose to avoid over-filtering and AI stuck in complex levels.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bProjectPointFilterByMainRegion = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bProjectPointAllowTempRegion = true;

	// Additional projection attempts use Scale * NavData default extent (per-agent NavData aware).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	TArray<float> ProjectPointQueryExtentScales = { 1.0f, 1.5f, 2.0f };

	// Limit repeated off-nav retries on same target to avoid futile movement loops.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	int32 OffNavMaxRetryPerTarget = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	float OffNavTargetCooldownSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	FNeonAIBlockDetectionProfile DefaultBlockDetectionProfile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	FNeonAIBlockDetectionProfile OffNavBlockDetectionProfile;

	// If blocked in off-nav move, fail fast to avoid long-running invalid attempts.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bTreatBlockedAsOffNavHardFail = true;

	// If enabled, first blocked result during off-nav move can try a short lateral slide once.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config)
	bool bEnableOffNavBlockedSlideFallback = true;

	// Maximum off-nav blocked slide retries. 1 means first blocked can retry once with slide goal.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config, meta = (ClampMin = "0"))
	int32 OffNavBlockedSlideMaxAttempts = 1;

	// Lateral distance used by off-nav blocked slide fallback.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo", config, meta = (ClampMin = "0.0"))
	float OffNavBlockedSlideDistance = 150.0f;

	// Enable lightweight counters/log snapshots for complex move fallback performance evaluation.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo|Perf", config)
	bool bEnableComplexNavPerfInstrumentation = false;

	// Flush interval for aggregated perf counters when instrumentation is enabled.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Navigation|MoveTo|Perf", config, meta = (ClampMin = "1.0"))
	float ComplexNavPerfInstrumentationLogIntervalSeconds = 10.0f;
	
	// 目标丢失信息存储时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred", Config)
	float TargetLostInfoStoreTime = 5.f;

	UPROPERTY(EditAnywhere, Category="Hatred", config)
	FGameplayTagContainer ForceCombatBehaviorTags{FGameplayTag::RequestGameplayTag(TEXT("AI.Behavior.ForceCombat"), false)};

	UPROPERTY(EditAnywhere, Category="Hatred", config)
	float ForceCombatSearchDistance = 10000.f;

	UPROPERTY(EditAnywhere, Category="Invasion", config)
	FGameplayTag InvasionEventBeginTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion"), false);

	UPROPERTY(EditAnywhere, Category="Invasion", config)
	FGameplayTag InvasionEventEndTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion"), false);

	// buff类型到异常状态的映射
	UPROPERTY(EditAnywhere, Category="Invasion", config)
	TMap<ENeonBuffType, ENeonAIAbnormalState> BuffTypeToAbnormalStateMap;
};
