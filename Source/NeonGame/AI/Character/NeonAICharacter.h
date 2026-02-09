// AI角色基类，上层基类需和角色保持一致

#pragma once

#include "GameFramework/Character.h"
#include "UObject/ObjectKey.h"
#include "UObject/ScriptInterface.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "Base/Character/NeonCharacterBase.h"
#include "AI/NeonAICommon.h"
#include "AkAudioEvent.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Condition/NeonAIInjuredCondition.h"
#include "AI/Squad/NeonSquadMemberInterface.h"
#include "Destroyable/NeonAISceneDestroyVolumeComponent.h"
#include "Base/Components/NeonMeleeTraceCommon.h"
#include "Interfaces/ReplicatedObjectInterface.h"
#include "Components/SkinnedMeshComponent.h"
#include "NeonAICharacter.generated.h"

enum class EMassActorEnabledType : uint8;
struct FMassEntityHandle;
struct FNeonAIAnimMontageChooserFilterParams;
class UNeonAIAbilityConfigAsset;
class UNeonAIBehaviorStateComponent;
class UNeonAIStateManageComponent;
class UNeonSignificanceComponent;
class UNeonMeleeTraceComponent;
class UChooserTable;
struct FNeonAIBehaviorMessage;
class UNeonAIBehaviorState;
struct FNeonAILimbInjuredAnimStateCalcConfig;
class UGameplayAbility;
class UNeonAICharacterMovementComponent;
class UNeonMassAgentComponent;

USTRUCT(BlueprintType)
struct FNeonAICharacterPtr
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TWeakObjectPtr<class ANeonAICharacter> Character = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int64 Version = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	uint8 bManagedByPool : 1 = false;

	bool operator==(const FNeonAICharacterPtr& Other) const
	{
		return Character == Other.Character
			&& Version == Other.Version
			&& bManagedByPool == Other.bManagedByPool;
	}
};

FORCEINLINE uint32 GetTypeHash(const FNeonAICharacterPtr& InPtr)
{
	const FObjectKey ObjectKey(Cast<UObject>(InPtr.Character.Get()));
	uint32 Hash = HashCombine(GetTypeHash(ObjectKey), GetTypeHash(InPtr.Version));
	return HashCombine(Hash, GetTypeHash(static_cast<uint8>(InPtr.bManagedByPool)));
}

USTRUCT()
struct FNeonAIVisibilityRepData
{
	GENERATED_BODY()

	UPROPERTY()
	ENeonAIVisibilityPriority HighestHiddenPriority = ENeonAIVisibilityPriority::Max;
};

UENUM(BlueprintType)
enum class ENeonAICharacterInvalidationReason : uint8
{
	Unknown,
	PooledAuthority,
	PooledSimulate,
	EndPlay,
	ManualDeinitialize
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonSquadMemberAuthorityPriorityChangedSignature, ANeonAICharacter*, AICharacter, int32, OldPriority, int32, NewPriority);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonAICharacterEnabledStatusChangedDynamicSignature, ANeonAICharacter*, AICharacter, int32, OldStatus, int32, NewStatus);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FNeonAICharacterEnabledStatusChangedSignature, ANeonAICharacter*, int32, int32);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAICharacterInvalidatedDynamicSignature, ANeonAICharacter*, AICharacter, ENeonAICharacterInvalidationReason, Reason);

/** Base class for Character, Designed to be blueprinted */
UCLASS()
class NEONGAME_API ANeonAICharacter : public ANeonCharacterBase, public ILyraTeamAgentInterface, public IReplicatedObjectInterface, public INeonActorPoolInterface, public INeonSquadMemberInterface
{
	GENERATED_BODY()

public:
	// Constructor and overrides
	ANeonAICharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostRegisterAllComponents() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Initialize();
	// 运行时的动态初始化，主要用于对象池对象的初始化
	UFUNCTION()
	virtual void PostInitialize();
	virtual void Deinitialize();
	UFUNCTION(BlueprintPure, Category = "Neon|AI|Lifecycle")
	bool IsAICharacterInitialized() const { return bInitialized; }
	virtual void InitializeRuntimeData();
	virtual void ResetRuntimeData();

	virtual void SpawnDefaultController() override;
	virtual void PostInitializeComponents() override;
	
	virtual void Tick(float DeltaTime) override;
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime = 0) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	// Implement IAbilitySystemInterface
	//virtual  UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	//~ILyraTeamAgentInterface interface
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnLyraTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;
	//~End of ILyraTeamAgentInterface interface

	//~UNeonDamageHandlerInterface interface

	virtual bool IsClientOnlyTarget() override;
	//~End of UNeonDamageHandlerInterface interface
	
	// Begins the death sequence for the character (disables collision, disables movement, etc...)
	UFUNCTION()
	virtual void OnDeathStarted(AActor* OwningActor, float TimeLeft = 0.1f);

	// Ends the death sequence for the character (detaches controller, destroys pawn, etc...)
	UFUNCTION()
	virtual void OnDeathFinished(AActor* OwningActor);

	void RefreshStartupGameplayAbilities();

	virtual bool IsAlive() const override;

	UFUNCTION(BlueprintPure, Category = "Movement", meta = (DisplayName = "Get AI Movement Component"))
	class UNeonAICharacterMovementComponent* GetAIMovementComponent() const;

	// Jump Montage
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump")
	//TSoftObjectPtr<class UAnimMontage> JumpMontageAsset;
