#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "AI/NeonAICommon.h"
#include "AI/Data/NeonAIDifficultyConfigDataTable.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "NeonAISpawnSubsystem.generated.h"

struct FNeonAICharacterConfigTableRow;
class AActor;
class ANeonCharacter;
class AAIController;
class APawn;
class UBehaviorTree;
class ANeonAICharacter;
class ANeonAIController;
class ANeonAISpawnPatrolPartyActor;

/**
 * AI生成系统
 */
UCLASS(BlueprintType, config = NeonAI, defaultconfig)
class NEONGAME_API UNeonAISpawnSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()
	
protected:
	UNeonAISpawnSubsystem();
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	virtual TStatId GetStatId() const override;
	virtual void Tick(float DeltaTime) override;
	
public:
	bool ShouldSpawnAI(const FNeonAISpawnParameters& NeonAISpawnParams) const;
	
	bool ShouldSpawnActorByPooling() const;
	
	FNeonAISpawnResult SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, ENeonAISpawnType AISpawnType, FGameplayTag OverrideBehavior = FGameplayTag::EmptyTag, ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag = ENeonAISpawnPerformanceModifyFlag::Enable);
	
	FNeonAISpawnResult SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, FGameplayTag OverrideBehavior = FGameplayTag::EmptyTag, ENeonAISpawnPerformanceModifyFlag PerformanceEnableFlag = ENeonAISpawnPerformanceModifyFlag::Enable);
	
	UFUNCTION(BlueprintCallable)
	FNeonAISpawnResult K2_SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, FGameplayTag OverrideBehavior, ENeonAISpawnPerformanceModifyFlag PerformanceEnableFlag = ENeonAISpawnPerformanceModifyFlag::Enable);
	
	UFUNCTION(BlueprintCallable)
	FNeonAISpawnResult K2_SpawnAISimple(const FGameplayTag& AssetTag, const FTransform& Transform);
	
	bool SpawnAI_GM(const FGameplayTag& AssetTag, int32 Count, float RandomDistance, ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag = ENeonAISpawnPerformanceModifyFlag::Enable);
	
	UFUNCTION(BlueprintCallable)
	FNeonAISpawnResult SpawnAIByTag(const FGameplayTag& AssetTag, const FNeonAISpawnRuntimeParameters RuntimeParameters);

	FNeonAISpawnResult SpawnAI(const FNeonAISpawnParameters& NeonAISpawnParams);
	
	UFUNCTION(BlueprintCallable)
	float GetLevelModifierHealthMultiplier(int32 Level);

	UFUNCTION(BlueprintCallable)
	const FNavAgentProperties& GetNavAgentPropertiesRefBySpawnTag(const FGameplayTag& AssetTag);

	UFUNCTION(BlueprintCallable)
	const FNavAgentProperties& GetNavAgentPropertiesRefByPawnClass(const TSubclassOf<ANeonAICharacter>& PawnClass);

	UFUNCTION(BlueprintCallable)
	FNeonAISpawnParameters MakeSpawnParametersSync(const FGameplayTag& AssetTag, const FNeonAISpawnRuntimeParameters& SpawnRuntimeParams);

	/**
	 * 获取生成AI时配置在表格中的默认DA配置。
	 * 如果存在相同类型重载配置DA，则配置在表格中的DA配置则会被过滤。
	 * 如果AI本身DA配置存在相同类型DA，则配置在表格中的DA配置也同样会被过滤。
	 */
	TArray<UNeonAIPrimaryDataAsset*> GetSpawnConfigAssetsOfTable(
		const UNeonAIConfigAsset& AIConfigAsset,
		const FNeonAICharacterConfigTableRow& CharacterConfigRow,
		const FNeonAISpawnRuntimeParameters& SpawnRuntimeParams) const;
	
protected:
	FNeonAISpawnResult SpawnAIInternal(const FNeonAISpawnParameters& SpawnParameters);
	
	void OnPostSpawnAI(const FNeonAISpawnParameters& SpawnParameters, const FNeonAISpawnResult& SpawnResult);

#pragma region [Spawn Difficulty Config]
	
public:
	// 刷新生成难度配置
	UFUNCTION(BlueprintCallable)
	void RefreshSpawnDifficultyConfig();

	// 游戏难度改变时调用，刷新生成难度配置
	UFUNCTION()
	void OnGameplayDifficultyChanged(EGameDifficultyLevel OldDifficultyLevel, EGameDifficultyLevel NewDifficultyLevel);

	// 获取通用生成难度配置，不适用于虫巢
	UFUNCTION(BlueprintCallable)
	const FNeonAIDifficultyConfig_GeneralSpawn& GetGeneralSpawnConfig(const ENeonMonsterSizeType& SizeType);

	// 获取虫巢生成难度配置
	UFUNCTION(BlueprintCallable)
	const FNeonAIDifficultyConfig_Hive& GetHiveSpawnConfig(const ENeonAIHiveType& HiveType);

	// 获取巡逻队生成难度配置
	UFUNCTION(BlueprintCallable)
	const FNeonAIDifficultyConfig_Patrol& GetPatrolSpawnConfig() const;
	
