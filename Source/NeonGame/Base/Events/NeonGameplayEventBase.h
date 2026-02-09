#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "Chaos/Adapters/GeometryCollectionComponentCacheAdapter.h"
#include "NeonGameplayEventBase.generated.h"

USTRUCT(BlueprintType)
struct FNeonGameplayEventHandle
{
	GENERATED_BODY()

	FNeonGameplayEventHandle() = default;
	FNeonGameplayEventHandle(const int32 InIndex) : Index(InIndex) {}
	
	UPROPERTY(VisibleAnywhere, Transient)
	int32 Index = INDEX_NONE;

	bool operator==(const FNeonGameplayEventHandle& Other) const
	{
		return Other.Index == Index;
	}

	bool operator!=(const FNeonGameplayEventHandle& Other) const
	{
		return !operator==(Other);
	}

	bool operator<(const FNeonGameplayEventHandle& Other) const
	{
		return Index < Other.Index;
	}

	friend uint32 GetTypeHash(const FNeonGameplayEventHandle& Handle)
	{
		// 直接使用其核心成员 Index 的哈希值
		// 对于基本类型如 int32, GetTypeHash 已经由UE提供
		return GetTypeHash(Handle.Index);
	}

	bool IsValid() const
	{
		return Index != INDEX_NONE;
	}

	void Reset()
	{
		Index = INDEX_NONE;
	}

	FString DebugGetDescription() const
	{
		return FString::Printf(TEXT("Index: %d"), Index);
	}
};

UCLASS(Blueprintable)
class UNeonGameplayEventBase : public UObject
{
	GENERATED_BODY()
	friend class UNeonGameplayEventComponent;
public:
	UNeonGameplayEventBase();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UWorld* GetWorld() const override;
	virtual bool IsSupportedForNetworking() const override;
	virtual int GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Params, FOutParmRec* OutParams, FFrame* Stack) override;
	virtual void BeginDestroy() override;
	
	UFUNCTION(BlueprintPure)
	bool HasAuthority() const;

	UFUNCTION(BlueprintCallable)
	void MarkDirty() const;

	virtual void TickEvent(float DeltaTime);
	UFUNCTION(BlueprintImplementableEvent)
	void BP_TickEvent(float DeltaTime);

	AActor* GetOwningActor() const;
	FGameplayTag GetEventTag() const { return EventTag; }
	FString GetDebugString() const;
	bool HasRegistered() const { return EventHandle.IsValid(); }

	UFUNCTION(BlueprintCallable)
	FNeonGameplayEventHandle GetEventHandle() const { return EventHandle; }

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnEventAddedOnClient();
	virtual void OnEventAddedOnClient();

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnEventRemovedOnClient();
	virtual void OnEventRemovedOnClient();

protected:
	void SetEventHandle(const FNeonGameplayEventHandle& InHandle)
	{
		EventHandle = InHandle;
	}

public:
	UPROPERTY(BlueprintReadWrite, Replicated)
	FGameplayTag EventTag;

	UPROPERTY(BlueprintReadWrite, Replicated)
	TWeakObjectPtr<const AActor> TriggerActor;

	UPROPERTY(BlueprintReadWrite, Replicated)
	FVector TriggerLocation = FAISystem::InvalidLocation;

	UPROPERTY(BlueprintReadWrite, Replicated)
	TWeakObjectPtr<const AActor> InstigatorActor;

	UPROPERTY(BlueprintReadWrite, Replicated)
	FVector InstigatorLocation = FAISystem::InvalidLocation;

protected:
	UPROPERTY(Replicated)
	FNeonGameplayEventHandle EventHandle;
};
