#pragma once
#include "CoreMinimal.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIConfigAsset.h"
#include "Engine/DataAsset.h"
#include "Perception/AIPerceptionComponent.h"
#include "NeonAIHatredCommon.generated.h"

class UNeonAIHatredTargetFilterBase;
struct FNeonAIHatredScoreInstance;
class UCurveFloat;
class UNeonAIHatredComponent;
class UNeonAIHatredFactorBase;

UENUM(BlueprintType)
enum ENeonAIHatredFactorScoringFormula : uint8
{
	Increment		UMETA(DisplayName = "增量"),
	StraightForward UMETA(DisplayName = "直接读取"),
	//Bisection		UMETA(DisplayName = "二分法"),
};

UENUM(BlueprintType)
enum ENeonAIHatredSoundType : uint8
{
	FootSteps UMETA(DisplayName = "脚步声"),
	WeaponFire UMETA(DisplayName = "枪声"),
	Boom UMETA(DisplayName = "爆炸声"),
	Maxx UMETA(Hidden),
};

USTRUCT(BlueprintType)
struct FNeonAIHatredFactorPerceptionModifyInfo
{
	GENERATED_BODY()

	// 感知修改标志Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="AI.Perception.Modify"))
	FGameplayTagContainer PerceptionModifyTags;

	// 仇恨因子分数修改系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0.f, ClampMax=1.f, UIMin=0.f, UIMax=1.f))
	float ScoreModifier = 0.f;
};

USTRUCT(BlueprintType)
struct FNeonAIHatredSoundConfig
{
	GENERATED_BODY()

	// 声音有效时，仇恨分数的计算方式，增量或直接读取
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ENeonAIHatredFactorScoringFormula> ScoringFormula = ENeonAIHatredFactorScoringFormula::Increment;

	// 声音有效时，默认对应的仇恨分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward && SoundHatredCurve == nullptr", EditConditionHides, ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 100.f))
	float DefaultSoundHatredValue = 20.f;

	// 曲线横轴为声音Loudness，纵轴为对应的仇恨值（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward", EditConditionHides))
	TObjectPtr<UCurveFloat> SoundHatredCurve;

	// 声音有效时，默认每秒增加的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f, EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment && TickIncrementCurve == nullptr", EditConditionHides))
	float DefaultIncrementValue = 10.f;

	// 横轴为距离，纵轴为仇恨每秒增量（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment", EditConditionHides))
	TObjectPtr<UCurveFloat> TickIncrementCurve;

	// 声音失效时，默认每秒减少的仇恨值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 100.f, UIMin = 0.f, UIMax = 20.f, EditCondition = "TickDecrementCurve == nullptr", EditConditionHides))
	float DefaultTickDecrementValue = 5.f;

	// 横轴为距离，纵轴为仇恨每秒减量（正值）
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UCurveFloat> TickDecrementCurve;
};

USTRUCT(BlueprintType)
struct FNeonAIHatredCachedStimulusInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FAIStimulus Stimulus;

	UPROPERTY(BlueprintReadOnly)
	uint8 bJustSensed : 1 = false;

	// 是否有成功的感知信息
	UPROPERTY(BlueprintReadOnly)
	uint8 bHasSuccessfulSense : 1 = false;

	// 是否所有感知通道都被阻挡
	UPROPERTY(BlueprintReadOnly)
	uint8 bAnySenseBeenBlocked : 1 = false;

	// 最近一次成功感知信息的时间
	UPROPERTY(BlueprintReadOnly)
	double LastSuccessfulSenseTime = -1.f;
};

USTRUCT(BlueprintType)
struct FNeonAIHatredPerceivedEventData
{
	GENERATED_BODY()

	// UPROPERTY(BlueprintReadOnly)
	// FGameplayTag HatredTag;
	
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FVector TargetLocation = FAISystem::InvalidLocation;

	UPROPERTY(BlueprintReadOnly)
	float HatredScore = 0.f;

