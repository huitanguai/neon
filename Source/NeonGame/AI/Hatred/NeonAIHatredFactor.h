#pragma once

#include "CoreMinimal.h"
#include "NeonAIHatredCommon.h"
#include "AI/NeonAISettings.h"

#include "NeonAIHatredFactor.generated.h"

class UAngelscriptAttributeSet;
class UCurveFloat;

USTRUCT(BlueprintType)
struct FNeonAIHatredScoreContext
{
	GENERATED_BODY()

	FNeonAIHatredScoreContext() = default;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UNeonAIHatredComponent> HatredComponent;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> TargetActor;

	UPROPERTY(BlueprintReadOnly)
	FNeonAIHatredCachedStimulusInfo StimulusInfo;

	UPROPERTY(BlueprintReadOnly)
	float DeltaTime = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float LastFactorScore = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float LastTotalScore = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float IdentifyValue = 60.f;

	bool IsValidContext() const;

	bool IsValidStimulus() const { return StimulusInfo.Stimulus.IsValid(); }

	FORCEINLINE bool IsSenseBlocked() const
	{
		return StimulusInfo.Stimulus.StimulusModifyTag != NAME_None
		&& UNeonAISettings::Get().AIPerceptionModify_BlockTag.GetTagName() == StimulusInfo.Stimulus.StimulusModifyTag;
	}

	FORCEINLINE bool IsSenseModified() const
	{
		return StimulusInfo.Stimulus.StimulusModifyTag != NAME_None;
	}

	mutable uint8 bSenseBlocked : 1; 
};

// 仇恨因子的计算顺序
UENUM(BlueprintType)
enum class ENeonAIHatredFactorExecutionOrder : uint8
{
	Lowest,
	Low,
	Medium,
	High,
	Highest,
};

// 仇恨因子的计分方式
UENUM(BlueprintType)
enum class ENeonAIHatredFactorScoringMethod : uint8
{
	WeightedCalculation UMETA(DisplayName = "加权计算"),
	AdditiveCalculation UMETA(DisplayName = "累加计算"),
	OverrideCalculation UMETA(DisplayName = "覆盖计算"),
};

// 仇恨因子运行时数据
USTRUCT(BlueprintType)
struct FNeonAIHatredFactorRuntimeData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Score = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float BroadcastScore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float ContributionScore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float BroadcastContributionScore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	uint8 bSenseBlocked : 1 = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	uint8 bSenseModified : 1 = false;

	// 感知是否成功
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	uint8 bSenseSuccessful : 1 = false;
};

// 为了方便蓝图实现逻辑，使用Object
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class UNeonAIHatredFactorBase : public UObject
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactorBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// 根据目标感知信息计算仇恨分数
	UFUNCTION(BlueprintCallable)
	virtual float CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const;
	
	UFUNCTION(BlueprintNativeEvent)
	float InternalCalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const;

	// 根据目标感知信息计算广播仇恨分数
	UFUNCTION(BlueprintCallable)
	virtual float CalculateBroadcastScore(const FNeonAIHatredScoreContext& ScoreContext) const;

	UFUNCTION(BlueprintNativeEvent)
	float InternalCalculateBroadcastScore(const FNeonAIHatredScoreContext& ScoreContext) const;

	bool IsTickable() const { return bEnableTick; }

	UFUNCTION(BlueprintCallable)
	static float CalcToTargetDistance(const FNeonAIHatredScoreContext& ScoreContext, const bool bConsiderZ = false);

public:
	// 仇恨因子名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	FName FactorName;

	// 仇恨因子计算的执行顺序，高优先级的先执行计算
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	ENeonAIHatredFactorExecutionOrder ExecutionOrder = ENeonAIHatredFactorExecutionOrder::Medium;

#pragma region [Scoring Method]
	
	// 仇恨因子的计分方式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	ENeonAIHatredFactorScoringMethod ScoringMethod = ENeonAIHatredFactorScoringMethod::WeightedCalculation;
	
	// 仇恨权重，仇恨因子对最终当前仇恨配置对应仇恨分数的贡献公式： 仇恨因子分数 * （仇恨权重 / 当前仇恨配置所有仇恨因子权重之和）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (ClampMin = 0, ClampMax = 10, UIMin = 0, UIMax = 10, EditCondition = "ScoringMethod==ENeonAIHatredFactorScoringMethod::WeightedCalculation", EditConditionHides))
	float WeightModifier = 1.f;

	// 仇恨因子对仇恨分数的最终贡献权重
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (EditCondition = "ScoringMethod==ENeonAIHatredFactorScoringMethod::WeightedCalculation", EditConditionHides))
	float ContributionWeight = 1.f;

	// 是否启用限制区间
	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (EditCondition = "ScoringMethod==ENeonAIHatredFactorScoringMethod::AdditiveCalculation", EditConditionHides))
	// uint8 bUseLimitRange : 1 = false;
	