protected:
	// The component used to handle ability system interactions
	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon/AI", Meta = (AllowPrivateAccess = "true"))
	//TObjectPtr<class ULyraAbilitySystemComponent> AbilitySystem;

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon/AI", Meta = (AllowPrivateAccess = "true"))
	//TObjectPtr<class UNeonAttackCollisionComponent> AttackCollisionComponent;

	// If true we have initialized our abilities
	UPROPERTY()
	int32 bAbilitiesInitialized;

	// Apply the startup gameplay abilities and effects
	void AddStartupGameplayAbilities();

	// Attempts to remove any startup gameplay abilities 
	void RemoveStartupGameplayAbilities();

	UPROPERTY()
	FOnLyraTeamIndexChangedDelegate OnTeamChangedDelegate;

	UPROPERTY(EditDefaultsOnly, ReplicatedUsing = OnRep_MyTeamID)
	FGenericTeamId MyTeamID;

	UFUNCTION()
	void OnRep_MyTeamID(FGenericTeamId OldTeamID);

	// Health attribute set used by this actor.
	//UPROPERTY()
	//TObjectPtr<const class ULyraHealthSet> HealthSet;
	// Combat attribute set used by this actor.
	//UPROPERTY()
	//TObjectPtr<const class ULyraCombatSet> CombatSet;

	//UPROPERTY()
	//UPROPERTY(EditDefaultsOnly, Category = "Abilities")
	//TObjectPtr<class ULyraAbilitySet> AIAbilitySet;

	void DisableMovementAndCollision();
	void DestroyDueToDeath();
	void UninitAndDestroy();

	// Called when the death sequence for the character has completed
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "OnDeathFinished"))
	void K2_OnDeathFinished();

public:
	// 出生的时候是否在地面上；如果为false，会触发播放一个从地面以下钻出的动画
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AICharacter")
	bool bBornOnTheGround = true;

	UFUNCTION(BlueprintCallable, Category = "AICharacter")
	bool IsBehaviorEnable() const;

	UFUNCTION(BlueprintCallable, Category = "AICharacter")
	void SetBehaviorEnable(bool Enable);

	// 通用蒙太奇播放接口
	UFUNCTION(BlueprintCallable, NetMulticast, Unreliable, Category = "AICharacter")
	void BroadcastPlayAnimMontage(bool bStop, UAnimMontage* Montage, float InPlayRate = 1.0f, FName StartSectionName = NAME_None, bool bServerInclude = true);

	// 通用蒙太奇播放接口(可靠)
	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "AICharacter")
	void BroadcastPlayAnimMontage_Reliable(bool bStop, UAnimMontage* Montage, float InPlayRate = 1.0f, FName StartSectionName = NAME_None, bool bServerInclude = true);

protected:
	// 默认为true，可以控制是否让其能进行相关行为
	bool bBehaviorEnable = true;

#pragma region [领地相关]
public:
	// 设置角色归属领地
	void SetTerritoryID(const FGameplayTag& InTerritoryID);

	// 获取角色归属领地ID
	UFUNCTION(BlueprintCallable)
	FGameplayTag GetTerritoryID() const { return TerritoryID; }
private:
	// 角色归属领地ID
	FGameplayTag TerritoryID;
#pragma endregion
	
#pragma region [能力重载]
public:
	void InitOverloadCapability(const FGameplayTagContainer& InAffiliationTags);
	
	// 设置当前使用能力重载的归属分类Tag
	void SetUseAffiliationTag(const FGameplayTag& InAffiliationTag);

	// 获取当前使用能力重载的归属分类Tag
	UFUNCTION(BlueprintCallable)
	FGameplayTag GetCurrentUseAffiliationTag() const { return CurrentUseAffiliationTag; }
	
private:
	// 当前使用能力重载的归属分类Tag
	FGameplayTag CurrentUseAffiliationTag;
#pragma endregion
	
#pragma region [Dev临时逻辑，供策划开发原型使用]

public:
	// 武器选择，原型使用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dev")
	FDataTableRowHandle WeaponHandleList_Dev;

	// 装备选择，原型使用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dev")
	FDataTableRowHandle ACEHandle_Dev;
	
#pragma endregion 

// 死亡逻辑
#pragma region [Death]
	
public:
	void SetDeathRagdoll(bool bInDeathRagdoll) { bDeathRagdoll = bInDeathRagdoll; }

	bool IsDeathRagdoll() const
	{
		
		return bDeathRagdoll != 0;
	}

	/**
	 * 覆盖死亡倒计时时长（供陷阱等逻辑调用）。
	 * 计算规则与 UHitReactionComponent::CalculateDeathCountdownDuration 一致：
	 * 当 bFullOverride 为 false 时，新值不得短于原始计算的最小值（DeathAnimDuration + CalculatedDissolveDuration + MainBodyDelayDestoryTime），
	 * 且仅在已进入死亡倒计时（OnDeathStarted 已执行）后生效，否则不应用覆盖，避免使用未初始化的 MinimumDeathCountdownDuration。
	 * @param NewDuration 新的倒计时时长
	 * @param bFullOverride true 则完全覆盖当前值；false 则不允许短于原始计算的最小值，默认 false
	 */
	UFUNCTION(BlueprintCallable, Category = "Death")
	void SetDeathCountdownDurationOverride(float NewDuration, bool bFullOverride = false);

	/** 获取当前死亡倒计时时长（供测试/调试打印用） */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Death")
	float GetDeathCountdownDuration() const { return DeathCountdownDuration; }

	/** 供 HitReactionComponent::CalculateDeathCountdownDuration 读取覆盖值 */
	float GetDeathCountdownOverride() const { return DeathCountdownOverride; }
	bool GetDeathCountdownFullOverride() const { return bDeathCountdownFullOverride; }