protected:
	struct FNeonAISpawnDifficultyConfig
	{
		// 通用生成难度修改配置
		TMap<ENeonMonsterSizeType, FNeonAIDifficultyConfig_GeneralSpawn> GeneralSpawnConfigs;

		// 虫巢生成难度修改配置
		TMap<ENeonAIHiveType, FNeonAIDifficultyConfig_Hive> HiveSpawnConfigs;

		// 巡逻队生成时间间隔难度配置
		FNeonAIDifficultyConfig_Patrol PatrolSpawnConfigs;

		void Reset()
		{
			GeneralSpawnConfigs.Empty();
			HiveSpawnConfigs.Empty();
			PatrolSpawnConfigs = FNeonAIDifficultyConfig_Patrol();
		}
	};

	// 缓存的难度配置
	FNeonAISpawnDifficultyConfig CachedDifficultyConfig;
	
#pragma endregion 

// 生成请求与队列，异步生成AI
#pragma region [Spawn Request & Queue]
	
public:
	UFUNCTION(BlueprintCallable)
	FNeonAISpawnRequestHandle RequestAISpawn(const FGameplayTag& AITag, const FNeonAISpawnRuntimeParameters& SpawnRuntimeParameters, const FNeonAISpawnPostProcessDelegate& PostProcessDelegate, const UObject* RequestInstigator = nullptr);

	UFUNCTION(BlueprintCallable)
	FNeonAISpawnRequest GetSpawnRequest(const FNeonAISpawnRequestHandle& SpawnRequestHandle);

private:
	// 获取生成AI时配置在表格中的默认DA对象路径。
	TArray<FSoftObjectPath> GetSpawnConfigAssetsPathOfTable(const FNeonAICharacterConfigTableRow& CharacterConfigRow) const;
	
protected:
	void TickAISpawnRequests(const float DeltaTime);

	FNeonAISpawnRequestHandle GetNextRequestToSpawn(int32& InOutHandleIndex);

	ENeonAISpawnRequestStatus ProcessSpawnRequest(const FNeonAISpawnRequestHandle& SpawnRequestHandle, FNeonAISpawnRequest& SpawnRequest);
	
	FNeonAISpawnRequestHandle RequestAISpawnInternal(const FNeonAISpawnRequest& SpawnRequest);

	bool RemoveAISpawnRequest(FNeonAISpawnRequestHandle& SpawnRequestHandle);

	UFUNCTION()
	void OnAIConfigAssetLoaded(FGameplayTag AITag);

protected:
	FNeonAISpawnRequestHandleManager SpawnRequestHandleManager;
	
	TArray<FNeonAISpawnRequest> SpawnRequests;

	std::atomic<uint32> RequestSerialNumberCounter;

	int32 StartingHandleIndex = INDEX_NONE;

	UPROPERTY(Transient)
	FGameplayTagContainer PendingLoadAITags;
	
#pragma endregion 
	
#pragma region [Death]
	
	UFUNCTION()
	void OnSpawnedActorDestroyed(AActor* DestroyedActor);
	
	UFUNCTION()
	void OnSpawnedCharacterDead(ACharacter* DeadCharacter);

	UFUNCTION()
	void OnSpawnedActorPooled(AActor* PooledActor, ENeonPoolingRequestType PoolingRequestType);
	
	// 有AI死亡后在管理列表中移除
	void CharacterDead(ANeonAIController* AIController);
	
#pragma endregion

#pragma region [Performance]

protected:
	static bool ShouldModifyPerformance(const FNeonAISpawnParameters& NeonAISpawnParams, ENeonAISpawnPerformanceModifyFlag& OutPerformanceModifyFlag);
	
	// 临时的修改NeonAI的SignificanceComponent，用于性能优化
	UFUNCTION()
	static void ModifyNeonAISignificanceComponent(APawn* AIPawn, ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag);
	
#pragma endregion

#pragma region [Deprecated]
public:
	UE_DEPRECATED(5.6, "Use Hatred Bucket instead")
	void BroadcastPerceptedTarget(const AAIController* MsgOwner, AActor* TargetActor, float DistanceLimit);
	
#pragma endregion 

public:
	//巡逻队生成的Actor对象class
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config)
	TSoftClassPtr<ANeonAISpawnPatrolPartyActor> SpawnPatrolActorClass;

protected:
	// 只管理NeonAI类型的AI，用于消息通知
	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAIController>> NeonAIControllers;

private:
	void RegisterSpawnedAIActor(AActor* SpawnedActor);
	void UnregisterSpawnedAIActor(AActor* SpawnedActor, const TCHAR* Reason);
	void CompactTrackedSpawnedAIActors();
	void HandleSpawnedCharacterRemoved(ACharacter* Character, const TCHAR* Reason);

	uint32 TotalValidAINum = 0;

	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<AActor>> TrackedSpawnedAIActors;

	UPROPERTY(Transient)
	TMap<FGameplayTag, FNavAgentProperties> CachedNavAgentProperties;
};


