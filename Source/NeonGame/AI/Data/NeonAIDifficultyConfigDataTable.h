#pragma once

#include "DataRegistry.h"
#include "AI/NeonAICommon.h"
#include "AI/Delivery/NeonAIDeliverySpawner_InvasionEvent.h"
#include "NeonAIDifficultyConfigDataTable.generated.h"

// 生成数量修正信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_SpawnNumModifyInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float NumScale = 1.f;
};

// 生成限制信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_SpawnLimitInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bEnableSpawn = true;
};

// 生成间隔信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_SpawnIntervalInfo
{
	GENERATED_BODY()
	
	// 生成间隔
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float IntervalScale = 1.f;
};

// 生成数量阈值信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_SpawnNumThresholdInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float ThresholdScale = 1.f;

	// 上限
	// UPROPERTY(EditAnywhere, BlueprintReadOnly)
	// int32 FixedNumThreshold = 10;
};

// 冷却信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_CooldownInfo
{
	GENERATED_BODY()

	// 初始冷却
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f))
	float InitialCooldownScale = 1.f;

	// 冷却
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f))
	float CooldownScale = 1.f;
};

// 通用生成配置，作用于除虫巢外的普通怪物生成
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_GeneralSpawn
{
	GENERATED_BODY()

	// 生成数量修正信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_SpawnNumModifyInfo SpawnNumModifyInfo;
	// 生成限制信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_SpawnLimitInfo SpawnLimitInfo;
};

// 虫巢难度配置信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_Hive
{
	GENERATED_BODY()

	// 生成间隔信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_SpawnIntervalInfo SpawnIntervalInfo;

	// 生成数量阈值信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_SpawnNumThresholdInfo SpawnNumThresholdInfo;

	// 首次生成数量阈值信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_SpawnNumThresholdInfo FirstSpawnNumThresholdInfo;
};

// 巡逻队难度配置信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_Patrol
{
	GENERATED_BODY()

	// 冷却信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_CooldownInfo CooldownInfo;
};

// 野外入侵事件配置信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_WildInvasion
{
	GENERATED_BODY()

	// 触发距离系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float TriggerDistanceScale = 1.f;

	// 触发战斗后多久时间系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f))
	float EnterCombatTimeScale = 1.f;

	// 触发重试次数系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f))
	float TriggerRetryTimesScale = 1.f;

	// 触发失败后冷却系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f))
	float TriggerFailedCooldownScale = 1.f;
};

// 入侵事件难度配置信息
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_Invasion
{
	GENERATED_BODY()

	// 入侵事件类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ENeonAIInvasionEventType InvasionType = ENeonAIInvasionEventType::Wild;

	// 冷却信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_CooldownInfo CooldownInfo;
	
	// 野外入侵事件配置信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "InvasionType == ENeonAIInvasionEventType::Wild", EditConditionHides, ShowOnlyInnerProperties))
	FNeonAIDifficultyConfig_WildInvasion WildInvasionInfo;
};

// 交互信息配置
USTRUCT(BlueprintType)
struct FNeonAIDifficultyConfig_Interaction
{
	GENERATED_BODY()

	// 交互令牌缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float InteractTokenScale = 1.f;

	// 交互令牌冷却时间缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float InteractTokenCooldownScale = 1.f;
};

USTRUCT(BlueprintType, DisplayName = "AI难度配置表行结构")
struct FNeonAIDifficultyConfigTableRow : public FTableRowBase
{
	GENERATED_BODY()

	FNeonAIDifficultyConfigTableRow();

	// 难度
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EGameDifficultyLevel DifficultyID;

	// 关卡ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 LevelID = INDEX_NONE;

	// 模式ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ModeID = INDEX_NONE;

	// 默认怪物等级
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 DefaultMonsterLevel = 1;

	// 怪物移动速度缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.1f, ClampMax = 10.f))
	float MonsterMoveSpeedScale = 1.f;

	// 怪物伤害缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 10.f))
	float MonsterDamageScale = 1.f;

	// 交互信息配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIDifficultyConfig_Interaction InteractionConfig;
	
	// 通用生成配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<ENeonMonsterSizeType, FNeonAIDifficultyConfig_GeneralSpawn> GeneralSpawnConfigs;

	// 虫巢配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<ENeonAIHiveType, FNeonAIDifficultyConfig_Hive> HiveConfigs;

	// 巡逻队配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIDifficultyConfig_Patrol PatrolConfig;

	// 入侵事件配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (TitleProperty = "InvasionType"))
	TArray<FNeonAIDifficultyConfig_Invasion> InvasionConfigs;
};

UCLASS(DisplayName = "AI难度配置数据注册表")
class UNeonAIDifficultyConfigDataRegistry : public UDataRegistry
{
	GENERATED_BODY()

public:

	virtual bool ResolveDataRegistryId(FDataRegistryLookup& OutLookup, const FDataRegistryId& ItemId, const uint8** PrecachedDataPtr = nullptr) const override;

	// 添加FDataRegistryResolverScope，修改路由规则
	virtual FName MapIdToResolvedName(const FDataRegistryId& ItemId, const UDataRegistrySource* RegistrySource) const override;
};
