#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Engine/DataAsset.h"
#include "UObject/ObjectKey.h"
#include "NeonSignificanceTypes.generated.h"

class UNeonSignificanceProfileObjectBase;
class UActorComponent;
DECLARE_LOG_CATEGORY_EXTERN(LogNeonSignificanceProfile, Log, All);

class UNeonSignificanceProviderBase;
class UNeonSignificanceHandlerBase;
class UNeonSignificanceTickProvider;
class UNeonSignificanceEventHandler;
class UNeonSignificanceComponent;

UENUM(Blueprintable)
enum class ENeonGameplayLOD : uint8
{
	High = 0,
	Medium = 1,
	Low = 2,
	Off = 3,
	Max = 4
};

namespace UE::Neon::Significance
{
	static constexpr uint32 BudgetTypeIndex = static_cast<uint32>(ENeonGameplayLOD::Off);
	static constexpr uint32 TimeBudget = 0;
	static constexpr uint32 CountBudget = 1;
}

UENUM(Blueprintable)
enum class ENeonGameplayObjectType : uint8
{
	Player = 0,
	Monster = 1,
	InteractiveActor = 2,
	Max
};

// SignificanceEventProvider监听的事件对象
UENUM()
enum class ENeonSignificanceEventWatchedSource:uint8
{
	None,
	Global,
	PerformanceSubsystem,
	OwnerActor,
	OwnerComponent
};


UENUM()
enum class ENeonSignificanceProfileTarget:uint8
{
	None,
	OwnerActor,
	SubObjectByName,
	SubObjectByClass,
	SubObjectsByClass,
	Custom
};

USTRUCT()
struct FNeonGameplayLODBudgetSettings
{
	GENERATED_BODY()

public:
	//ENeonGameplayLOD::Off字段如果为正，表示为时间预算（单位ms），否则为数量预算。其他字段如果为0，表示预算无限
	UPROPERTY(EditDefaultsOnly)
	float GameplayLODBudget[static_cast<size_t>(ENeonGameplayLOD::Max)] = {2, 1, 0.5, 1};
};

/**
 * 
 */
UCLASS()
class UNeonGameplayLODBudget : public UDataAsset
{
	GENERATED_BODY()

public:
	
	UPROPERTY(EditDefaultsOnly)
	FNeonGameplayLODBudgetSettings GameplayLODBudgetSettings[static_cast<size_t>(ENeonGameplayObjectType::Max)];

	bool InitializeGlobalGameplayTickSettings();
};

USTRUCT()
struct FNeonSignificanceRuntimeContext
{
	GENERATED_BODY()

public:
	FName CurrentProfileName;
	TWeakObjectPtr<UNeonSignificanceComponent> SignificanceComponent = nullptr;

	//原始Provider到副本的映射
	UPROPERTY(Transient)
	TMap<TObjectPtr<UNeonSignificanceProfileObjectBase>, TObjectPtr<UNeonSignificanceProfileObjectBase>> SignificanceHandlers;

	void Reset();
};


UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew)
class UNeonSignificanceProfileObjectBase : public UObject
{
	GENERATED_BODY()

public:
	//UPROPERTY(Transient)
	TWeakObjectPtr<AActor> OwnerActor = nullptr;
	TWeakObjectPtr<UNeonSignificanceComponent> OwnerComponent = nullptr;
	TArray<TWeakObjectPtr<UActorComponent>> TargetComponents;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditDefaultsOnly, Category=Profile)
	FName ProfileName;
#endif

	//针对哪个对象应用Significance
	UPROPERTY(EditDefaultsOnly, Category=Profile)
	ENeonSignificanceProfileTarget ProfileTarget;

	UPROPERTY(EditDefaultsOnly, Category=Profile)
	FName ProfileTargetName;

	UPROPERTY(EditDefaultsOnly, Category=Profile)
	TSubclassOf<UActorComponent> ProfileTargetSubObjectClass;

	UPROPERTY(EditDefaultsOnly, Category=Profile)
	bool bApplyProfileOnInitialization = true;

	UPROPERTY(EditDefaultsOnly, Category=Profile)
	bool bRevertProfileOnDeInitialization = true;
	
	UPROPERTY(Transient, VisibleAnywhere, Category=Profile)
	bool bApplied = false;

	virtual bool Initialize(UNeonSignificanceComponent* SignificanceComponent);
	virtual void DeInitialize(UNeonSignificanceComponent* SignificanceComponent);
	virtual void ApplyProfile() { bApplied = true; }
	virtual void RevertProfile() { bApplied = false; }
};

UENUM(BlueprintType)
enum class ENeonSignificanceLevel : uint8
{
	// The smallest optimization, The biggest performance hit, The best look
	Highest,
	High,
	Medium,
	Low,
	// The biggest optimization, The smallest performance hit, The worst look
	Lowest
};

UENUM()
enum class ENeonSignificanceType : uint8
{
	None,
	Player,
	NPC,
	Monster,
	Particle,
	Sound,
	WorldActor,
	Max
};

USTRUCT(BlueprintType)
struct FNeonSignificanceData
{
	GENERATED_BODY()

