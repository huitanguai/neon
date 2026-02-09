#pragma once

#include "IndexedHandle.h"
#include "Templates/SubclassOf.h"
#include "Base/NeonGameTypes.h"
#include "CoreMinimal.h"
#include "AITypes.h"
#include "NeonActorPoolTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNeonActorPool, Log, All);

UENUM()
enum ENeonActorPoolElementStatus : uint8
{
	Free,		//Ready for pick
	Busy,		//Already picked and working
	Pending		//pending for some ticks to be free
};

USTRUCT()
struct FNeonActorPoolPendingPickInfo
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<AActor> PendingPickActor = nullptr;
	
	UPROPERTY()
	int32 RemainingTick = 0;

	bool operator==(const FNeonActorPoolPendingPickInfo& OtherInfo) const { return PendingPickActor == OtherInfo.PendingPickActor; }
};

USTRUCT()
struct FNeonActorPoolBusyInfo
{
	GENERATED_BODY()

	FNeonActorPoolBusyInfo() = default;
	FNeonActorPoolBusyInfo(AActor* InActor, int32 InBusyIndex) : Actor(InActor), BusyIndex(InBusyIndex) {}

	UPROPERTY(Transient)
	TObjectPtr<AActor> Actor = nullptr;

	UPROPERTY(Transient)
	int32 BusyIndex = INDEX_NONE;
};

USTRUCT()
struct FNeonActorPoolPreAllocationInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category=NeonActorPreAllocationInfo )
	TArray<TSoftClassPtr<AActor>> Classes;
	
	UPROPERTY(EditDefaultsOnly, Category=NeonActorPreAllocationInfo )
	int32 ExpectNum = -1;
	
	UPROPERTY(EditDefaultsOnly, Category=NeonActorPreAllocationInfo )
	TMap<FName, int32> LimitInSpecificLevels;

	UPROPERTY(EditDefaultsOnly, Category=NeonActorPreAllocationInfo )
	TMap<EGameDifficultyLevel, int32> LimitDifficultyLevel;
};

USTRUCT()
struct FNeonActorPoolPendingPreAllocationInfo
{
	GENERATED_BODY()
	FNeonActorPoolPendingPreAllocationInfo(){}
	FNeonActorPoolPendingPreAllocationInfo(int32 InNumLimit, UClass* InPoolClass):
	PoolClass(InPoolClass), NumLimit(InNumLimit)
	{
	}
	
	UPROPERTY()
	TObjectPtr<UClass> PoolClass = nullptr;
	
	int32 NumLimit = 0;
};

USTRUCT()
struct FNeonPreAllocClassInfo
{
	GENERATED_BODY()

	FNeonPreAllocClassInfo() = default;
	FNeonPreAllocClassInfo(UClass* InPoolClass, int32 InNum) : PoolClass(InPoolClass), AllocNum(InNum) {}
	
	UPROPERTY()
	TObjectPtr<UClass> PoolClass = nullptr;

	int32 AllocNum = 0;
};

USTRUCT()
struct FNeonActorPoolingReplicatedInfo
{
	GENERATED_BODY()

	// UPROPERTY()
	// FTransform SpawnTransform;

	UPROPERTY()
	FVector SpawnLocation = FAISystem::InvalidLocation;

	UPROPERTY()
	FRotator SpawnRotation = FAISystem::InvalidRotation;

	UPROPERTY()
	TEnumAsByte<ENeonActorPoolElementStatus> Status = ENeonActorPoolElementStatus::Free;

	UPROPERTY()
	uint32 Version = 0;
};

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonPoolingAffectProperty : uint8
{
	None = 0,
	Visibility = 1 << 0,
	Collision = 1 << 1,
	Tick = 1 << 2,
	Physics = 1 << 3,
	All = Visibility | Collision | Tick | Physics
};
ENUM_CLASS_FLAGS(ENeonPoolingAffectProperty);