#pragma once

#include "CoreMinimal.h"
#include "Base/Events/NeonGameplayEventBase.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "NeonGameplayEvent_AIInvasion.generated.h"

class UFXSystemAsset;
class UNeonGameplayEvent_AIInvasion;
class UAkAudioEvent;
class UAkComponent;
struct FNeonAIInvasionEventConfig;
struct FTimerHandle;

USTRUCT(BlueprintType)
struct FNeonAIInvasionClusterEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	FNeonAIInvasionClusterEntry() = default;
	explicit FNeonAIInvasionClusterEntry(const int32 InClusterIndex, const FVector& InLocation, const int32 InDeliveryNum)
		: ClusterIndex(InClusterIndex), Location(InLocation), DeliveryNum(InDeliveryNum)
	{}

	UPROPERTY()
	int32 ClusterIndex = INDEX_NONE;

	UPROPERTY()
	FVector Location = FAISystem::InvalidLocation;

	UPROPERTY()
	int32 DeliveryNum = 0;
};

USTRUCT(BlueprintType)
struct FNeonAIInvasionClusterArray : public FFastArraySerializer
{
	GENERATED_BODY()

	friend class UNeonGameplayEvent_AIInvasion;
	FNeonAIInvasionClusterArray() = default;
	explicit FNeonAIInvasionClusterArray(UNeonGameplayEvent_AIInvasion* InOwnerEvent)
		: OwnerEvent(InOwnerEvent)
	{}

	// Custom logic for when this item is added/removed/changed on the client
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FastArrayDeltaSerialize<FNeonAIInvasionClusterEntry, FNeonAIInvasionClusterArray>(Entries, DeltaParams, *this);
	}

private:
	UPROPERTY()
	TArray<FNeonAIInvasionClusterEntry> Entries;

	UPROPERTY(NotReplicated, Transient)
	TObjectPtr<UNeonGameplayEvent_AIInvasion> OwnerEvent;
};

template<>
struct TStructOpsTypeTraits<FNeonAIInvasionClusterArray> : public TStructOpsTypeTraitsBase2<FNeonAIInvasionClusterArray>
{
	enum
	{
		WithNetDeltaSerializer = true,
	};
};

UCLASS()
class UNeonGameplayEvent_AIInvasion : public UNeonGameplayEventBase
{
	GENERATED_BODY()

public:
	UNeonGameplayEvent_AIInvasion();
	UNeonGameplayEvent_AIInvasion(AActor* InTrigger, AActor* InInstigator);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginDestroy() override;

	UFUNCTION(BlueprintCallable)
	bool AddClusterEntry(int32 ClusterIndex, const FVector& Location, int32 DeliveryNum);

	UFUNCTION(BlueprintCallable)
	bool RemoveClusterEntry(int32 ClusterIndex);

	UFUNCTION()
	UFXSystemAsset* GetFXSystemAsset() const;

	virtual void OnEventAddedOnClient() override;
	virtual void OnEventRemovedOnClient() override;
	
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnClusterAddedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry);
	void OnClusterAddedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry);
	
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnClusterRemovedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry);
	void OnClusterRemovedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry);
	
protected:
	UFUNCTION()
	void OnRep_ClusterArray();

	const ::FNeonAIInvasionEventConfig* GetInvasionEventConfig() const;
	void HandleClusterAudioOnAdded(const FNeonAIInvasionClusterEntry& ClusterEntry, const FVector& SpawnLocation,
		const ::FNeonAIInvasionEventConfig& InvasionConfig, UWorld* World);
	void HandleClusterAudioOnRemoved(const FNeonAIInvasionClusterEntry& ClusterEntry,
		const ::FNeonAIInvasionEventConfig& InvasionConfig, UWorld* World);
	void StopClusterLoopAudio(int32 ClusterIndex);
	void StopAllLoopAudio();
	void SchedulePreCenterPointFX(const FNeonAIInvasionClusterEntry& ClusterEntry, const FVector& SpawnLocation,
		const FRotator& FXRotator, UFXSystemAsset* PreFXAsset, UFXSystemAsset* CenterFXAsset);
	void TickPreCenterPointFX(int32 ClusterIndex);
	void SpawnCenterPointFX(int32 ClusterIndex);
	void CancelClusterFXTimers(int32 ClusterIndex);
	void CancelAllFXTimers();


	UPROPERTY(ReplicatedUsing=OnRep_ClusterArray, Transient)
	FNeonAIInvasionClusterArray ClusterArray;

	bool bEventAudioActive = false;
	TMap<int32, int32> ClusterLoopPlayingIds;
	TMap<int32, FVector> ClusterAudioLocations;

	struct FPreCenterPointFXSchedule
	{
		int32 TotalCount = 0;
		int32 NextIndex = 0;
		FVector SpawnLocation = FVector::ZeroVector;
		FRotator SpawnRotation = FRotator::ZeroRotator;
		FVector EffectScale = FVector::OneVector;
		TObjectPtr<UFXSystemAsset> PreFXAsset = nullptr;
		TObjectPtr<UFXSystemAsset> CenterFXAsset = nullptr;
		FNeonAIInvasionClusterEntry ClusterEntry;
	};

	TMap<int32, FPreCenterPointFXSchedule> PreCenterPointFXSchedules;
	TMap<int32, FTimerHandle> PreCenterPointFXTimerHandles;
	TMap<int32, FTimerHandle> CenterPointFXTimerHandles;

	mutable float EffectResidualTime = 1.f;
	mutable FVector EffectScale = FVector::OneVector;
};
