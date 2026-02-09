// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "GameplayTagsModule.h"
#include "HierarchicalHashGrid2D.h"
#include "MassEntityHandle.h"
#include "AI/Character/NeonAICharacter.h"
#include "Components/CapsuleComponent.h"
#include "NeonAISpawnDefines.generated.h"


UENUM(BlueprintType)
enum class ESelectGroupType : uint8
{
	//随机
	Random = 0				UMETA(DisplayName = "Random"),
	//顺序
	Order = 1				UMETA(DisplayName = "Order"),
	//循环
	Loop = 2				UMETA(DisplayName = "Loop"),
};

struct FDataRegistryType;

// TODO: 待清理无效代码
USTRUCT(BlueprintType)
struct FNeonAISpawnGameplayTagTableRow : public FTableRowBase
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FGameplayTag SpawnTag;
	// AI Pawn
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<APawn> PawnClass;
	// AI Controller
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AAIController> ControllClass;
	// AI BehaviorTree
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UBehaviorTree> BehaviorTree;
};

UENUM(BlueprintType)
enum class ENeonAISpawnPerformanceModifyFlag : uint8
{
	Enable,
	EnableButNotStop,
	Disable,
	Max
};

// AI生成的运行时参数
USTRUCT(BlueprintType)
struct FNeonAISpawnRuntimeParameters
{
	GENERATED_BODY()

	// 生成位置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FTransform SpawnTransform;

	// 生成类型，如POI、入侵事件、巡逻队、野怪、任务
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAISpawnType SpawnType;

	// 生成怪物的重载初始行为
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag OverrideBehavior;

	// 运行时动态覆盖子配置（按需设置，随同步数据下发）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> OverrideConfigAssets;

	// 生成怪物的等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 0;

	// 生成怪物的性能标签，是否被优化
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag;

	// 生成时指定分配的AIHandle，用于分配指定的AI
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAIHandle AllocateAIHandle;

	// 生成时是否在生成位置调整Z轴偏移
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bAdjustSpawnLocationZOffset : 1 = true;

	// 是否忽略环境系统对刷怪的影响
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bIgnoreEnvironmentOverride : 1 = false;
	
	// 归属领地ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag TerritoryID;
	
	// AI归属分类状态Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer AffiliationTags;
	
	// 生成时指定分配的MassEntityHandle
	FMassEntityHandle MassEntityHandle;

	FNeonAISpawnRuntimeParameters()
		: SpawnTransform(FTransform::Identity)
		, SpawnType(ENeonAISpawnType::POI)
		, OverrideBehavior(FGameplayTag::EmptyTag)
		, PerformanceModifyFlag(ENeonAISpawnPerformanceModifyFlag::EnableButNotStop)
	{
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("SpawnTransform: %s, SpawnType: %d, OverrideBehavior: %s, PerformanceModifyFlag: %d, AllocateAIHandle: %s, bAdjustSpawnLocationZOffset: %d, bIgnoreEnvironmentOverride: %d"), *SpawnTransform.ToString(), (int32)SpawnType, *OverrideBehavior.ToString(), (int32)PerformanceModifyFlag, *AllocateAIHandle.ToString(), bAdjustSpawnLocationZOffset, bIgnoreEnvironmentOverride);
	}
};

// AI生成参数
USTRUCT(BlueprintType)
struct FNeonAISpawnParameters
{
	GENERATED_BODY()

	// AI标签
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag AIType;

	// 类型ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TypeID = 0;

	// AI蓝图
	UPROPERTY(EditAnywhere)
	TSubclassOf<APawn> PawnClass;

	// AI配置资产，不分配将使用AI蓝图关联的默认资产
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<const UNeonAIConfigAsset> ConfigAsset;

	// 运行时参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAISpawnRuntimeParameters RuntimeParameters;

	// 默认表格中配置的DataAsset
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> TableConfigAssets;
	