	FNeonSignificanceData()
	{
		
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<UObject> Instigator = nullptr;

	TWeakObjectPtr<UObject> TargetObject = nullptr;
};

#pragma region [DMP]
//DMPs = DecisionModeParameters

UENUM()
enum class ENeonPostSignificanceType : uint8
{
	None,
	// The object has no post work to be done
	Concurrent,
	// The object's post work can be done safely in parallel
	Sequential // The object's post work must be done sequentially	
};

UENUM()
enum class ENeonSignificanceDecisionMode : uint8
{
	Render,
	//Use Only Rendering Information From Viewport	
	Distance,
	//Use Only Distance From Viewport	
	Angle,
	//Use Angle between Viewport and optimized Object
	DistanceAndRender,
	//Use Distance And Render Information From Viewport	
	DistanceAndRenderIgnoreScreenSize,
	//Use Distance And Render Information From Viewport, Ignore ScreenSize
};

USTRUCT(Blueprintable)
struct FNeonSignificanceRenderDMPs
{
	GENERATED_BODY()

public:
	FNeonSignificanceRenderDMPs()
	{
	}

	FNeonSignificanceRenderDMPs(ENeonSignificanceLevel InSignificanceLevelWhenRendered, ENeonSignificanceLevel InSignificanceLevelWhenNotRendered) :
		SignificanceLevelWhenRendered(InSignificanceLevelWhenRendered), SignificanceLevelWhenNotRendered(InSignificanceLevelWhenNotRendered)
	{
	}

	/** Significance value that will be applied when the actor is rendered */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevelWhenRendered = ENeonSignificanceLevel::Highest;

	/** Significance value that will be applied when the actor is not rendered */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevelWhenNotRendered = ENeonSignificanceLevel::Lowest;
};

USTRUCT(Blueprintable)
struct FNeonSignificanceDistanceDMPs
{
	GENERATED_BODY()

public:
	FNeonSignificanceDistanceDMPs()
	{
	}

	FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel InSignificanceLevel, float InDistanceToViewport) :
		SignificanceLevel(InSignificanceLevel), Distance(InDistanceToViewport)
	{
	}

	/** Significance level for a given Distance */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	/** Distance between Viewport and component's owner. Distances of different Significance levels create distance ranges used for the actor significance calculations */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float Distance = 0.f;
};

USTRUCT(Blueprintable)
struct FNeonSignificanceScreenSizeDMPs
{
	GENERATED_BODY()

public:
	FNeonSignificanceScreenSizeDMPs()
	{
	}

	FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel InSignificanceLevel, float InScreenSize) :
		SignificanceLevel(InSignificanceLevel), ScreenSize(InScreenSize)
	{
	}

	/** Significance level for a given Distance */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	/** Distance between Viewport and component's owner. Distances of different Significance levels create distance ranges used for the actor significance calculations */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float ScreenSize = 0.f;
};

USTRUCT(Blueprintable)
struct FNeonSignificanceAngleDMPs
{
	GENERATED_BODY()

public:
	FNeonSignificanceAngleDMPs()
	{
	}

	FNeonSignificanceAngleDMPs(ENeonSignificanceLevel InSignificanceLevel, float InAngleToViewport) :
		SignificanceLevel(InSignificanceLevel), AngleToViewport(InAngleToViewport)
	{
	}

	/** Significance level for a given Angle */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	/** Angle between Viewport and component's owner. Angles of different Significance levels create angle ranges used for the actor significance calculations */
	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (ClampMin = 0.0f, ClampMax = 180.0f))
	float AngleToViewport{0.0f};
};

USTRUCT(Blueprintable)
struct FNeonWeightedSignificanceDistanceAndRenderDMPs
{
	GENERATED_BODY()

public:
	FNeonWeightedSignificanceDistanceAndRenderDMPs()
	{
	}

	FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel InSignificanceLevelWhenRendered, ENeonSignificanceLevel InSignificanceLevelWhenNotRendered, float InDistanceToViewport, float InBlendWeight) :
		SignificanceLevelWhenRendered(InSignificanceLevelWhenRendered), SignificanceLevelWhenNotRendered(InSignificanceLevelWhenNotRendered), DistanceToViewport(InDistanceToViewport), BlendWeight(InBlendWeight)
	{
	}

	/** Significance value that will be applied when the actor is rendered */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevelWhenRendered = ENeonSignificanceLevel::Highest;

	/** Significance value that will be applied when the actor is not rendered */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevelWhenNotRendered = ENeonSignificanceLevel::Lowest;

	/** Distance between Viewport and component's owner. Distances of different Significance levels create distance ranges used for the actor significance calculations */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float DistanceToViewport = 0.0f;

	/** Blend weight 0.0 means that only Distance will be taken into consideration, 1.0 means that only Angle will be taken into consideration, 0.5 means equal importance between Distance and Angle */
	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (ClampMin = 0.0f, ClampMax = 1.0f))
	float BlendWeight = 0.5f;
};

USTRUCT(Blueprintable)
struct FNeonSignificanceOptimizedActorParameters
{
	GENERATED_BODY()

public:
	FNeonSignificanceOptimizedActorParameters()
	{
	}

	FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel InSignificanceLevel, float InTickInterval) : SignificanceLevel(InSignificanceLevel), TickInterval(InTickInterval)
	{
	}

	/** Enum value of given significance level */
	UPROPERTY(VisibleDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	/** Tick Intervals applied to optimized component's owner based on its the current Significance Level */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float TickInterval = 0.0f;
};

USTRUCT(Blueprintable)
struct FNeonSignificanceLevelOptimizedParameters
{
	GENERATED_BODY()

public:
	FNeonSignificanceLevelOptimizedParameters()
	{
	}

	FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel InSignificanceLevel, TArray<float> InParams) : SignificanceLevel(InSignificanceLevel), Params(InParams)
	{
	}

	/** Enum value of given significance level */
	UPROPERTY(VisibleDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	TArray<float> Params = {};
};
#pragma endregion 