protected:
	
	UPROPERTY(BlueprintAssignable, Category = "NeonAICharacter")
	FCharacterDeathEvent OnCharacterPreDeath;
	
	virtual void CharacterPreDead();
	
	virtual void CharacterDead() override;

	UPROPERTY(EditAnywhere, Category = "Death")
	FNeonAIInjuredConditionQueryDefinition InjuredToDeathCondition{};

	UPROPERTY(BlueprintReadOnly, Category = "Death")
	uint8 bDeathRagdoll : 1 = false;
	
	// 开始死亡倒计时
	bool StartDeathCountdown = false;
	// 死亡倒计时时长
	float DeathCountdownDuration = 0.1f;
	// 原始计算的最小倒计时时长（来自 CalculateDeathCountdownDuration），用于 SetDeathCountdownDurationOverride 非完全覆盖时的下限
	float MinimumDeathCountdownDuration = 0.1f;
	// 死亡倒计时覆盖值（>0 有效），供 HitReactionComponent::CalculateDeathCountdownDuration 统一读取
	float DeathCountdownOverride = -1.0f;
	// 覆盖模式：true 表示完全覆盖基础计算结果；false 表示在基础最小时长之上取 Max
	bool bDeathCountdownFullOverride = false;
	// 死亡倒计时统计
	float DeathCountdownCount = 0.0f;
	// 死亡回收检测
	void DeathRecyclingCheck(float DeltaTime);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death")
	bool IsClientOnlyObject = false;

	// 进入死亡后多长时间后将其设置为ClientOnly对象，则对象类型会影响范围伤害的判定
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death|Advanced")
	float TimeUntilClientOnlyAfterDeath = 1.0f;

#pragma endregion 

#pragma region [Visibility]

public:
	// 基于优先级的可见性控制
	UFUNCTION(BlueprintCallable)
	void SetHiddenByPriority(ENeonAIVisibilityPriority Priority);
	UFUNCTION(BlueprintCallable)
	void ClearHiddenByPriority(ENeonAIVisibilityPriority Priority);

protected:
	void RefreshVisibilityByPriority();
	void InitializeVisibilityStateIfNeeded();
	void SetVisibilityRequest(ENeonAIVisibilityPriority Priority, bool bInHidden);
	void ClearVisibilityRequest(ENeonAIVisibilityPriority Priority);
	ENeonAIVisibilityPriority FindHighestHiddenPriority() const;
	void UpdateReplicatedHiddenPriority();
	void ScheduleVisibilityRefresh();

	UFUNCTION()
	void OnRep_VisibilityRepData(const FNeonAIVisibilityRepData& PreviousData);

	UPROPERTY(ReplicatedUsing = OnRep_VisibilityRepData)
	FNeonAIVisibilityRepData VisibilityRepData;

	TArray<bool> VisibilityRequests;
	bool bPendingVisibilityRefresh = false;
	bool bHasInitializedVisibilityState = false;

private:
	//权限锁在private内，避免直接调用
	virtual void SetActorHiddenInGame(bool bNewHidden) override;

#pragma endregion

// 出生逻辑
#pragma region [Born]

public:
	void SetSpawnType(ENeonAISpawnType InSpawnType);

	UFUNCTION(BlueprintCallable/*, Category = "NeonAI | Config"*/)
	ENeonAISpawnType GetSpawnType() const { return SpawnType; }
	
	// AI被Spawn时设置的Handle，由Authority写入并复制
	void SetAIHandle(const FNeonAIHandle& InAIHandle);

	void SetSpawnedFromMass(bool bInSpawnedFromMass);

	UFUNCTION(BlueprintCallable)
	bool IsSpawnedFromMass() const { return bSpawnedFromMass; }

	UFUNCTION(BlueprintCallable)
	FORCEINLINE FNeonAIHandle GetAIHandle() const { return AIHandle; }
	
	// 后续可以改为根据相关参数获取匹配的跳跃动画
	UAnimMontage* GetSuitableJumpMontage();

	bool HasShowSelfTimer() const;
	
protected:
	void OnBornStart();

	void OnBornMontageEnd(UAnimMontage* Montage, bool bInterrupted);
	
	void OnBornEnd();

	// 临时逻辑为从地下出生导致Mesh闪到地下的表现
	void HideSelfForUnderGroundBornMontageBegin();

	void HideSelfForUnderGroundBornMontageEnd();

	FOnMontageEnded OnBornMontageEndDelegate;
	
	// 出生时的动画蒙太奇
	UPROPERTY(BlueprintReadOnly, Category = "Born")
	TArray<FNeonAIBornMontageConfig> BornMontageConfigs;

	// 出生动画选择表 (从PawnData加载)
	UPROPERTY(BlueprintReadOnly, Category = "Born")
	TObjectPtr<UChooserTable> LoadedSpawnAnimationChooser;

	// 出生时的动画播放速率
	UPROPERTY(BlueprintReadOnly, Category = "Born")
	float BornMontagePlayRate = 1.f;

	// 出生类型
	UPROPERTY(Transient, Replicated)
	ENeonAISpawnType SpawnType;

	// 是否从Mass实体出生
	UPROPERTY(Transient, Replicated)
	uint8 bSpawnedFromMass : 1 = false;

	// 出生时隐藏延迟到显示时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Born")
	float HiddenDelayToDisplayTime = 0.2f;

	EVisibilityBasedAnimTickOption CachedVisibilityBasedAnimTickOption;
	bool bHasChangeAnimTickOptionOnBorn = false;

	// AI Handle 网络同步
	UPROPERTY(Transient, ReplicatedUsing = OnRep_AIHandle)
	FNeonAIHandle AIHandle;

	UFUNCTION()
	void OnRep_AIHandle();

	UPROPERTY()
	TSoftObjectPtr<class UAnimMontage> JumpMontage;

	UPROPERTY(Transient)
	FTimerHandle HideSelfEndTimerHandle;
	