	FNeonAISpawnParameters()
		: AIType(FGameplayTag::EmptyTag)
		, ConfigAsset(nullptr)
	{
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("AIType: %s, TypeID: %d, PawnClass: %s, ConfigAsset: %s \nRuntimeParameters: %s"), *AIType.ToString(), TypeID, *GetNameSafe(PawnClass), *GetNameSafe(ConfigAsset), *RuntimeParameters.ToString());
	}
};

USTRUCT(BlueprintType)
struct FNeonAISpawnParametersArray
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAISpawnParameters> ParamArray;
};

// AI生成请求句柄
USTRUCT(BlueprintType)
struct FNeonAISpawnRequestHandle : public FIndexedHandleBase
{
	GENERATED_BODY()

	FNeonAISpawnRequestHandle() = default;

	FNeonAISpawnRequestHandle(const int32 InIndex, const uint32 InSerialNumber) : FIndexedHandleBase(InIndex, InSerialNumber)
	{
		
	}
};

// TODO: 优化下bOptimizeHandleReuse的使用
// AI生成请求句柄管理器
typedef FIndexedHandleManager<FNeonAISpawnRequestHandle, true/*bOptimizeHandleReuse*/> FNeonAISpawnRequestHandleManager;

// AI生成后回调
DECLARE_DYNAMIC_DELEGATE_TwoParams(FNeonAISpawnPostProcessDelegate, const FNeonAISpawnRequestHandle&, SpawnRequestHandle, const FNeonAISpawnResult&, SpawnResult);

// AI生成请求状态
UENUM(BlueprintType)
enum class ENeonAISpawnRequestStatus : uint8
{
	None, // Not in the queue to be spawn
	Pending, // Still in the queue to be spawn
	Processing, // in the process of spawning the actor
	Succeeded, // Successfully spawned the actor
	Failed, // Error while spawning the actor
};

// 生成请求
USTRUCT(BlueprintType)
struct FNeonAISpawnRequest
{
	GENERATED_BODY()

	// 生成请求的Instigator
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<const UObject> Instigator;

	// 生成请求的Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag Tag;

	// 生成请求的参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAISpawnRuntimeParameters SpawnParameters;

	// 生成后回调
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAISpawnPostProcessDelegate PostProcessDelegate;

	// 生成请求的状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAISpawnRequestStatus SpawnStatus = ENeonAISpawnRequestStatus::None;

	// 生成请求的结果
	UPROPERTY(BlueprintReadOnly, Transient)
	TObjectPtr<AActor> SpawnedActor = nullptr;

	// 生成请求的请求时间
	UPROPERTY(BlueprintReadOnly, Transient)
	double RequestedTime = 0.f;
	
	uint32 SerialNumber = 0;

	uint8 bHasPendingLoadAsset : 1 = false;

	void Reset()
	{
		Instigator.Reset();
		Tag = FGameplayTag::EmptyTag;
		SpawnParameters = FNeonAISpawnRuntimeParameters();
		PostProcessDelegate.Unbind();
		SpawnStatus = ENeonAISpawnRequestStatus::None;
		SpawnedActor = nullptr;
		RequestedTime = 0.f;
		SerialNumber = 0;
		bHasPendingLoadAsset = false;
	}

	bool IsFinished() const
	{
		return SpawnStatus == ENeonAISpawnRequestStatus::Failed || SpawnStatus == ENeonAISpawnRequestStatus::Succeeded;
	}
};