	UPROPERTY(BlueprintReadOnly)
	ENeonAIEnemyDetectionMode PerceivedType = ENeonAIEnemyDetectionMode::Detected;
};

// 因为包含ObjectInstance实例引用，使用Object
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced, AutoCollapseCategories=("HatredInfo", "ActivateInfo", "Performance"), AutoExpandCategories=("BaseInfo"))
class UNeonAIHatredCalculateInfo : public UObject
{
	GENERATED_BODY()

#if WITH_EDITOR
	virtual void PostLoad() override;
#endif
	
public:
	UNeonAIHatredCalculateInfo();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BaseInfo", meta = (Categories = "AI.HatredTarget"))
	FGameplayTag HatredTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="BaseInfo")
	TEnumAsByte<ENeonAIHatredBucketType> BuckType = ENeonAIHatredBucketType::P3;

	// 仇恨最大值
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 1000, UIMax = 200), Category="HatredInfo")
	float MaxHatredValue = 100.f;

	// 当该配置成为AI仇恨目标时，仇恨最大值的增量
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 50), Category="HatredInfo")
	float MaxHatredIncrement = 20.f;

	// 当该配置成为AI仇恨目标时，当前仇恨值的增量
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 50), Category="HatredInfo")
	float CurrentHatredIncrement = 30.f;

	// 当该配置成为AI仇恨目标时，强制AI锁定该目标多久
	// UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 10), Category="HatredInfo")
	// float TimeToLock = 5.f;

	// 感知线在最大仇恨值的百分比
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 100), Category="HatredInfo")
	float PerceivedValuePercentage = 50.f;

	// 达到感知线时，触发的事件Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HatredInfo")
	FGameplayTag PerceivedEventTag;

	// 识别线在最大仇恨值的百分比
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 100), Category="HatredInfo")
	float IdentifyValuePercentage = 70.f;

	// 达到识别线时吗，触发的事件Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HatredInfo")
	FGameplayTag IdentifyEventTag;

	// 识别线或感知线，要求累积时间的最小值和最大值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HatredInfo")
	FVector2D HatredTakeEffectRequiredAccumulatedTime = FVector2D(0.f, 0.5f);

	// 仇恨实例感知信息全部失效后，多久过期失效
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 100, UIMax = 20), Category="HatredInfo")
	float ExpireTime = 10.f;

	// 仇恨实例感知信息全部失效后，距离目标位置多远后失效
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 1000, UIMax = 1000), Category="HatredInfo")
	float ExpireRange = 0.f;

	// 观测的Actor类型，当为空时，观测所有类型，不为空时，只有对应类型的Actor才会生效相应的仇恨分数实例
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HatredInfo")
	TArray<TSubclassOf<AActor>> ObserveActorClasses;

	// 排除的Actor类型，当为空时，不排除任何类型，不为空时，相应类型的Actor不会产生相应的仇恨分数实例
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HatredInfo")
	TArray<TSubclassOf<AActor>> ExcludeActorClasses;

	// 仇恨因子配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category="HatredInfo")
	TArray<TObjectPtr<UNeonAIHatredFactorBase>> HatredFactors;

	// Performance Tuning
	UPROPERTY(EditDefaultsOnly, Category = "Performance", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float UpdateInterval = 0.1f; // Base update interval in seconds

	UPROPERTY(EditDefaultsOnly, Category = "Performance", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float UpdateIntervalRandomDeviation = 0.02f; // Random deviation added/subtracted from the interval
	// Performance Tuning End

	// 该仇恨配置是否自动激活，被激活后，仇恨配置对应的仇恨分数实例才会被更新并计算分数，非自动激活时需要有对应的Tag事件触发该配置激活
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="ActivateInfo")
	uint8 bAutoActivate : 1;

	// 非自动激活时，等待的激活Tag事件，该处配置的Tag，应该在其他仇恨配置的感知线或识别线Tag处发送
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "!bAutoActivate", EditConditionHides), Category="ActivateInfo")
	FGameplayTagContainer ActivateTags;

	// 是否支持TargetActor为空
	// UPROPERTY(EditAnywhere, BlueprintReadOnly, AdvancedDisplay)
	uint8 bObserveNullActor : 1;

	bool IsTargetActorMatch(const AActor* InActor) const
	{
		if (InActor == nullptr)
		{
			return bObserveNullActor;
		}
		
		for (const auto& Class : ExcludeActorClasses)
		{
			if (Class && InActor->IsA(Class))
			{
				return false;
			}
		}

		if (ObserveActorClasses.IsEmpty())
		{
			return true;
		}
		for (const auto& Class : ObserveActorClasses)
		{
			if (Class && InActor->IsA(Class))
			{
				return true;
			}
		}
		return false;
	}
};