#pragma endregion 

// 配置
#pragma region [Config]
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "NeonAI | Config")
	TObjectPtr<const UNeonAIAbilityConfigAsset> AICommonAbilityConfig;

	// 设置AI配置总表资产
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	void SetAIConfigAsset(const UNeonAIConfigAsset* InAIConfigAsset);

	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	const UNeonAIConfigAsset* GetAIConfigAsset() const { return AIConfigAsset; }

	void ProcessAIConfigAsset(bool bForce = false);

	const FNeonAIConfig& GetAICharacterConfig() const { return AICharacterConfig; }

	// 获取指定类型的AI配置资产
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	const UNeonAIPrimaryDataAsset* GetAIPrimaryDataAssetByClass(TSubclassOf<UNeonAIPrimaryDataAsset> InPrimaryDataAssetClass) const;

	// 设置AITag
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	void SetAITag(const FGameplayTag& InAITag);

	// 设置类型ID
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	void SetTypeID(int32 InTypeID);

	// 获取类型ID
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	int32 GetTypeID() const { return TypeID; }

	// 获取AITag
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	FGameplayTag GetAITag() const { return AITag; }
	
	// 设置角色等级
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	void SetAILevel(int32 InLevel);

	// 获取角色等级
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	FORCEINLINE int32 GetAILevel() const { return AILevel; }

	UFUNCTION(BlueprintCallable)
	float GetLevelModifierHealthMultiplier();
	
	// 设置角色技能配置项
	void ApplyAIAbilityConfig(const UNeonAIAbilityConfigAsset* InAIAbilityConfig);

	// 应用角色通用配置项
	void ApplyAIPawnData(UNeonAIPawnData* InPawnData);

	// 获取角色通用配置项
	UFUNCTION(BlueprintCallable, Category = "NeonAI | Config")
	const UNeonAIPawnData* GetAIPawnData() const { return PawnData; }

	// 设置运行时动态覆盖子配置资产
	void SetRuntimeOverrideConfigAssets(const TArray<TObjectPtr<UNeonAIPrimaryDataAsset>>& InOverrideConfigAssets);

#if WITH_EDITOR
	
	// 链接AI配置资产，仅在编辑器下供工具使用
	UFUNCTION(BlueprintCallable)
	void LinkAIConfigAsset(const UNeonAIConfigAsset* InAIConfigAsset);
	
#endif

protected:
	// 设置AI角色总表配置
	void SetAICharacterConfig(const FNeonAIConfig& InAIConfig, bool bForce = false);
	
	// 应用AI角色总表配置
	void ProcessAICharacterConfig();

	UFUNCTION()
	void OnRep_AICharacterConfigAsset(const UNeonAIConfigAsset* OldAsset);

	// TODO: 后续考虑AI部分配置资产不打入客户端包体，需要同步的配置资产单独同步
	// AI的完整配置项，包含角色配置项与控制器配置项，只在服务器上一定有效，客户端可能无效，单个组件的配置如果需要同步自行处理
	// 不允许动态修改配置资产，作为静态的资产同步资产路径到客户端，流量较小
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAIConfig", ReplicatedUsing = OnRep_AICharacterConfigAsset)
	TObjectPtr<const UNeonAIConfigAsset> AIConfigAsset;

	// AI角色配置项，只在服务器上一定有效，客户端可能无效，单个组件的配置如果需要同步自行处理
	UPROPERTY(Transient)
	FNeonAIConfig AICharacterConfig;

	// TODO: 新增RuntimeOverrideConfig配置项，用于动态覆盖部分配置

	// AI标签
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAIConfig", Replicated)
	FGameplayTag AITag;

	// 类型ID，用于区分不同的AI类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAIConfig", Replicated)
	int32 TypeID = 0;

	// 怪物等级
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAIConfig", Replicated)
	int32 AILevel = 0;
	
	UPROPERTY()
	TObjectPtr<const UNeonAIAbilityConfigAsset> AIAbilityConfig;

	UPROPERTY()
	TObjectPtr<UNeonAIPawnData> PawnData;

private:
	FLyraAbilitySet_GrantedHandles GrantedAbilityHandles;

	uint8 bInitialized : 1 = false;
	uint8 bHasInvalidatedThisInit : 1 = false;
	uint8 bHasPendingInvalidation : 1 = false;

	ENeonAICharacterInvalidationReason PendingInvalidationReason = ENeonAICharacterInvalidationReason::Unknown;
	uint32 LastInvalidatedBusyVersion = INeonActorPoolInterface::INVALID_VERSION;

	void ResetInvalidationState();
	void MarkPendingInvalidation(ENeonAICharacterInvalidationReason Reason);
	void BroadcastInvalidationIfNeeded();

	// 运行时动态覆盖子配置（按需设置，随同步数据下发）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonAI|Config", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> RuntimeOverrideCharacterConfigs;

	// 运行时控制器配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonAI|Config", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> RuntimeOverrideControllerConfigs;

	// 下发到客户端的子配置列表（可选路径）
	UPROPERTY(Transient, ReplicatedUsing = OnRep_AIConfigSyncData)
	FNeonAIConfigSyncData ReplicatedConfigSyncData;

	// 仅本地缓存，避免重复生成
	FNeonAIConfigSyncData LocalConfigSyncData;

	UFUNCTION()
	void OnRep_AIConfigSyncData();

	void ApplyConfigList(const TArray<UNeonAIPrimaryDataAsset*>& ConfigList);

	// 构建同步数据（服务器）
	void BuildConfigSyncData(FNeonAIConfigSyncData& OutSyncData) const;

#pragma endregion

