#pragma once

#include "Base/NeonGameTypes.h"
#include "Character/CharacterCompHookInterface.h"

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "GameplayTags.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Hatred/NeonAISense_Bait.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"
#include "UObject/ObjectKey.h"
#include "NeonAIInteractionTargetComponent.generated.h"

struct FRepDamageInfo;
class ULyraGameplayAbility;
class ANeonAICharacter;
class ANeonCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonAIInteraction_PerceptionStateChanged, AActor*, OwningActor, ENeonAIEnemyDetectionMode, DetectionMode, bool, bDetected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAIInteraction_HatredCountChanged, AActor*, OwningActor, uint32, HatredCount);

#pragma region TokenStruct

// 配置数据：定义每个技能Tag的最大并发目标数
USTRUCT(BlueprintType)
struct FNeonAIInteractionTokenConfigData
{
	GENERATED_BODY()

	// 允许同时被多少个AI使用此技能Tag锁定
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI Interaction", meta = (ClampMin = 1, ClampMax = 10, UIMin = 1, UIMax = 10))
	int32 MaxConcurrentTargets = 3;

	// 技能Token冷却时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI Interaction", meta = (ClampMin = 0, ClampMax = 60, UIMin = 0, UIMax = 10))
	float TokenCoolDown = 0.f;

	// 哪些AI类型才会受这个限制
	// 太复杂了，不如多添加一个Tag，不要再每个Tag下再做Class区分了
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	// TArray<TSubclassOf<ANeonAICharacter>> LimitAIClasses;

	// 未来可扩展：例如，此技能的威胁值系数等
};

USTRUCT(BlueprintType)
struct FNeonAIInteractionTokenConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<FGameplayTag, FNeonAIInteractionTokenConfigData> TokenConfigs;
};

USTRUCT(BlueprintType)
struct FNeonAIInteractionTokenDifficultyConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<EGameDifficultyLevel, FNeonAIInteractionTokenConfig> DifficultyTokenConfigs;
};

// 运行时数据：存储当前被技能锁定的计数
USTRUCT(BlueprintType)
struct FNeonAIInteractionTokenRuntimeData
{
	GENERATED_BODY()

	// 当前有多少个AI正在使用此技能Tag锁定该目标
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	int32 CurrentTargetCount = 0;

	// 记录是哪些AI实例正在使用此技能（可选，用于更精细的追踪或调试）
	// UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	// TArray<TWeakObjectPtr<AAIController>> TargetingControllers;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	TArray<float> TokensCoolDowns;

	// 未来可扩展：例如，最后一次被锁定的时间戳
};

// 配置信息缓存：存储Tag的配置数据，避免重复查询
USTRUCT(BlueprintType)
struct FNeonAIInteractionTagCachedConfigInfo
{
	GENERATED_BODY()

	FNeonAIInteractionTagCachedConfigInfo() = default;

	FNeonAIInteractionTagCachedConfigInfo(const FGameplayTag& InTag, int32 InThreshold, float InCoolDown)
		: Tag(InTag), Threshold(InThreshold), CoolDown(InCoolDown), bIsValid(true)
	{
	}

	// 对应的GameplayTag
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	FGameplayTag Tag;

	// 最大并发目标数
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	int32 Threshold = 0;

	// 冷却时间
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	float CoolDown = 0.f;

	// 是否有效（用于区分空配置和未找到配置）
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI Interaction")
	bool bIsValid = false;
};

USTRUCT()
struct FNeonAIInteractionTagCachedConfigInfoArray
{
	GENERATED_BODY()

	TArray<FNeonAIInteractionTagCachedConfigInfo> CachedConfigInfos;
};

#pragma endregion

#pragma region StimulusStruct

#pragma endregion 

#pragma region PerceptionStruct

USTRUCT(BlueprintType)
struct FNeonAIInteractionPerceptionModeInfo
{
	GENERATED_BODY()
	
	int Count = 0;
	
	TMap<TObjectKey<AActor>, FGameplayTagContainer> AIHatredInfoMap;
};

USTRUCT(BlueprintType)
struct FNeonAIInteractionPerceptionRuntimeData
{
	GENERATED_BODY()

	FNeonAIInteractionPerceptionModeInfo DetectedInfo;

	FNeonAIInteractionPerceptionModeInfo PerceivedInfo;

	FNeonAIInteractionPerceptionModeInfo IdentifiedInfo;
};

#pragma endregion