// 提高仇恨计算配置可见性，方便在蓝图中查看和编辑
USTRUCT(BlueprintType)
struct FNeonAIHatredCalculateInfoWrapper
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced)
	TObjectPtr<UNeonAIHatredCalculateInfo> HatredCalculateInfo;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bEnable = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString Description;

#if WITH_EDITOR
	void PostEditHatredCalculateInfo()
	{
		if (HatredCalculateInfo)
		{
			FString HatredTargetBucketStr = StaticEnum<ENeonAIHatredBucketType>()->GetNameStringByIndex(HatredCalculateInfo->BuckType);
			Description = FString::Printf(TEXT("%s - %s %s"), *HatredTargetBucketStr, *HatredCalculateInfo->HatredTag.ToString(), bEnable ? TEXT("√") : TEXT("×"));
		}
		else
		{
			Description = TEXT("Invalid");
		}
	}
#endif
};

// TODO: AI 仇恨目标配置，补充完整替换UNeonAIHatredCalculateInfo
USTRUCT(BlueprintType)
struct FNeonAIHatredTargetConfig
{
	GENERATED_BODY()
	
};

USTRUCT(BlueprintType)
struct FNeonAIHatredTableConfig : public FTableRowBase
{
	GENERATED_BODY()

	// 仇恨配置DA
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowInnerProperties), Category = "Config")
	TSoftObjectPtr<UNeonAIHatredConfig> HatredConfig;
};

typedef TMap<FGameplayTag, FGameplayTagContainer> FNeonAIHatredTagObserveMap;

// TODO 添加PostEditChangeProperty
UCLASS(BlueprintType, AutoCollapseCategories=("HatredConfigs|BaseInfo"))
class UNeonAIHatredConfig : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
	
	virtual void ApplyConfig(AActor* InActor) override;
	
	void InitializeHatredConfig();

	bool IsInitialized() const { return bInitialized; }

	const TMap<FAISenseID, FNeonAIHatredTagObserveMap>& GetHatredTagObserveMap() const { return SenseIDToHatredTagMap;}

	// HatredConfig仇恨配置中的发出的PerceivedTag或IdentifyTag在该配置中时，将会把对应目标广播出去
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTagContainer BroadcastTriggerTags{FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Hatred.IdentifySomething"))};

	// 仇恨广播距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float BroadcastDistance = 2000.f;
	
	// 仇恨中记录伤害值的有效时长
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float DamageRecordingWindow = 2.f;
	
	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced)
	// TArray<TObjectPtr<UNeonAIHatredCalculateInfo>> HatredConfigs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "HatredCalculateInfos", meta = (TitleProperty = "Description"))
	TArray<FNeonAIHatredCalculateInfoWrapper> HatredCalculateInfoWrappers;
	
	// 仇恨目标筛选器模板，用于仇恨分数计算完成后选择最终仇恨目标前
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced)
	TArray<TObjectPtr<UNeonAIHatredTargetFilterBase>> HatredTargetFilters;

protected:
	TMap<FAISenseID, FNeonAIHatredTagObserveMap> SenseIDToHatredTagMap;

	uint8 bInitialized : 1 = false;
};

USTRUCT(BlueprintType)
struct FNeonAISoundStimulusInfo_FootStep
{
	GENERATED_BODY()