// 移动
#pragma region [Movement]
	
public:
	virtual FVector GetPawnViewLocation() const override;

	virtual void RecalculateBaseEyeHeight() override;
	
	virtual void LaunchCharacter(FVector LaunchVelocity, bool bXYOverride, bool bZOverride) override;
	
	UFUNCTION(BlueprintCallable, Category = "NeonAI|Movement")
	bool IsFocusingGameplayThing() const { return FocusGameplayActor.IsValid() || FAISystem::IsValidLocation(FocalGameplayPoint); }

	UFUNCTION(BlueprintCallable, Category = "NeonAI|Movement")
	FVector GetGameplayFocalPoint() const { return FocusGameplayActor.IsValid() ? FocusGameplayActor->GetActorLocation() : FocalGameplayPoint; }

	UFUNCTION(BlueprintCallable, Category = "NeonAI|Movement")
	AActor* GetGameplayFocusActor() const { return FocusGameplayActor.Get(); }

	UFUNCTION(BlueprintCallable, Category = "PathFollowing")
	FVector GetCurrentPathDestination() const;

	UFUNCTION(BlueprintCallable, Category = "PathFollowing")
	FVector GetCurrentPathTargetLocation() const;

	void SetGameplayFocalPoint(const FVector& NewGameplayFocalPoint);
	
	void SetGameplayFocusActor(AActor* NewFocusActor);

	void SetEnableProgramRotation(const bool bEnable) { bEnableProgramFollowControllerRotation = bEnable; }

protected:
	virtual void OnRep_ReplicateMovement() override;
	
	UFUNCTION()
	void OnRep_FocusGameplayActor(TWeakObjectPtr<AActor> LastFocusActor);

	UFUNCTION()
	void OnRep_FocalGameplayPoint(const FVector& LastFocusPoint);

protected:
	UPROPERTY(Transient, ReplicatedUsing = OnRep_FocusGameplayActor)
	TWeakObjectPtr<AActor> FocusGameplayActor;

	UPROPERTY(Transient, ReplicatedUsing = OnRep_FocalGameplayPoint)
	FVector FocalGameplayPoint = FAISystem::InvalidLocation;

	uint8 bEnableProgramFollowControllerRotation : 1;

#pragma endregion

// Anim
#pragma region [Anim]

public:
	// 生成动画蒙太奇选择器过滤参数，仍需要填充ChooserType和FilterTags
	UFUNCTION(BlueprintCallable)
	FNeonAIAnimMontageChooserFilterParams MakeAnimMontageChooserFilterParams();

	UFUNCTION(BlueprintCallable, Category = "SMove")
	void SetSmoothYawDiff(const float InNewSmoothDiff);

	UFUNCTION(BlueprintPure, Category = "SMove")
	float GetSmoothYawDiff() const;

	UFUNCTION(BlueprintCallable, Category = "SMove")
	void SetCustomSmoothYawDiff(const float NewCustomSmoothYawDiff);

	
	
	// 设置LookAtTag
	UFUNCTION(BlueprintCallable, Category = "LookAt")
	void SetLookAtTag(const FGameplayTag& InLookAtTag);
	
	UFUNCTION(BlueprintCallable, Category = "LookAt")
	void SetLookAtTagEnable(bool EnableLookAt);

	// 获取LookAtTag
	UFUNCTION(BlueprintCallable, Category = "LookAt")
	FGameplayTag GetLookAtTag() const { return LookAtTag; }

	// LookAt标签
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAIConfig", Replicated)
	FGameplayTag LookAtTag;



protected:

	UPROPERTY(Transient, Replicated)
	float SmoothYawDiff = 0.f;

	UPROPERTY(Transient, Replicated)
	float CustomSmoothYawDiff = 0.f;

	UPROPERTY(Transient, Replicated)
	bool bOverrideSmoothDiff = false;
#pragma endregion 

// VMM动画
#pragma region [VMM]

public:
	void SetDefaultGaitGameplayTag(const FGameplayTag& GaitGameplayTag);

	void SetDefaultStanceGameplayTag(const FGameplayTag& StanceGameplayTag);
	
	virtual bool SetRotationMode4GameplayTag(const FGameplayTag& RotationModeGameplayTag) override;

	virtual void OnTimer0_001() override;
	
public:
	TArray<FGameplayTag> GetRotationModeGameplayTags();

	TArray<FGameplayTag> GetGaitGameplayTags();

	TArray<FGameplayTag> GetStanceGameplayTags();

	virtual const FGameplayTag& GetLocomotionGaitModeWalk() override;
	virtual const FGameplayTag& GetLocomotionRotationModePivotal() override;

	// Get Locomotion Tags Container For DT To Match Dataset.
	virtual FGameplayTagContainer GetLocomotionTags_Implementation() override;

private:
	// 更新移动模式Tag
	void UpdateRotationModeTag();

#pragma endregion

// 通用状态管理
#pragma region [State Manage]

public:
	UFUNCTION(BlueprintPure, Category = "State Manage", meta = (DisplayName = "Get AI State Manage Component"))
	UNeonAIStateManageComponent* GetAIStateManageComponent() const { return AIStateManageComponent; }

	void SetAIStateManageComponent(UNeonAIStateManageComponent* NewAIStateManageComponent)
	{
		AIStateManageComponent = NewAIStateManageComponent;
	}
	
protected:
	UPROPERTY()
	TObjectPtr<UNeonAIStateManageComponent> AIStateManageComponent;

public:
	
	UFUNCTION(BlueprintCallable, Category = "AICharacter|BehaviorState")
	FGameplayTag GetCurrentBehaviorStateTag() const;

	UFUNCTION(BlueprintCallable, Category = "AICharacter|BehaviorState")
	bool IsInBattleState() const;