// DataAsset 用于配置 AI 交互目标的限制
UCLASS(BlueprintType)
class UNeonAIInteractionTargetConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ShowOnlyInnerProperties))
	FNeonAIInteractionTokenDifficultyConfig DifficultyConfigs;
	
	// // 映射：技能 GameplayTag -> 该技能的目标限制配置
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Token Targeting Limits", meta = (DisplayName = "TokenTargeting Configuration"))
	// TMap<FGameplayTag, FNeonAIInteractionTokenConfigData> TokenConfigs;

	// 获取指定技能Tag的配置，如果找不到则返回默认值或nullptr
	const FNeonAIInteractionTokenConfigData* GetTokenConfigData(EGameDifficultyLevel DifficultyLevel, const FGameplayTag& TokenTag) const
	{
		const auto* DifficultyConfig = DifficultyConfigs.DifficultyTokenConfigs.Find(DifficultyLevel);
		if (!DifficultyConfig)
		{
			NEON_UE_LOG(this, LogNeonAI, Error, TEXT("DifficultyConfig not found for difficulty level %s"), *UEnum::GetValueAsString(DifficultyLevel));
			return nullptr;
		}
		return DifficultyConfig->TokenConfigs.Find(TokenTag);
	}

	// 获取Tag的配置信息，包含阈值和冷却时间
	FNeonAIInteractionTagCachedConfigInfo GetTagConfigInfo(EGameDifficultyLevel DifficultyLevel, const FGameplayTag& TokenTag) const
	{
		const auto* ConfigData = GetTokenConfigData(DifficultyLevel, TokenTag);
		if (ConfigData)
		{
			return FNeonAIInteractionTagCachedConfigInfo(TokenTag, ConfigData->MaxConcurrentTargets, ConfigData->TokenCoolDown);
		}
		return FNeonAIInteractionTagCachedConfigInfo();
	}
};

#pragma region MemoryStruct

// 运行时动态记录AI交互Actor的记忆信息
USTRUCT(BlueprintType)
struct FNeonAIInteractionActorMemoryInfo
{
	GENERATED_BODY()

	FNeonAIInteractionActorMemoryInfo() = default;

	FNeonAIInteractionActorMemoryInfo(AActor* InActor, float InExpireTime, float InValidTime)
		: ActorWeakPtr(InActor), ExpireTime(InExpireTime), ValidTime(InValidTime)
	{
		if (ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(InActor))
		{
			ActorNetGUID = NeonAI->GetNetworkGUID();
		}
	}

	UPROPERTY(Transient, BlueprintReadOnly)
	TWeakObjectPtr<const AActor> ActorWeakPtr;

	FNetworkGUID ActorNetGUID;

	UPROPERTY(Transient, BlueprintReadOnly)
	float ExpireTime = 0.f;

	// Remaining time for display/debug.
	UPROPERTY(Transient, BlueprintReadOnly)
	float ValidTime = 0.f;

	friend uint32 GetTypeHash(const FNeonAIInteractionActorMemoryInfo& ActorMemoryInfo)
	{
		return GetTypeHash(ActorMemoryInfo.ActorWeakPtr);
	}

	bool operator==(const FNeonAIInteractionActorMemoryInfo& Other) const
	{
		return ActorWeakPtr == Other.ActorWeakPtr;
	}
};

// 运行时动态记录AI交互记忆信息 TODO:记忆区分优先级
USTRUCT(BlueprintType)
struct FNeonAIInteractionMemoryInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float BaseMemoryTime = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 MemoryCapacity = 5;

	UPROPERTY(Transient, BlueprintReadOnly)
	TArray<FNeonAIInteractionActorMemoryInfo> ActorMemoryInfos;
};

// 运行时动态记录AI仇恨信息
USTRUCT(BlueprintType)
struct FNeonAIInteractionHatredInfo
{
	GENERATED_BODY()

	UPROPERTY(Transient, BlueprintReadOnly)
	TWeakObjectPtr<const AActor> ActorWeakPtr;
};

#pragma endregion 