	// 发出声音事件的速度阈值，大于阈值才会发出噪音事件
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 1000.f, UIMin = 0.f, UIMax = 1000.f))
	float StimulusSpeedThreshold = 100.f;

	// 发出声音事件的声音大小强度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 3.f, UIMin = 0.f, UIMax = 3.f, EditCondition = "LoudnessCurve == nullptr", EditConditionHides))
	float Loudness = 1.f;

	// Speed To Loudness 移动速度到声音强度的映射
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UCurveFloat> LoudnessCurve;

	// 发出声音事件的范围大小
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.f, ClampMax = 3000.f, UIMin = 0.f, UIMax = 3000.f, EditCondition = "StimulusRangeCurve == nullptr", EditConditionHides))
	float StimulusRange = 1000.f;

	// Speed To Range 移动速度到声音范围的映射
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UCurveFloat> StimulusRangeCurve;

	// 发出声音事件的标签
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="AI.Stimulus.Sound"))
	FGameplayTag NoiseTag;
};

// 技能影响AI感知信息
USTRUCT(BlueprintType)
struct FNeonAIPlayerAbilityAffectPerceptionInfo
{
	GENERATED_BODY()

	// 玩家技能Tags
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="Ability"))
	FGameplayTagContainer PlayerAbilityTags;

	// 技能影响效果对应Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="AI.Perception.Modify"))
	FGameplayTag PerceptionAffectedTag;

	// 技能影响的感知类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<TSoftClassPtr<UAISense>> AffectedSenses;
	
	mutable TSet<FAISenseID> CachedSenseIDs;

	void UpdateCachedSenseIDs() const
	{
		if (CachedSenseIDs.IsEmpty())
		{
			for (const auto& Sense : AffectedSenses)
			{
				if (Sense.IsValid())
				{
					CachedSenseIDs.Add(UAISense::GetSenseID(Sense.LoadSynchronous()));
				}
			}
		}
	}
};

// AI 仇恨目标运行时数据
USTRUCT(BlueprintType)
struct FNeonAIHatredTargetRuntimeData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTag HatredTag = FGameplayTag::EmptyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TWeakObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector TargetLocation = FAISystem::InvalidLocation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float HatredScore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ENeonAIEnemyDetectionMode EnemyDetectionMode = ENeonAIEnemyDetectionMode::None;

	void UpdateFrom(const UNeonAIHatredComponent* HatredComponent, const FNeonAIHatredScoreInstance* InScoreInstance);

	bool IsValid(const bool bCheckActor = true) const
	{
		return HatredTag.IsValid() && (!bCheckActor || TargetActor.IsValid()) && FAISystem::IsValidLocation(TargetLocation);
	}

	void Reset()
	{
		HatredTag = FGameplayTag::EmptyTag;
		TargetActor = nullptr;
		TargetLocation = FAISystem::InvalidLocation;
		HatredScore = 0.f;
		EnemyDetectionMode = ENeonAIEnemyDetectionMode::None;
	}
};

// AI 仇恨目标丢失类型
UENUM(BlueprintType)
enum class ENeonAIHatredTargetLostType : uint8
{
	Natural = 0,
	SenseBlocked = 1,
	Cheat
};

// AI 仇恨目标丢失运行时信息
USTRUCT(BlueprintType)
struct FNeonAIHatredTargetLostRuntimeInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float ValidTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIHatredTargetRuntimeData TargetData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ENeonAIHatredTargetLostType TargetLostType = ENeonAIHatredTargetLostType::Natural;

	bool IsValid() const
	{
		return ValidTime > 0.f && TargetData.IsValid(false);
	}
	
	void Reset()
	{
		ValidTime = 0.f;
		TargetLostType = ENeonAIHatredTargetLostType::Natural;
		TargetData.Reset();
	}
};

// 仇恨目标的候选者信息，用于仇恨组件进行二次过滤
USTRUCT(BlueprintType)
struct FNeonAIHatredTargetCandidateInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<AActor> CandidateActor;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CandidateScore = -1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag CandidateType;
};
