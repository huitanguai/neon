#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "AI/Environment/NeonAIEnvironmentConfigDataAsset.h"
#include "AI/NeonAICommon.h"
#include "IndexedHandle.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "NeonAIEnvironmentSubsystem.generated.h"

class ANeonAIEnvironmentInfluenceArea;

USTRUCT(BlueprintType)
struct FNeonAIEnvironmentStateMessage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (Categories = "AI.EnvironmentTag"))
	FGameplayTag EnvironmentTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnabled = false;

	// 预留优先级，默认=1；后续可按优先级决定覆盖顺序
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority = 1;
};

USTRUCT(BlueprintType)
struct FNeonAIEnvironmentAreaHandle : public FIndexedHandleBase
{
	GENERATED_BODY()

	FNeonAIEnvironmentAreaHandle() = default;

	FNeonAIEnvironmentAreaHandle(int32 InIndex, uint32 InSerialNumber)
		: FIndexedHandleBase(InIndex, InSerialNumber)
	{
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("FNeonAIEnvironmentAreaHandle[%d, %u]"), Index, SerialNumber);
	}

	friend uint32 GetTypeHash(const FNeonAIEnvironmentAreaHandle& Handle)
	{
		return HashCombine(static_cast<uint32>(Handle.GetIndex()), Handle.GetSerialNumber());
	}
};

typedef FIndexedHandleManager<FNeonAIEnvironmentAreaHandle> FNeonAIEnvironmentAreaHandleManager;
typedef THierarchicalHashGrid2D<2, 4, FNeonAIEnvironmentAreaHandle> FNeonAIEnvironmentHashGrid2D;

UCLASS(Abstract, Blueprintable)
class NEONGAME_API UNeonAIEnvironmentSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UNeonAIEnvironmentSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	void RegisterInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area);
	void UnregisterInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area);
	void UpdateInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area);

	UFUNCTION(BlueprintCallable)
	void SetEnvironmentActive(const FGameplayTag EnvironmentTag, const bool bEnabled, int32 Priority = 1);

	UFUNCTION(BlueprintCallable, Category = "Environment|Spawn")
	virtual bool ShouldAffectSpawning(const FNeonAISpawnRuntimeParameters& RuntimeParams) const;

	FGameplayTag ResolveSpawnTag(const FGameplayTag& BaseSpawnTag, const FNeonAISpawnRuntimeParameters& RuntimeParams, bool& bOutOverridden);

	const FGameplayTagContainer& GetActiveEnvironmentTags() const { return ActiveEnvironmentTags; }

	// Weather rules may need an extra range check in script. Default returns true (always affect).
	UFUNCTION(BlueprintNativeEvent, Category = "Environment|Weather")
	bool IsWeatherRuleAffectingLocation(const FGameplayTag& EnvironmentTag, const FVector& Location) const;

protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Environment|Weather")
	bool K2_ShouldCreateSubsystem(UObject* Outer) const;