/**
 * 交互目标组件：用于管理AI对玩家的技能锁定和感知信息
 * 该组件可以被多个AI共享，允许它们在同一时间对同一个玩家使用技能
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable )
class UNeonAIInteractionTargetComponent : public UActorComponent, public ICharacterCompHookInterface
{
	GENERATED_BODY()

public:
	UNeonAIInteractionTargetComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction Component|Skill")
	TObjectPtr<UNeonAIInteractionTargetConfig> ConfigDataAsset;

protected:
	UPROPERTY(Transient)
	TObjectPtr<ANeonCharacterBase> OwnerNeonCharacter;

private:
	// 清空配置缓存（难度变化时调用）
	void ClearConfigCache() const;
	// 清空运行时缓存数据（角色复用时调用）
	void ClearRuntimeCache(bool bBroadcastStateChange);

#pragma region Token
	// --- 核心功能 ---
public:
	/**
	 * 检查具有指定Tag的技能当前是否可以对该玩家释放
	 * @param TokenTag 要检查的技能的GameplayTag
	 * @return 如果可以释放则返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool CanUseToken(const FGameplayTag& TokenTag) const;

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool CanUseTokens(const FGameplayTagContainer& Tags) const;

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool CanUseAbility(const ULyraGameplayAbility* Ability) const;

	/**
	 * 通知组件一个具有指定Tag的技能已经开始释放（计数+1）
	 * 应该在 CanUseSkill 返回 true 后调用
	 * @param TokenTag 已开始释放的技能的GameplayTag
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool NotifyTokenUsed(const FGameplayTag& TokenTag);

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	void NotifyTokensUsed(const FGameplayTagContainer& TokenTags, FGameplayTagContainer& UsedTags);

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	void NotifyAbilityUsed(const ULyraGameplayAbility* Ability);

	/**
	 * 通知组件一个具有指定Tag的技能已经释放完成（计数-1）
	 * @param TokenTag 已完成释放的技能的GameplayTag
	 * @param bIgnoreCooldown
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool NotifyTokenFinished(const FGameplayTag& TokenTag, bool bIgnoreCooldown = false);

	void NotifyTokensFinished(const FGameplayTagContainer& TokenTags);

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	void NotifyAbilityFinished(const ULyraGameplayAbility* Ability, bool bIgnoreCooldown = false);

	// 当前只有权威端才有Token使用信息
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	FString DisplayTokenDebugInfo();

protected:
	void TickTokenCoolDown(float DeltaTime);

private:
	/**
	 * 从配置中获取指定技能Tag的阈值
	 * @param TokenTag 要查询的技能Tag
	 * @param OutThreshold 如果找到配置，则返回阈值
	 * @return 如果在配置中找到了该Tag的阈值，则返回 true
	 */
	bool GetTokenThreshold(const FGameplayTag& TokenTag, int32& OutThreshold) const;

	// 获取当前难度下某个Tag是否在配置中有数据
	// 如果存在则返回指针，否则返回nullptr
	const FNeonAIInteractionTokenConfigData* TryGetConfigForTag(const FGameplayTag& TokenTag) const;

	// 收集从根到子(或仅包含本身)所有在配置中存在的父链Tags及其配置信息
	// 例如传入A.B.1，若A和A.B在配置中存在，返回[A, A.B, A.B.1(若存在)]及其配置信息
	void GetConfiguredTagLineage(const FGameplayTag& TokenTag, TArray<FNeonAIInteractionTagCachedConfigInfo>& OutConfiguredTagInfos) const;

	// 沿父链(从根到子)返回第一个在配置中存在的Tag及其配置信息；若没有则返回false
	bool GetFirstConfiguredTagAlongLineage(const FGameplayTag& TokenTag, FNeonAIInteractionTagCachedConfigInfo& OutFirstConfiguredTagInfo) const;
	
	UPROPERTY(Transient)
	TMap<FGameplayTag, FNeonAIInteractionTokenRuntimeData> RuntimeSkillInfoMap;

	// 难度变化时，该缓存需要清空
	UPROPERTY(Transient)
	mutable TMap<FGameplayTag, FNeonAIInteractionTagCachedConfigInfoArray> CachedTagLineageMap;

	// 单个Tag配置信息缓存
	UPROPERTY(Transient)
	mutable TMap<FGameplayTag, FNeonAIInteractionTagCachedConfigInfo> CachedTagConfigMap;

#pragma endregion

#pragma region Stimulus

public:
	// 是否可以被视为伤害刺激源目标
	virtual bool CanBeConsideredAsDamageStimulusTarget(const FNeonAIDamageStimulusContext& Context) const;

	// 是否可以被视为伤害刺激源目标，与C++原生实现一起做判断
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_CanBeConsideredAsDamageStimulusTarget(const FNeonAIDamageStimulusContext& Context) const;

private:
	uint8 bHasCanBeConsideredAsDamageStimulusTargetImplementation : 1 = false;

#pragma endregion 

#pragma region Perception

