#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Base/Events/NeonGameplayEventBase.h"
#include "Components/GameStateComponent.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "TimerManager.h"
#include "NeonGameplayEventComponent.generated.h"

class UNeonGameplayEventBase;
class UFXSystemAsset;
class UFXSystemComponent;

USTRUCT(BlueprintType)
struct FNeonGameplayEventEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UNeonGameplayEventBase> EventObject{nullptr};
};

USTRUCT(BlueprintType)
struct FNeonGameplayEventArray : public FFastArraySerializer
{
	GENERATED_BODY()

	friend class UNeonGameplayEventComponent;

	FNeonGameplayEventArray() = default;

	explicit FNeonGameplayEventArray(UNeonGameplayEventComponent* InOwnerComponent) : OwnerComponent(InOwnerComponent) {}

	// Custom logic for when this item is added/removed/changed on the client
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FastArrayDeltaSerialize<FNeonGameplayEventEntry, FNeonGameplayEventArray>(Entries, DeltaParams, *this);
	}
	
private:
	UPROPERTY()
	TArray<FNeonGameplayEventEntry> Entries;
	
	UPROPERTY(NotReplicated, Transient)
	TObjectPtr<UNeonGameplayEventComponent> OwnerComponent;
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayEventArray> : public TStructOpsTypeTraitsBase2<FNeonGameplayEventArray>
{
	enum { WithNetDeltaSerializer = true };
};

UCLASS(BlueprintType, Blueprintable)
class UNeonGameplayEventComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	UNeonGameplayEventComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, BlueprintPure, meta=(WorldContext="WorldContextObject"))
	static UNeonGameplayEventComponent* GetNeonGameplayEventComponent(const UObject* WorldContextObject);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UNeonGameplayEventBase* GetGameplayEvent(FNeonGameplayEventHandle Handle) const;

	// TODO: 使用对象池管理Event，重复利用
	UFUNCTION(BlueprintCallable)
	UNeonGameplayEventBase* CreateGameplayEvent(TSubclassOf<UNeonGameplayEventBase> EventClass);

	// TODO: 使用对象池管理Event，重复利用
	UFUNCTION(BlueprintCallable)
	bool DestroyGameplayEvent(UNeonGameplayEventBase* GameplayEvent);
	
	UFUNCTION(BlueprintCallable)
	bool DelayDestroyGameplayEvent(UNeonGameplayEventBase* GameplayEvent, float DelayTime);

	UFUNCTION(BlueprintCallable)
	bool AddGameplayEvent(UNeonGameplayEventBase* GameplayEvent);

	UFUNCTION(BlueprintCallable)
	bool RemoveGameplayEvent(UNeonGameplayEventBase* GameplayEvent);

	void OnGameplayEventObjectAdd(UNeonGameplayEventBase* GameplayEvent);

	void OnGameplayEventObjectRemove(UNeonGameplayEventBase* GameplayEvent);
	
protected:
	UPROPERTY(Replicated, Transient)
	FNeonGameplayEventArray GameplayEventArray;

	UPROPERTY(Transient)
	TMap<FNeonGameplayEventHandle, TObjectPtr<UNeonGameplayEventBase>> GameplayEventMap;

	UPROPERTY(Transient) // This should also be transient if handles are purely runtime
	int32 NextHandleIndex = 0; // Start from 0 or 1, ensure it doesn't conflict with INDEX_NONE

private:
	// Helper to generate a new unique handle
	FNeonGameplayEventHandle GenerateNewHandle();

private:
	struct FNeonEventFXEntry
	{
		TMap<int32, TObjectPtr<UFXSystemComponent>> ClusterFXComponents;
	};

public:
	UFXSystemComponent* AddEventFX(const FNeonGameplayEventHandle& EventHandle, int32 FXIndex, UFXSystemAsset* FXAsset, const FVector& SpawnLocation, const FRotator& SpawnRotation, const FVector& EffectScale);
	void RemoveEventFX(const FNeonGameplayEventHandle& EventHandle, int32 FXIndex, float DelayTime);
	void ScheduleClearEventFX(const FNeonGameplayEventHandle& EventHandle, float DelaySeconds);
	void ClearEventFX(const FNeonGameplayEventHandle EventHandle);

private:
	TMap<FNeonGameplayEventHandle, FNeonEventFXEntry> EventFXMap;
};