private:
	struct FNeonAIEnvironmentRuleKey
	{
		FGameplayTag EnvironmentTag;
		FGameplayTag BaseSpawnTag;

		bool operator==(const FNeonAIEnvironmentRuleKey& Other) const
		{
			return EnvironmentTag == Other.EnvironmentTag && BaseSpawnTag == Other.BaseSpawnTag;
		}

		friend uint32 GetTypeHash(const FNeonAIEnvironmentRuleKey& Key)
		{
			return HashCombine(GetTypeHash(Key.EnvironmentTag), GetTypeHash(Key.BaseSpawnTag));
		}
	};

	struct FNeonAIEnvironmentAreaEntry
	{
		TWeakObjectPtr<ANeonAIEnvironmentInfluenceArea> Area;
		FNeonAIEnvironmentAreaHandle Handle;
		FNeonAIEnvironmentHashGrid2D::FCellLocation CellLocation;
		FBox Bounds;
		int32 Priority = 0;
	};

	struct FNeonAIEnvironmentPseudoRandomKey
	{
		FGameplayTag EnvironmentTag;
		FGameplayTag BaseSpawnTag;
		ENeonAISpawnType SpawnType = ENeonAISpawnType::Default;
		int32 AreaOverrideIndex = INDEX_NONE;
		uint32 AreaOverrideSerial = 0;

		bool operator==(const FNeonAIEnvironmentPseudoRandomKey& Other) const
		{
			return EnvironmentTag == Other.EnvironmentTag
				&& BaseSpawnTag == Other.BaseSpawnTag
				&& SpawnType == Other.SpawnType
				&& AreaOverrideIndex == Other.AreaOverrideIndex
				&& AreaOverrideSerial == Other.AreaOverrideSerial;
		}

		friend uint32 GetTypeHash(const FNeonAIEnvironmentPseudoRandomKey& Key)
		{
			return HashCombine(
				HashCombine(GetTypeHash(Key.EnvironmentTag), GetTypeHash(Key.BaseSpawnTag)),
				HashCombine(HashCombine(GetTypeHash(static_cast<uint8>(Key.SpawnType)), GetTypeHash(Key.AreaOverrideIndex)),
					GetTypeHash(Key.AreaOverrideSerial)));
		}
	};

	struct FNeonAIEnvironmentPseudoRandomState
	{
		ENeonAIEnvironmentProbabilityMode Mode = ENeonAIEnvironmentProbabilityMode::TrueRandom;
		int32 BagSize = 0;
		int32 BagIndex = 0;
		TArray<uint8> Bag;
		float Accumulator = 0.f;
		float LastProbability = -1.f;
		float LastAccessTime = 0.f;
		FRandomStream RandomStream;
		bool bSeeded = false;

		void ResetBag(const float Probability, const int32 InBagSize);
		bool Evaluate(const float Probability, const int32 InBagSize);
	};

	void RefreshConfig();
	const FNeonAIEnvironmentSpawnRule* FindRule(const FGameplayTag& EnvironmentTag, const FGameplayTag& BaseSpawnTag) const;
	const UNeonAIEnvironmentConfigDataAsset* GetConfigAsset() const;

	void HandleEnvironmentMessage(FGameplayTag EventTag, const FNeonAIEnvironmentStateMessage& Payload);
	bool GetAreaOverrideProbability(const FVector& Location, const FGameplayTag& EnvironmentTag, ENeonAISpawnType SpawnType, float& OutProbability, bool& bOutForceOverride, int32& OutAreaOverrideIndex, uint32& OutAreaOverrideSerial, ANeonAIEnvironmentInfluenceArea*& OutArea) const;
	bool EvaluateProbability(const FGameplayTag& EnvironmentTag, const FGameplayTag& BaseSpawnTag, ENeonAISpawnType SpawnType, int32 AreaOverrideIndex, uint32 AreaOverrideSerial, float Probability, ENeonAIEnvironmentProbabilityMode Mode, int32 BagSize);
	void CleanupPseudoRandomStates(const float CurrentTime);
	bool IsWeatherEnvironmentTag(const FGameplayTag& EnvironmentTag) const;

private:
	UPROPERTY()
	TObjectPtr<UNeonAIEnvironmentConfigDataAsset> CachedConfigAsset;

	UPROPERTY()
	FGameplayTagContainer ActiveEnvironmentTags;

	// 记录环境Tag的优先级，用于排序；缺省=1。
	UPROPERTY()
	TMap<FGameplayTag, int32> ActiveEnvironmentPriorities;

	TMap<FNeonAIEnvironmentRuleKey, int32> RuleIndexByKey;

	FNeonAIEnvironmentAreaHandleManager AreaHandleManager;
	TMap<FNeonAIEnvironmentAreaHandle, FNeonAIEnvironmentAreaEntry> AreaEntries;
	TMap<TWeakObjectPtr<ANeonAIEnvironmentInfluenceArea>, FNeonAIEnvironmentAreaHandle> AreaHandleMap;
	FNeonAIEnvironmentHashGrid2D AreaGrid;
	float InfluenceGridCellSize = 2000.f;

	TMap<FNeonAIEnvironmentPseudoRandomKey, FNeonAIEnvironmentPseudoRandomState> PseudoRandomStates;
	float NextPseudoRandomCleanupTime = 0.f;

	FGameplayMessageListenerHandle EnvironmentMessageHandle;
};
