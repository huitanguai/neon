#pragma once

#include "NeonActorPoolTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonActorPoolSubsystem.generated.h"

USTRUCT()
struct FNeonActorPool
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> FreePool;

	UPROPERTY(Transient)
	TArray<FNeonActorPoolPendingPickInfo> PendingPool;
	
	UPROPERTY(Transient)
	TArray<FNeonActorPoolBusyInfo> BusyPool;
	
	UPROPERTY(Transient)
	TSubclassOf<AActor> PoolClass;

	int32 AllocatedNum = 0;

	FORCEINLINE void AddToFreePool(AActor* Element);
	FORCEINLINE void RemoveFromFreePool(AActor* Element);
	FORCEINLINE void AddToPendingPool(FNeonActorPoolPendingPickInfo Element);
	FORCEINLINE void RemoveFromPendingPool(FNeonActorPoolPendingPickInfo Element);
	FORCEINLINE void AddToBusyPool(AActor* Element);
	FORCEINLINE void RemoveFromBusyPool(AActor* Element);
};

UCLASS()
class UNeonActorPoolSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual TStatId GetStatId() const override;
	
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void BeginDestroy() override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void OnWorldRealBeginPlay(bool bBeginPlay);
	
public:
	UFUNCTION(BlueprintCallable, Category = "NEON")
	static UNeonActorPoolSubsystem* Get(const UObject* ContextObject);

	UFUNCTION(BlueprintPure, Category=NeonPoolSubsystem )
	AActor* PickActorFromPool(UClass* PoolClass, const FTransform& ActorTransform);
	
	AActor* PickActorFromPool(UClass* PoolClass, const FTransform& ActorTransform, const struct FActorSpawnParameters* SpawnParameters);

	bool ReturnToPool(AActor* Element, bool bForce = false);

	void AsyncPreAllocateClass(int32 NumLimit, UClass* PoolClass);
	bool IsInPreAllocation() const;

	static uint32 GetObjectBusyVersion(const AActor* Element);
	static bool IsNetPoolOperational();

#if !UE_BUILD_SHIPPING
	void PrintPoolInfo();
	void TestPreAllocateObjects(int32 InNumFactor);
	int32 NumFactor = 1;
#endif

protected:
	AActor* InternalPickFromPool(UClass* PoolClass, UObject* Outer = nullptr, FTransform const* UserTransformPtr = nullptr, const FActorSpawnParameters* SpawnParameters = nullptr);

	AActor* InternalAllocateObjInFreePool(UClass* PoolClass, UObject* Outer, FTransform const* UserTransformPtr, const FActorSpawnParameters* SpawnParameters = nullptr, const bool bDeferConstruction = true );
	
	AActor* InternalGenerateObjByClass(UClass* PoolClass, UObject* Outer, FTransform const* UserTransformPtr, const FActorSpawnParameters* SpawnParameters = nullptr, const bool bDeferConstruction = true) const;

	void InternalAddAllocatedObjIntoFreePool(UClass* PoolClass, AActor* Element, bool bDeferConstruction);
	
	void PreAllocateObjects();

	void InternalInitParamForSpawnActor(struct FActorSpawnParameters& Param) const;

	int32 GetPoolClassNum(UClass* PoolClass);

	void TickAsyncPreAllocateClass();
	
protected:
	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, FNeonActorPool> AllPools;
	
	UPROPERTY(EditDefaultsOnly,Category="PreAllocation")
	TArray<FNeonActorPoolPreAllocationInfo> PreAllocationInfos;

	UPROPERTY(Transient)
	TArray<FNeonActorPoolPendingPreAllocationInfo> PendingPreAllocationInfo;

	UPROPERTY(Transient)
	TArray<FNeonPreAllocClassInfo> AsyncPreAllocClasses;

	bool bIsPreAllocating = false;
};
