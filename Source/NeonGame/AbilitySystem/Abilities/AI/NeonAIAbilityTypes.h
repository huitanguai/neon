#pragma once

#include "Abilities/GameplayAbilityTypes.h"
#include "AI/Condition/NeonAIConditionTypes.h"
#include "NeonAIAbilityTypes.generated.h"

USTRUCT(BlueprintType)
struct FNeonAIAbilityAnimMontageConfig
{
	GENERATED_BODY()

	// 动画蒙太奇
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftObjectPtr<UAnimMontage> Montage;

	// 蒙太奇释放条件
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIConditionQueryDefinition Condition;
};

// 动画蒙太奇选择来源
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAIAbilityAnimMontageChooseSource : uint8
{
	None = 0							UMETA(Hidden),
	AbilityConfig	= 1 << 0			UMETA(DisplayName = "技能配置"),
	ChooserTable	= 1 << 1			UMETA(DisplayName = "选择器表"),
	TriggerData		= 1 << 2			UMETA(DisplayName = "触发数据"),
	RuntimeOverride	= 1 << 3			UMETA(DisplayName = "运行时覆盖"),
	All = AbilityConfig | ChooserTable | TriggerData | RuntimeOverride UMETA(Hidden)
};

ENUM_CLASS_FLAGS(ENeonAIAbilityAnimMontageChooseSource)

// 技能动画蒙太奇选择输入参数
USTRUCT(BlueprintType)
struct FNeonAIAbilityMontageChooseInputParams
{
	GENERATED_BODY()
	
	FNeonAIAbilityMontageChooseInputParams() = default;

	FNeonAIAbilityMontageChooseInputParams(const FGameplayAbilityActorInfo* InActorInfo, const FGameplayEventData* InTriggerEventData, int32 InMontageSearchStartIndex)
		: SearchStartMontageIndex(InMontageSearchStartIndex)
	{
		if (InActorInfo) ActorInfo = *InActorInfo;
		if (InTriggerEventData) TriggerEventData = *InTriggerEventData;
	}

	// 技能ActorInfo
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayAbilityActorInfo ActorInfo;
	
	// 触发事件数据，约定其中的OptionalObject可以传递指定的UAnimMontage
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayEventData TriggerEventData;

	// 搜索开始索引
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int SearchStartMontageIndex = 0;
};

// 技能动画蒙太奇选择输出参数
USTRUCT(BlueprintType)
struct FNeonAIAbilityMontageChooseOutputParams
{
	GENERATED_BODY()
	
	// 选择的动画蒙太奇
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<const UAnimMontage> ChosenMontage;

	// 选择的动画蒙太奇索引
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ChosenMontageIndex = INDEX_NONE;

	// 选择的动画蒙太奇来源
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAIAbilityAnimMontageChooseSource ChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::None;
};

// 技能动画蒙太奇播放参数
USTRUCT(BlueprintType)
struct FNeonAIAbilityMontagePlayParams
{
	GENERATED_BODY()

	FNeonAIAbilityMontagePlayParams() = default;

	// 播放速率
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PlayRate = 1.f;

	// 开始播放的蒙太奇片段名称
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName StartSection = NAME_None;

	// 是否在Ability结束时停止播放蒙太奇
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bStopWhenAbilityEnds = true;

	// 根运动翻译缩放
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RootMotionTranslationScale = 1.f;
};

// 技能运行时覆盖信息
USTRUCT(BlueprintType)
struct FNeonAIAbilityRuntimeOverrideInfo
{
	GENERATED_BODY()

	// 动画蒙太奇配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAIAbilityAnimMontageConfig> MontageConfigs;

	// 伤害配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonUnifiedDamageConfig DamageConfig;

	// 是否进行技能令牌检查
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bCheckTargetInteractionComponent : 1 = true;

	FNeonAIAbilityRuntimeOverrideInfo()
	{
		DamageConfig.Damage = -1.f;
	}

	bool IsValidOverrideMontageConfigs() const
	{
		return MontageConfigs.Num() > 0;
	}

	bool IsValidOverrideDamageConfig() const
	{
		return DamageConfig.Damage >= 0.f;
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("MontageConfigs: %d, DamageConfig:  %.2f/%s, bCheckTargetInteractionComponent: %d"),
			MontageConfigs.Num(), DamageConfig.Damage, *DamageConfig.CommonDamageInfo.ToString(), bCheckTargetInteractionComponent);
	}
};

USTRUCT()
struct FNeonAIAbilityRuntimeOverrideInfoHandle
{
	GENERATED_BODY()
	
};
