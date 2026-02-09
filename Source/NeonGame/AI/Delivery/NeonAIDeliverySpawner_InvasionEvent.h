#pragma once

#include "CoreMinimal.h"
#include "NeonAIDeliverySpawnerBase.h"
#include "NeonAIDeliveryTypes.h"
#include "Base/NeonGameTypes.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonAIDeliverySpawner_InvasionEvent.generated.h"

class UNeonAIInvasionSubsystem;
class UNeonGameplayEvent_AIInvasion;
enum class EGameDifficultyLevel : uint8;

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawner_MonsterInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FGameplayTag Type;

	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="100", UIMax="10"))
	int32 MinSpawnCount = 1;
	
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="100", UIMax="10"))
	int32 MaxSpawnCount = 5;

	UPROPERTY(EditAnywhere, Instanced)
	TObjectPtr<UNeonAIModifierBase> Modifier;

	FORCEINLINE int32 GetSpawnCount(const int32 HorizontalAxisValue) const
	{
		int RandomSpawnCount = FMath::RandRange(MinSpawnCount, MaxSpawnCount);
		if (IsValid(Modifier))
		{
			RandomSpawnCount = Modifier->ModifyValue(HorizontalAxisValue, RandomSpawnCount);
		}
		return RandomSpawnCount;
	}
};

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawner_MonsterGroupInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FNeonAIDeliverySpawner_MonsterInfo> MonsterInfos;

	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="10", UIMax="10"))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawner_MonsterSpawnConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FNeonAIDeliverySpawner_MonsterGroupInfo> MonsterGroupInfos;
};

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawner_MonsterClusterGroupSpawnConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="100", UIMax="10"))
	int32 MinClusterCount = 1;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="100", UIMax="10"))
	int32 MaxClusterCount = 3;
	UPROPERTY(EditAnywhere, Instanced)
	TObjectPtr<UNeonAIModifierBase> Modifier;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="60", UIMax="30"))
	float NextInterval = 1.f;

	// 每个Cluster中生成的第一个AI的延迟时间
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="10", UIMax="10"))
	float InitialSpawnDelay = 1.f;
	// 每个Cluster中生成的AI的最小间隔时间
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="10", UIMax="10"))
	float MinSpawnInterval = 1.f;
	// 每个Cluster中生成的AI的最大间隔时间
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="10", UIMax="10"))
	float MaxSpawnInterval = 1.f;

	FORCEINLINE int32 GetClusterCount(const int32 HorizontalAxisValue) const
	{
		int RandomClusterCount = FMath::RandRange(MinClusterCount, MaxClusterCount);
		if (IsValid(Modifier))
		{
			RandomClusterCount = Modifier->ModifyValue(HorizontalAxisValue, RandomClusterCount);
		}
		return RandomClusterCount;
	}

	FORCEINLINE float GetRandomSpawnInterval() const
	{
		return FMath::RandRange(MinSpawnInterval, MaxSpawnInterval);
	}
};

UCLASS()
class UNeonAIDeliverySpawner_InvasionEvent : public UNeonAIDeliverySpawnerBase
{
	GENERATED_BODY()

public:
	UNeonAIDeliverySpawner_InvasionEvent();
	virtual void Initialize(UNeonAISpawnerSubsystemBase* DeliverySubsystem) override;
	virtual void Reset() override;
	virtual bool GenerateLocation_Sync_Implementation(const float DeltaTime) override;
	virtual void ProcessSpawning_Implementation(const float DeltaTime) override;

	virtual bool IsActive_Implementation() const override;
	
	void ResetRuntimeData();
	
protected:
	UFUNCTION()
	void OnInvasionEventHappened(FGameplayTag EventTag, const FNeonAIInvasionEventData& EventData);

	FNeonAITransformGeneratorParam GetTransformGeneratorParam(const UNeonAIDeliverySubsystem* DeliverySubsystem) const;

	bool StartClusterGroup();

	bool IsLocationGenerateFinished() const;
	
	bool IsCurrentClusterGroupLocationGenerateFinished() const;

	bool IsCurrentClusterLocationGenerateFinished() const;

	bool IsClusterGroupSpawnFinished() const;

	bool GoToNextClusterGroup();

	bool GoToNextCluster();

	void NotifyInvasionEventEnd();

	//bool GetMonsterClusterSpawnParam();