#pragma endregion 

// 受伤/断肢状态管理 TODO: 迁入AI通用状态管理中
#pragma region [Injured]
	
public:
	UFUNCTION(BlueprintCallable, Category = "Injured")
	void KillSelf(FString Reason);

	UFUNCTION(BlueprintCallable, Category = "Injured")
	bool ReceiveInjuredTag(FGameplayTag InjuredTag);

	UFUNCTION(BlueprintCallable, Category = "Injured")
	ENeonAILimbInjuredFlags GetInjuredFlags() const { return (ENeonAILimbInjuredFlags)InjuredState; }

	UFUNCTION(BlueprintCallable, Category = "Injured")
	ENeonAILimbInjuredAnimState GetInjuredAnimState() const { return InjuredAnimState; }

	UFUNCTION(BlueprintCallable, Category = "Injured")
	bool IsInjured() const;

	UFUNCTION(BlueprintCallable, Category = "Injured")
	const FGameplayTagContainer& GetInjuredSeveredLimbTags() const { return InjuredSeveredLimbTags; }
	
	// 返回值对应是否造成死亡
	UFUNCTION(BlueprintCallable, Category = "Injured")
	bool ReceiveDestoriedBodyPartTag(FGameplayTag DestoriedBodyPartTag);

	// 是否去掉某个部位破坏Tag
	UFUNCTION(BlueprintCallable, Category = "Injured")
	void RemoveDestoriedBodyPartTag(FGameplayTag DestoriedBodyPartTag);

	UFUNCTION(BlueprintCallable, Category = "Injured")
	const FGameplayTagContainer& GetDestoriedBodyPartTags() const { return DestoriedBodyPartTags; }