#pragma endregion

	// 仇恨分数修饰值，仇恨因子分数 = 分数计算结果 * 仇恨分数修饰值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (ClampMin = 0, ClampMax = 10, UIMin = 0, UIMax = 10, EditCondition = "ScoringMethod==ENeonAIHatredFactorScoringMethod::WeightedCalculation", EditConditionHides))
	float ScoreModifier = 1.f;
	
	// 仇恨因子分数最大值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (ClampMin = 0, ClampMax = 1000, UIMin = 0, UIMax = 200))
	float MaxValue = 100.f;

	// 仇恨因子是否会每帧Tick，false时只有对应感知信息更新时才会重新算分
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HatredFactor")
	uint8 bEnableTick : 1;

	// TODO 是否每个Factor要再设置一个TickInterval

	// 仇恨因子计算距离时是否考虑Z轴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	uint8 bDistanceConsiderZ : 1;

	bool HasBroadcastScoreImplementation() const { return bHasBroadcastScoreImplementation; }
	
protected:
	uint8 bHasBroadcastScoreImplementation : 1 = false;
};

// 观测感知信息的Factor基类
UCLASS(Abstract)
class UNeonAIHatredFactorSenseBase : public UNeonAIHatredFactorBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactorSenseBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual float CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const override;
	
	bool ShouldUsePerceptionModifier(const FNeonAIHatredScoreContext& ScoreContext, const float NewScore) const;

	UFUNCTION(BlueprintNativeEvent)
	bool ProcessPerceptionModifier(const FNeonAIHatredScoreContext& ScoreContext, const float NewScore, float& OutScore) const;

	virtual bool ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext, const float NewScore, float& OutScore) const;

	UFUNCTION(BlueprintNativeEvent)
	bool UpdateTargetLocation(const AActor* TargetActor, const FAIStimulus& Stimulus, FVector& OutLocation) const;
	
	virtual bool UpdateTargetLocation_Implementation(const AActor* TargetActor, const FAIStimulus& Stimulus, FVector& OutLocation);

	// 仅适用于增量计算
	UFUNCTION(BlueprintCallable)
	static void CalcPerceptionSenseDeltaTime(const FNeonAIHatredScoreContext& ScoreContext, float& OutSensedDeltaTime, float& OutUnSensedDeltaTime);
	
	// 仇恨因子观测的感知信息类型，当由对应的感知信息时，该仇恨因子对应的仇恨分数实例将会被创建或更新
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	TSubclassOf<UAISense> ObservedSenseClass;

	// 是否需要缓存感知刺激信息，仅在C++中创建新的仇恨因子时修改，仅针对同一感知通道中可能存在多种类型感知信息时使用
	UPROPERTY()
	uint8 bShouldCacheStimulusInfo : 1;
	
	// 感知通道中观测的感知信息Tag类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (EditCondition=bShouldCacheStimulusInfo, EditConditionHides, Categories="AI.Stimulus"))
	FGameplayTag ObservedStimulusTag;
	
	// 感知信息有效时（未被阻挡），仇恨因子是否支持感知信息被修改时修改计分结果，仅在C++中修改
	UPROPERTY()
	uint8 bEnablePerceptionModify : 1;
	
	// 感知信息带有Modify标志时，仇恨分数计算系数配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor|PerceptionModify", meta=(EditCondition=bEnablePerceptionModify, EditConditionHides))
	TArray<FNeonAIHatredFactorPerceptionModifyInfo> PerceptionModifyInfos;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor", meta = (EditCondition="bEnableTick", EditConditionHides))
	uint8 bUpdateTargetLocationWhenTick : 1;
	
private:
};

// 不观测感知信息的Factor基类
UCLASS(Abstract)
class UNeonAIHatredFactorUnSenseBase : public UNeonAIHatredFactorBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactorUnSenseBase();

	virtual float CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 仅当前向仇恨分数大于0时，才会计算该因子的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	uint8 bValidOnlyWhenForwardScoreGreaterThanZero : 1 = true;

	// 仅当当前仇恨实例中任意一个感知通道有激活的感知信息时，才会计算该因子的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor")
	uint8 bValidOnlyWhenAnySenseActive : 1 = true;
};