UCLASS(BlueprintType)
class UNeonAISpawnFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	template<typename T>
	static void CheckAndFixValue(T& PrevMin, T& Min, T& PrevMax, T& Max);

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static void CheckAndFixIntValue(int32& PrevMin, int32& Min, int32& PrevMax, int32& Max)
	{
		CheckAndFixValue(PrevMin, Min, PrevMax, Max);
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static void CheckAndFixLongIntValue(int64& PrevMin, int64& Min, int64& PrevMax, int64& Max)
	{
		CheckAndFixValue(PrevMin, Min, PrevMax, Max);
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static void CheckAndFixFloatValue(float& PrevMin, float& Min, float& PrevMax, float& Max)
	{
		CheckAndFixValue(PrevMin, Min, PrevMax, Max);
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static void CheckAndFixDoubleValue(double& PrevMin, double& Min, double& PrevMax, double& Max)
	{
		CheckAndFixValue(PrevMin, Min, PrevMax, Max);
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static bool UpdateTickTimeBefore(float DeltaSeconds, /*float TickTimeMax,*/ float& TickTimeNow)
	{
		if (TickTimeNow >= 0)
		{
			TickTimeNow -= DeltaSeconds;
			if (TickTimeNow < 0)
			{
				//TickTimeNow = TickTimeMax;
				return true;
			}
		}
		return false;
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static bool UpdateTickTimeAfter(float DeltaSeconds, /*float TickTimeMax,*/ float& TickTimeNow)
	{
		if (TickTimeNow > 0)
		{
			TickTimeNow -= DeltaSeconds;
			if (TickTimeNow <= 0)
			{
				//TickTimeNow = TickTimeMax;
				return true;
			}
		}
		return false;
	}



	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static void K2_GetAllActorsWithInterfaceAndTag(const UObject* WorldContextObject, TSubclassOf<UInterface> Interface, FName Tag, TArray<AActor*>& OutActors, bool bResetOuts = false, bool bPostLoad = false)
	{
		QUICK_SCOPE_CYCLE_COUNTER(UNeonAISpawnFunctionLibrary_GetAllActorsWithInterface);
		if (bResetOuts)
		{
			OutActors.Reset();
		}

		// We do nothing if no interface provided, rather than giving ALL actors!
		if (!Interface)
		{
			return;
		}

		if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
		{
			for (FActorIterator It = bPostLoad ? FActorIterator(World, EActorIteratorFlags::SkipPendingKill) : FActorIterator(World); It; ++It)
			{
				AActor* Actor = Cast<AActor>(*It);
				if (IsValid(Actor) && Actor->GetClass()->ImplementsInterface(Interface) && Actor->ActorHasTag(Tag))
				{
					OutActors.Add(Actor);
				}
			}
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Spawn|Unity")
	static bool IsValidSpawnRequestHandle(const FNeonAISpawnRequestHandle& Handle)
	{
		return Handle.IsValid();
	}
};

template<typename T>
void UNeonAISpawnFunctionLibrary::CheckAndFixValue(T& PrevMin, T& Min, T& PrevMax, T& Max)
{
	if (PrevMin != Min)
	{
		if (Min > Max)
		{
			Max = Min;
		}
		PrevMin = Min;
	}
	if (PrevMax != Max)
	{
		if (Max < Min)
		{
			Min = Max;
		}
		PrevMax = Max;
	}
}


#ifdef WITH_EDITOR

//typedef TIntegralConstant<true>  TTrueType;
//typedef TIntegralConstant<false> FFalseType;
//
//template<typename T>
//struct TIsFPropertyChangedEvent : FFalseType {};
//
//template<>
//struct TIsFPropertyChangedEvent<FPropertyChangedEvent&> : TTrueType {};

#define DEFINE_MIN_MAX_CHECKER(MinValue, MaxValue) \
decltype(MinValue) _Prev##MinValue; \
decltype(MaxValue) _Prev##MaxValue; \
UFUNCTION(CallInEditor)  \
void CheckFix_##MinValue##MaxValue() \
{ \
	UNeonAISpawnFunctionLibrary::CheckAndFixValue(_Prev##MinValue, MinValue, _Prev##MaxValue, MaxValue); \
};

//#define CHECK_AND_FIX_MIN_MAX(Object, MinValue, MaxValue) \
//UNeonAISpawnFunctionLibrary::CheckAndFixValue(Object##_Prev##MinValue, Object##MinValue, Object##_Prev##MaxValue, Object##MaxValue);

#else
 
#define DEFINE_MIN_MAX_CHECKER(MinValue, MaxValue)
//#define CHECK_NEON_MIN_MAX(MinValue, MaxValue)

#endif //WITH_EDITOR