public:
	// --- 扩展性 ---
	// 未来可以在这里添加其他交互数据的存储和管理函数
	// 例如: 获取特定AI的威胁值、记录上次被某类型技能击中的时间等

	void NotifyPerceptionDetected(AActor* Source, bool bDetected, const FGameplayTag& HatredTag);

	void NotifyPerceptionPerceived(AActor* Source, bool bPerceived, const FGameplayTag& HatredTag);

	void NotifyPerceptionIdentified(AActor* Source, bool bIdentified, const FGameplayTag& HatredTag);

	void NotifyPerceptionFinished(AActor* Source);

	// 刷新已感知到Owner的AI身上的感知信息
	void NotifyAIRefreshCachedPerceptionInfo(const TSet<FAISenseID>& SenseIDs) const;

	// 获取Owner作为识别到目标的数量
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	int32 GetBeIdentifiedTargetCount() const;

	// 获取Owner作为识别到目标的Actor数组
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	TArray<AActor*> GetBeIdentifiedTargets() const;

	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	bool WasIdentifiedInPastPeriod(const float Period) const;

	// 通知仇恨信息发生变化
	void NotifyHatred(AActor* Source, bool bHatred);

	// 获取仇恨目标数量
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	int32 GetHatredCount() const { return HatredCount; }

	// 获取仇恨运行时信息
	UFUNCTION(BlueprintCallable, Category = "Interaction Component")
	TArray<FNeonAIInteractionHatredInfo> GetHatredInfos() const
	{
		TArray<FNeonAIInteractionHatredInfo> Result;
		HatredInfoMap.GenerateValueArray(Result);
		return Result;
	}
	
	UPROPERTY(BlueprintAssignable)
	FNeonAIInteraction_PerceptionStateChanged OnPerceptionStateChanged;

	// 仇恨数量改变时触发
	UPROPERTY(BlueprintAssignable)
	FNeonAIInteraction_HatredCountChanged OnHatredCountChanged;

protected:
	// 更新运行时仇恨数据信息，删除无效信息
	// void TickRuntimeHatredInfos(float DeltaTime);
	
	UFUNCTION()
	void OnRep_DetectedState(bool LastState);
	UFUNCTION()
	void OnRep_PerceivedState(bool LastState);
	UFUNCTION()
	void OnRep_IdentifiedState(bool LastState);
	UFUNCTION()
	void OnRep_HatredCount(uint32 LastHatredCount);

public:
	// 是否记录AI目标的详细感知仇恨信息
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction Component|Hatred")
	uint8 bRecordAIDetectedInfoDetails : 1;

	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction Component|Hatred")
	uint8 bRecordAIPerceivedInfoDetails : 1;

	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction Component|Hatred")
	uint8 bRecordAIIdentifiedInfoDetails : 1;

protected:
	UPROPERTY(ReplicatedUsing=OnRep_DetectedState)
	bool bDetectedState = false;
	UPROPERTY(ReplicatedUsing=OnRep_PerceivedState)
	bool bPerceivedState = false;
	UPROPERTY(ReplicatedUsing=OnRep_IdentifiedState)
	bool bIdentifiedState = false;

	// 仇恨数量
	UPROPERTY(ReplicatedUsing=OnRep_HatredCount)
	uint32 HatredCount = 0;

	// 存储仇恨运行时数据，仅在DS上有效
	TMap<TObjectKey<AActor>, FNeonAIInteractionHatredInfo> HatredInfoMap;
	
	FNeonAIInteractionPerceptionRuntimeData CachedAIPerceptionData;

    double EnterCombatStateTimeStamp = -1.f;

#pragma endregion 

#pragma region [Memeory]

public:
	// 被伤害记忆
	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	void AddBeDamagedMemoryInfo(AActor* DamagedActor, const FRepDamageInfo& DamageInfo);

	// 造成伤害记忆
	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	void AddCauseDamageMemoryInfo(AActor* BeDamagedActor, const FRepDamageInfo& DamageInfo);

	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	const FNeonAIInteractionMemoryInfo& GetBeDamagedMemoryInfo() const { return BeDamagedMemoryInfo; }
	
	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	const FNeonAIInteractionMemoryInfo& GetCauseDamageMemoryInfo() const { return CauseDamageMemoryInfo; }

	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	FString DisplayBeDamagedMemoryInfo() const;

	UFUNCTION(BlueprintCallable, Category = "Interaction Component|Memory")
	FString DisplayCauseDamageMemoryInfo() const;

	// Debug only: dump memory data in a readable format.
	FString DumpMemory() const;

protected:
	void UpdateMemoryInfo(const float DeltaTime);
	//float CalcInteractionDamageMemoryTime()

	UFUNCTION()
	void OnOwnerDamageReceived(const FRepDamageInfo& DamageInfo);
	
	// 被伤害记忆
	UPROPERTY(Transient, BlueprintReadOnly)
	FNeonAIInteractionMemoryInfo BeDamagedMemoryInfo;

	// 造成伤害记忆
	FNeonAIInteractionMemoryInfo CauseDamageMemoryInfo;

private:
	FString DumpMemorySection(const TCHAR* Label, const FNeonAIInteractionMemoryInfo& MemoryInfo, TOptional<float> NowOverride = TOptional<float>()) const;
	double NextMemoryDumpTime = -1.0;

#pragma endregion

#pragma region CharacterCompHookInterface

public:
	virtual void OnCharacterDeathStart() override;
	virtual void OnCharacterDeathFinished() override;
	virtual void OnCharacterRespawn() override;
	
#pragma endregion 
};