protected:
	struct FNeonAIInjuredAnimInfo
	{
		FNeonAIInjuredAnimInfo(const ENeonAILimbInjuredAnimState& InInjuredState, const FNeonAIAnimLogicState& InLogicState)
			: AnimStateEnum(InInjuredState), AnimLogicState(InLogicState)
		{}
		
		ENeonAILimbInjuredAnimState AnimStateEnum;
		
		FNeonAIAnimLogicState AnimLogicState;
	};
	
	//UFUNCTION(BlueprintCallable, Category = "Injured")
	FNeonAIInjuredAnimInfo CalculateInjuredAnimState();

	FNeonAIInjuredAnimInfo RefreshInjuredStateDerivedData();

	UFUNCTION()
	void OnRep_InjuredState(uint8 PreviousInjuredState);
	
	// AI受伤肢体状态
	UPROPERTY(EditAnywhere, Category = "Injured", ReplicatedUsing = OnRep_InjuredState, Meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonAILimbInjuredFlags"))
	uint8 InjuredState;

	uint8 bInjuredAnimFlagsSorted : 1;

	// AI受伤对应的动画状态, TODO: 移除冗余的动画状态配置，使用VMM对应的状态Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Injured")
	ENeonAILimbInjuredAnimState InjuredAnimState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Injured", DisplayName="InjuredAnimTransitions")
	TArray<FNeonAILimbInjuredAnimStateCalcConfig> InjuredAnimFlags;

	// 受伤对应的动画状态Tag结合，供VMM使用
	UPROPERTY(Transient)
	FGameplayTagContainer InjuredSeveredLimbTags;

	// 部位破坏对应的状态Tag集合
	UPROPERTY(BlueprintReadOnly, Replicated)
	FGameplayTagContainer DestoriedBodyPartTags;
	
#pragma endregion 

// 攻击与受击
#pragma region [Attack & Hit]
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	ENeonMonsterSizeType MonsterSizeType = ENeonMonsterSizeType::Medium;

	UFUNCTION(BlueprintCallable, Category = "Damage")
	ENeonMonsterSizeType GetMonsterSizeType() const { return MonsterSizeType; }

	UFUNCTION(BlueprintCallable, Category = "Damage")
	bool IsMonsterSizSmaller(const ANeonAICharacter* TagetAI) const;

	UFUNCTION(BlueprintCallable, Category = "Damage")
	bool IsMonsterSizeBigger(const ANeonAICharacter* TagetAI) const;

	// 枪械武器受击
	void ShootWeaponHit(AActor* DamageInstigator, bool CanBeBlock);
	
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	float GetMaxHealth();

	void OnHitAnimStart(const FString& HitLevelStr);

	void OnHitAnimEnd();
	
	UFUNCTION(BlueprintCallable, Category = "NeonCharacter")
	UNeonMeleeTraceComponent* GetMeleeTraceComponent() const { return MeleeTraceComp; }
	
	const FNetworkGUID& GetNetworkGUID() const {
		return CacheNetGUID;
	}

	// 缓存的攻击位置，需在服务器上设置
	UFUNCTION(BlueprintCallable, Category = "AICharacter|Attack")
	void SetCachedAttackLocation(const FVector& InAttackLocation);

	UFUNCTION(BlueprintCallable, Category = "AICharacter|Attack")
	void ResetCachedAttackLocation();

	UFUNCTION(BlueprintPure, Category = "AICharacter|Attack")
	FVector GetCachedAttackLocation() const { return CachedAttackLocation; }

	UFUNCTION(BlueprintPure, Category = "AICharacter|Attack")
	bool HasValidCachedAttackLocation() const;

protected:
	FRotator CachedControllerRotation;

	//体型倍率
	UPROPERTY(Transient, ReplicatedUsing = OnRep_MonsterScaleMultiplier)
	float ReplicatedMonsterScaleMultiplier = 1.0f;

	UPROPERTY(Transient)
	FVector BaseActorScale3D = FVector::OneVector;

	UPROPERTY(Transient)
	bool bHasCachedBaseScale = false;

	void CacheBaseScaleIfNeeded();
	void ApplyMonsterScaleMultiplier();

	UFUNCTION()
	void OnRep_MonsterScaleMultiplier();

	int32 HitAnimStackCount = 0;

	uint8 bHasPausedBrain : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage")
	TObjectPtr<UNeonMeleeTraceComponent> MeleeTraceComp = nullptr;

	// AI对客户端玩家的相机震动指针缓存
	UPROPERTY(Transient, BlueprintReadWrite)
	TWeakObjectPtr<UCameraShakeBase> CachedCameraShakeToPlayer = nullptr;

	FNetworkGUID CacheNetGUID;

	UPROPERTY(Transient, ReplicatedUsing = OnRep_CachedAttackLocation)
	FVector CachedAttackLocation = FAISystem::InvalidLocation;
	
protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Damage")
	void OnShootWeaponHit(AActor* DamageInstigator, bool CanBeBlock);

	void OnShootWeaponHit_Implementation(AActor* DamageInstigator, bool CanBeBlock);

	// 处理伤害事件
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	// 报告伤害感知事件
	UFUNCTION(BlueprintCallable, Category = "Damage")
	static void ReportDamagePerceptionEvent(const FNeonAIDamageStimulusContext& Context);

	// 处理血量更改事件
	void HandleHealthChanged(AActor* InDamageInstigator, AActor* InDamageCauser, const FGameplayEffectSpec* InDamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);

	// 处理断肢事件
	UFUNCTION()
	void HandleBodyPartDismember(const FName& BoneName, const FGameplayTag& BodyPartDismemberTag);

	// 处理近战击中事件
	UFUNCTION()
	void HandleMeleeTraceHit(const FHitResult& HitResult, const FGameplayTag& GameplayTag, FNeonMeleeTraceInstanceHandle TraceHandle);
	
	UFUNCTION()
	void OnDamageEventReceived(const FRepDamageInfo& DamageInfo);

	UFUNCTION()
	void OnRep_CachedAttackLocation();
	
#pragma endregion 

// 异常状态检测
#pragma region [Exception Handling]

	// 强制贴地
	void ForceSetToNavigationLocation();
	
	/** 怪物掉到地面以下会处于Falling状态，多远距离后，自行销毁 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exception")
	float FallBelowGroundDistanceThreshold = 5000.0f;

	/** 怪物异常掉落检测时间间隔 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exception")
	float FallBelowGroundCheckTimeInterval = 2.0f;

	static int32 FallBelowGroundExceptionCount; // 统计异常掉落记录
	float FallBelowGroundCheckTime = 0.0f;
	bool EnableFallBelowGroundCheck = false;
	FVector LastFallingStartPosition = FVector::ZeroVector; // 记录开始掉落的位置

	void AbnormalStatusDetection(float DeltaTime);
#pragma endregion 

// 场景破坏
#pragma region [SceneDestroy]
public:
	UFUNCTION(BlueprintCallable, Category = "SceneDestroy")
	UNeonAISceneDestroyVolumeComponent* GetSceneDestroyVolumeComponent() const { return SceneDestroyVolumeComp; }
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonAISceneDestroyVolumeComponent> SceneDestroyVolumeComp;
#pragma endregion

// Mass
#pragma region [Mass]

public:
	UFUNCTION(BlueprintCallable, Category = "Mass")
	UNeonMassAgentComponent* GetMassAgentComponent() const;

	void SetMassAgentComponent(UNeonMassAgentComponent* InMassAgentComponent);

	// 是否有MassLOD等级
	UFUNCTION(BlueprintCallable, Category = "Mass")
	bool HasMassLOD() const;

	// 获取Mass系统中计算的LOD等级
	UFUNCTION(BlueprintCallable, Category = "Mass")
	int32 GetMassLOD() const;

	// 是否从Mass实体派生
	UFUNCTION(BlueprintCallable, Category = "Mass")
	bool IsDerivedFromMassEntity() const { return bDerivedFromMassEntity; }

	void SetDerivedFromMassEntity(bool bInDerivedFromMassEntity)   { bDerivedFromMassEntity = bInDerivedFromMassEntity; }

	UFUNCTION(BlueprintCallable, Category = "Mass")
	bool GetMassEntity(FMassEntityHandle& OutEntityHandle) const;

	UFUNCTION(BlueprintCallable)
	int32 GetEnabledStatus() const { return EnabledStatus; }

	void OnSetActorEnabledByMass(const EMassActorEnabledType EnabledType);

	FNeonAICharacterEnabledStatusChangedSignature& GetMutableEnabledStatusChangedDelegate() { return OnEnabledStatusChangedDelegate; }

protected:
	UPROPERTY(BlueprintAssignable, BlueprintReadWrite)
	FNeonAICharacterEnabledStatusChangedDynamicSignature OnEnabledStatusChangedDynamicDelegate;
	
	FNeonAICharacterEnabledStatusChangedSignature OnEnabledStatusChangedDelegate;

private:
	UPROPERTY(VisibleDefaultsOnly, Transient)
	TObjectPtr<UNeonMassAgentComponent> MassAgentComponent = nullptr;

	int32 EnabledStatus = 1;

	uint8 bDerivedFromMassEntity : 1 = false;

#pragma endregion 

// 性能——重要度管理
#pragma region [Significance]

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|Character")
	UNeonSignificanceComponent* GetSignificanceComponent();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonSignificanceComponent> NeonSignificanceComponent;
	
#pragma endregion

// Squad Interface
#pragma region[Squad]
public:
	// ~INeonSquadMemberInterface Begin
	virtual void SetSquadID_Implementation(int32 ID) override;
	virtual int32 GetSquadID_Implementation() const override;
	virtual int32 GetSquadMemberAuthorityPriority_Implementation() const override;
	virtual void SetSquadMemberAuthorityPriority_Implementation(int32 NewPriority) override;
	virtual void RegisterSquadMemberAuthorityPriorityChanged_Implementation(UObject* Listener, FName FunctionName, bool bRegister) override;
	virtual void ReceiveSquadOrder_MoveTo_Implementation(FVector TargetLocation) override;
	virtual void ReceiveSquadOrder_Stop_Implementation() override;
	virtual void ReceiveSquadOrder_Attack_Implementation(AActor* TargetActor) override;
	virtual FVector GetSquadMemberLocation_Implementation() const override;
	virtual float GetSquadMemberCurrentAnimationAverageSpeed_Implementation() const override;
	virtual float GetSquadMemberCurrentAnimationSpeed_Implementation() const override;
	virtual void SetSquadMemberTargetSpeed_Implementation(float NewSpeed) override;
	virtual float GetSquadMemberMoveSpeedScale_Implementation() const override;
	virtual void SetSquadMemberMoveSpeedScale_Implementation(float NewSpeedScale) override;
	virtual ENeonAIBehaviorState GetSquadMemberBehaviorState_Implementation() const override;
	virtual ENeonAIBehaviorStateGroup GetSquadMemberBehaviorStateGroup_Implementation() const override;
	virtual void RegisterSquadMemberBehaviorStateChanged_Implementation(UObject* Listener, FName FunctionName, bool bRegister) override;
	// ~INeonSquadMemberInterface End

	UPROPERTY(BlueprintAssignable, Category = "Neon|Squad")
	FNeonSquadMemberAuthorityPriorityChangedSignature OnSquadMemberAuthorityPriorityChanged;

protected:
	UPROPERTY(Transient, Replicated)
	int32 SquadID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Squad")
	int32 SquadAuthorityPriority = 0;

#pragma endregion

// 性能——对象池
#pragma region [ActorPooling]

public:
	UFUNCTION(BlueprintCallable)
	FNeonAICharacterPtr GetNeonAICharacterPtr();

	UPROPERTY(BlueprintAssignable, Category = "Neon|AI|Lifecycle")
	FNeonAICharacterInvalidatedDynamicSignature OnCharacterInvalidated;

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Lifecycle")
	void K2_RegisterOnCharacterInvalidated(UObject* Object, FName FunctionName, bool bRegister);

	// INeonActorPoolInterface
	virtual bool IsManagedByPool() const override;
	virtual void SetManagedByPool(bool bInIsManagedByPool) override;
	virtual void SetElementStatus(const ENeonActorPoolElementStatus InElementStatus) override;

	UFUNCTION(BlueprintCallable, Category = "ActorPooling")
	void K2_RegisterOnActorPooled(UObject* Object, FName FunctionName, bool bRegister);

	UFUNCTION(BlueprintCallable, Category = "ActorPooling")
	void K2_RegisterOnActorUnpooled(UObject* Object, FName FunctionName, bool bRegister);

protected:
	virtual void PostNetReceive() override;
	// IReplicatedObjectInterface
	virtual bool ShouldClientDestroyWhenNotRelevant() override;
	virtual void OnLostRelevancy() override;
	
	virtual void OnPickFromPool(const ENeonPoolingRequestType) override;
	virtual void OnPreReturnToPool(const ENeonPoolingRequestType) override;
	virtual void OnPostReturnToPool(const ENeonPoolingRequestType) override;

	UFUNCTION(BlueprintImplementableEvent)
	void ReceiveOnPickFromPool(const ENeonPoolingRequestType PoolingRequestType);
	UFUNCTION(BlueprintImplementableEvent)
	void ReceiveOnPreReturnToPool(const ENeonPoolingRequestType PoolingRequestType);
	
protected:
	UFUNCTION()
	void OnRep_IsManagedByPool();

	UFUNCTION()
	void OnRep_PoolingReplicatedInfo(const FNeonActorPoolingReplicatedInfo& OldReplicatedInfo);
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActorPooling", Meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonPoolingAffectProperty"))
	uint8 PoolingAffectProperty = static_cast<uint8>(ENeonPoolingAffectProperty::All ^ ENeonPoolingAffectProperty::Physics);
	
	UPROPERTY(Transient, ReplicatedUsing=OnRep_IsManagedByPool)
	bool bReplicatedIsManagedByPool = false;

	UPROPERTY(Transient, ReplicatedUsing=OnRep_PoolingReplicatedInfo)
	FNeonActorPoolingReplicatedInfo PoolingReplicatedInfo;
	
	uint8 bReturnToPoolByLostRelevancy : 1 = false;

	uint8 bHasRecRepPoolingOnce : 1 = false;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UActorComponent>> CacheTickableCompList;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UActorComponent>> CachePhysicsCompList;
#pragma endregion

#pragma region [Debug]
	
public:
	virtual void DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;
	
protected:
	// 调试位置绘制功能
	void DrawDebugLocation();
	
	// 调试速度绘制功能
	void DrawDebugVelocity();

	// AI角色调试日志输出
	void TickAIDebugLogging(float DeltaTime);
	
	// 用于记录上次位置，用于调试位置变化
	FVector LastDebugLocation = FVector::ZeroVector;

	float AIDebugLogNextTime = 0.f;
	float AIDebugLogTimeSinceMove = 0.f;
	float AIDebugLogRandomOffset = -1.f;
	FVector AIDebugLogLastMoveLocation = FVector::ZeroVector;
	
#pragma endregion 
};