	bool RandomChooseMonsterGroupForCluster();
	
protected:
	UPROPERTY(EditAnywhere, Category="InvasionEvent")
	FGameplayTag InvasionEventTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion"), false);
	UPROPERTY(EditAnywhere, Category="InvasionEvent")
	FGameplayTag OverrideBehaviorState = FGameplayTag::RequestGameplayTag(TEXT("AI.Behavior.ForceCombat"), false);
	UPROPERTY(EditAnywhere, Category="InvasionEvent")
	TMap<EGameDifficultyLevel, FNeonAIDeliverySpawner_MonsterSpawnConfig> MonsterSpawnConfigs;
	UPROPERTY(EditAnywhere, Category="InvasionEvent")
	TArray<FNeonAIDeliverySpawner_MonsterClusterGroupSpawnConfig> MonsterClusterGroupSpawnConfigs;
	UPROPERTY(EditAnywhere, Category="InvasionEvent")
	TSubclassOf<UNeonGameplayEvent_AIInvasion> InvasionEventClass;

	// 暂时无用
	UPROPERTY(EditAnywhere, Category="Base", Meta=(ClampMin="0", UIMin="0"))  
	float MinRadius = 1500.0f;
	UPROPERTY(EditAnywhere, Category="Base", Meta=(ClampMin="0", UIMin="0"))  
	float MaxRadius = 5000.0f;

	UPROPERTY(Transient)
	TObjectPtr<UNeonAIInvasionSubsystem> CachedInvasionSubsystem;
	FGameplayMessageListenerHandle InvasionEventListenerHandle;
	FNeonAIInvasionEventData CachedInvasionEventData;

	// Difficulty Level
	EGameDifficultyLevel GameDifficultyLevel = EGameDifficultyLevel::Difficulty1;

	// Cluster Group
	struct FNeonAIMonsterClusterGroupSpawnParam
	{
		int32 ClusterGroupIndex = INDEX_NONE;
		double ClusterGroupStartTime = -1.f;
		const FNeonAIDeliverySpawner_MonsterClusterGroupSpawnConfig* ClusterGroupSpawnConfig = nullptr;
		int32 RequestClusterNum = 0;
		uint8 bInitialized : 1 = false;
		
		void Reset()
		{
			ClusterGroupIndex = INDEX_NONE;
			ClusterGroupStartTime = -1.f;
			ClusterGroupSpawnConfig = nullptr;
			RequestClusterNum = 0;
			bInitialized = false;
		}

		bool IsClusterGroupValid() const
		{
			return ClusterGroupSpawnConfig != nullptr;
		}
	};
	FNeonAIMonsterClusterGroupSpawnParam ClusterGroupSpawnParam;
	
	// Cluster
	struct FNeonAIMonsterClusterSpawnParam
	{
		int32 ClusterIndex = INDEX_NONE;
		int32 ChosenMonsterGroupIndex = INDEX_NONE;
		double ClusterStartTime = -1.f;
		const FNeonAIDeliverySpawner_MonsterGroupInfo* ClusterGroupSpawnInfo = nullptr;
		int32 LocationGeneratedNum = 0;
		uint8 bInitialized : 1 = false;
		
		void Reset()
		{
			ClusterIndex = INDEX_NONE;
			ChosenMonsterGroupIndex = INDEX_NONE;
			ClusterStartTime = -1.f;
			ClusterGroupSpawnInfo = nullptr;
			LocationGeneratedNum = 0;
			bInitialized = false;
		}

		bool IsClusterIndexValid(const int32 ClusterNum) const
		{
			return ClusterIndex >= 0 && ClusterIndex < ClusterNum;
		}

		bool IsClusterValid() const
		{
			return ClusterGroupSpawnInfo != nullptr;
		}

		bool IsClusterFinished() const
		{
			// TODO 优化
			return LocationGeneratedNum > 0;
		}
	};
	FNeonAIMonsterClusterSpawnParam ClusterSpawnParam;

	TArray<FNeonAIDeliverySpawnParam> SpawnParams;
	TArray<FNeonAIDeliverySpawnResult> SpawnResults;

	UPROPERTY(Transient)
	TObjectPtr<UNeonGameplayEvent_AIInvasion> CachedInvasionEvent;
	
	// 新增：单个怪物的生成时间控制
	struct FMonsterSpawnTimeInfo
	{
		int32 SpawnParamIndex;
		int32 ClusterIndex;
		float SpawnTime;
	};
	mutable TArray<FMonsterSpawnTimeInfo> PendingSpawnTimeInfos;

	int32 LastSpawnClusterIndex = INDEX_NONE;

	// 新增：检查是否可以生成下一个怪物
	bool CanSpawnNextMonster(const UNeonAIDeliverySubsystem* DeliverySubsystem) const;
	
	// 新增：获取下一个要生成的怪物索引
	int32 GetNextMonsterIndexToSpawn(const UNeonAIDeliverySubsystem* DeliverySubsystem) const;

private:
	UPROPERTY(Transient)
	int32 FailedTryGenerateLocationCount = 0;
};