UCLASS()
class UNeonAIHatredFactor_Sight : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Sight();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;
	virtual bool ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext, const float NewScore, float& OutScore) const override;

	// 仇恨分数增长计算方式，增量计算或直接读取数值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Sight")
	TEnumAsByte<ENeonAIHatredFactorScoringFormula> ScoringFormula = ENeonAIHatredFactorScoringFormula::Increment;

	// 横轴为距离，纵轴为对应的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Sight", meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward", EditConditionHides))
	TObjectPtr<UCurveFloat> DistanceToSightHatredCurve;

	// 默认视觉生效时的仇恨值，直接读取返回
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward && DistanceToSightHatredCurve == nullptr", EditConditionHides, ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 100.f), Category = "HatredFactor_Sight")
	float DefaultSightHatredValue = 70.f;
	
	// 曲线横轴为距离，纵轴为每 s 的累加值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Sight", meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment", EditConditionHides))
	TObjectPtr<UCurveFloat> TickIncrementCurve;

	// 视觉生效时，默认每秒增加的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment && TickIncrementCurve == nullptr", EditConditionHides, ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f), Category = "HatredFactor_Sight")
	float DefaultTickIncrementValue = 10.f;

	// 曲线横轴为距离，怪物视椎范围外仇恨值每 s 减少速度（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Sight")
	TObjectPtr<UCurveFloat> TickDecrementCurve;

	// 视觉失效时，默认每秒减少的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "TickDecrementCurve == nullptr", EditConditionHides, ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f), Category = "HatredFactor_Sight")
	float DefaultTickDecrementValue = 5.f;
};

UCLASS()
class UNeonAIHatredFactor_Damage : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Damage();

	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	virtual float InternalCalculateBroadcastScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;
	
	// 默认受到伤害时的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f), Category = "HatredFactor_Damage")
	float DefaultDamageHatredValue = 20.f;

	// 感知信息没有直接存储伤害值，只有Strength属性，该曲线横轴对应为Strength属性，纵轴为对应的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Damage")
	TObjectPtr<UCurveFloat> DamageHatredCurve;

	// 伤害类型到仇恨分数的映射，用于根据伤害类型自定义仇恨分数，强制增加分数为指定值，仇恨分数曲线与bLiftHatredValueToIdentifyValue都会被忽略
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Damage")
	TMap<FGameplayTag, float> CustomDamageHatredValueMap;

	// 默认每秒减少的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f), Category = "HatredFactor_Damage")
	float DefaultTickDecrementValue = 5.f;

	// 横轴为距离，纵轴为每 s 的减少值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Damage")
	TObjectPtr<UCurveFloat> DistanceToTickDecrementCurve;

	// 是否在首次受伤时，直接提高仇恨分数到感知线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Damage")
	uint8 bLiftHatredValueToIdentifyValue : 1;
};

UCLASS()
class UNeonAIHatredFactor_Hearing : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Hearing();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;
	virtual bool ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext, const float NewScore, float& OutScore) const override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Hearing")
	FNeonAIHatredSoundConfig SoundConfig;
};

UCLASS()
class UNeonAIHatredFactor_Team : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Team();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 收到Team感知信息时，是否直接将仇恨分数拉到感知线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Team")
	uint8 bLiftHatredValueToIdentifyValue : 1;
};

UCLASS()
class UNeonAIHatredFactor_Distance : public UNeonAIHatredFactorUnSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Distance();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 曲线横轴为距离，纵轴为对应的仇恨值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Dsitance")
	TObjectPtr<UCurveFloat> DistanceToHatredCurve;
};

UCLASS()
class UNeonAIHatredFactor_Attribute : public UNeonAIHatredFactorUnSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Attribute();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 曲线横轴为值，纵轴为对应的仇恨值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Attribute")
	TObjectPtr<UCurveFloat> AttributeToHatredCurve;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Attribute")
	TSubclassOf<UAngelscriptAttributeSet> AttributeSetClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_Attribute")
	FName AttributeName;
};

UCLASS()
class UNeonAIHatredFactor_TargetHealth : public UNeonAIHatredFactorUnSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_TargetHealth();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 曲线横轴为目标生命值，纵轴为对应仇恨值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HatredFactor_TargetHealth")
	TObjectPtr<UCurveFloat> HealthToHatredCurve;
};

UCLASS()
class UNeonAIHatredFactor_Bait : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()

public:
	UNeonAIHatredFactor_Bait();
	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 1000.f, UIMin = 0.f, UIMax = 100.f), Category = "HatredFactor_Bait")
	float BaitScore = 100.f;
};

// 队友专属仇恨规则
UCLASS()
class UNeonAIHatredFactor_TeamSpecific : public UNeonAIHatredFactorSenseBase
{
	GENERATED_BODY()
public:
	UNeonAIHatredFactor_TeamSpecific();

	virtual float InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const override;

	// 丢失目标仇恨视野时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float TargetLossOfSightDuration;
	// 丢失目标后的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float HatredValueAfterTargetLoss;
	// 距离修饰值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float DistanceModifier;
	// 伤害修饰值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float DamageModifier;
	// 启用距离仇恨映射得分系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	bool bEnableDistanceFactor;
	// 距离仇恨得分系数曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "bEnableDistanceFactor", EditConditionHides), Category = "Config")
	FRuntimeFloatCurve DistanceFactorCurve;
	// 启用伤害仇恨映射得分系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	bool bEnableDamageFactor;
	// 伤害仇恨得分系数曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "bEnableDamageFactor", EditConditionHides), Category = "Config")
	FRuntimeFloatCurve DamageFactorCurve;
};