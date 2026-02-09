#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameplayTagContainer.h"
#include "Player/NeonPlayerRespawnComponent.h"

#include "NeonRespawnPipeline.generated.h"

class AActor;
class ALyraGameMode;
class UWorld;

USTRUCT(BlueprintType)
struct FNeonRespawnPipelineContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ALyraGameMode> GameMode = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UWorld> World = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNeonPlayerRespawnComponent> PlayerRespawnComponent = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FVector OriginPoint = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AActor> StartSpot = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FNeonRespawnLocationParams Params;

	UPROPERTY(BlueprintReadOnly)
	float CapsuleHalfHeight = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float CapsuleRadius = 0.f;
};

UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class NEONGAME_API UNeonRespawnTypeCondition : public UObject
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent)
	bool IsMatch(const FNeonRespawnPipelineContext& Context) const;
	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const { return false; }
};

UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class NEONGAME_API UNeonRespawnPointFinder : public UObject
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent)
	void GetCandidates(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const;
	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const {}
};

UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class NEONGAME_API UNeonRespawnPointValidator : public UObject
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent)
	bool IsValidCandidate(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const;
	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const { return true; }
};

// ==================== Default Type Conditions ====================

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_OriginInBossArea : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_OriginInRestartSpawnVolume : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_StartSpotIsTeammate : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_StartSpotIsCommandCenter : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

/** StartSpot 必须是 Character，并且拥有 AbilitySystemComponent，同时持有任意一个指定 Tag。 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_StartSpotCharacterHasASCWithAnyTags : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	/** 要求 StartSpot(ASC) 至少拥有其中任意一个 Tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTagContainer MatchAnyTags;

	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_DeathReason : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<EDeathReason> AllowedReasons;

	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnTypeCondition_OriginInBox : public UNeonRespawnTypeCondition
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector BoxCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0"))
	FVector BoxExtent = FVector(1000.f, 1000.f, 500.f);

	virtual bool IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const override;
};

// ==================== Default Point Finders ====================

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_BossAreaRandomPoint : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxPointsToGenerate = 1;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_RestartSpawnVolumePoint : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_RuntimeBoundaryLocation : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bIgnoreIfNearlyZero = true;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_RandomGroundNearPoint : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0"))
	float SearchRadius = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
	int32 SearchAttempts = 8;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_DirectionalStepSearch : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Camera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bShuffleCandidates = true;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_RandomGroundInBox : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector BoxCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0"))
	FVector BoxExtent = FVector(1000.f, 1000.f, 500.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
	int32 Attempts = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Camera;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

// ==================== Robust / Fallback Point Finders ====================

/**
 * 优先走导航：在给定半径内，随机采样“可到达”的导航点；
 * 再用垂直射线把导航点贴到真实地表（用于获取更可信的法线/地面点）。
 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_NavReachableRandomInRadius : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	/** 搜索半径（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float SearchRadius = 300.f;

	/** 采样次数（越大越稳但更耗） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 Attempts = 12;

	/** 最多输出多少个候选点 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 MaxCandidates = 6;

	/** 是否先把 Origin 投影到导航上（Origin 在空中/地下时更稳） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bProjectOriginToNav = true;

	/** 导航投影使用的 Extent（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector NavProjectExtent = FVector(300.f, 300.f, 300.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Camera;

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

/**
 * 不依赖导航：仅在 Origin 的 X/Y 做一次“超长垂直射线”找地面。
 * 适用于 Origin 在空中、地下、或流式加载刚完成但导航还没准备好的情况。
 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_VerticalGroundAtOriginXY : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float TraceUp = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float TraceDown = 20000.f;

	/**
	 * 优先选择低于（或接近）Origin.Z 的命中。
	 * 解决“Origin 在建筑内部但上方有屋顶”时，第一下命中屋顶导致复活到屋顶的问题。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bPreferInTolerance = true;

	/** bPreferBelowOrigin 时允许略高于 Origin 的容差（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector2D PreferZTolerance = FVector2D(50.f, -200.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	TArray<TEnumAsByte<EObjectTypeQuery> > TraceObjectTypes = { EObjectTypeQuery::ObjectTypeQuery1 };

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

/**
 * 不依赖导航：以 Origin 为中心做“均匀采样/螺旋采样”，每个点做超长垂直射线贴地。
 * 相比单点射线，这个更适合“Origin 对应的地面不可靠（悬崖边/水面/阻挡）”的场景。
 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_SpiralGroundSearchAroundOrigin : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float SearchRadius = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 Attempts = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 MaxCandidates = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float TraceUp = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float TraceDown = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bPreferInTolerance = true;

	/** bPreferBelowOrigin 时允许略高于 Origin 的容差（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector2D PreferZTolerance = FVector2D(50.f, -200.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	TArray<TEnumAsByte<EObjectTypeQuery> > TraceObjectTypes = { EObjectTypeQuery::ObjectTypeQuery1 };

	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointFinder_UseOriginPoint : public UNeonRespawnPointFinder
{
	GENERATED_BODY()
public:
	virtual void GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const override;
};

// ==================== Default Validators ====================

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_NonZero : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float NearlyZeroTolerance = KINDA_SMALL_NUMBER;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_CapsuleSpaceAvailable : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bUseParamsCapsuleZOffset = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float CapsuleZOffsetOverride = 10.f;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_GroundSlope : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MinNormalZ = 0.2f;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_EnemyProximity : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bRespectParamsSwitch = true;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

/**
 * 隔墙/遮挡验证：避免候选点在参考点（StartSpot 或 Origin）“隔一堵墙”的另一侧。
 * 典型用法：队友/指挥中枢附近复活，防止选到隔墙点。
 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_LineOfSightToReference : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	/** 有 StartSpot 时优先用 StartSpot 作为参考点（队友/指挥中枢等） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bUseStartSpotIfValid = true;

	/** 限制检测距离（太远时不做隔墙判断，交给其它验证器/逻辑决定） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bLimitDistance = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	float MaxCheckDistance = 4000.f;

	/**
	 * 当参考点是 OriginPoint 时，可把参考点 Z 对齐到候选点的探测高度，
	 * 避免 Origin 在空中/地下导致射线穿地或命中无意义。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bFlattenOriginZToCandidateProbe = true;

	/** 从角色胶囊的不同高度打多条射线，降低半墙/矮墙误判。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<float> TraceHeightRatios = { 0.5f, 1.0f };

	/** 探测射线使用的碰撞通道，默认 Visibility（墙体通常会阻挡）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};


UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_EnclosedSpace : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bRespectParamsSwitch = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_VerticalLineTrace : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bRespectParamsSwitch = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};

/**
 * 射线验证：以 Candidate.Location 为基准做偏移，形成 TraceStart/TraceEnd；
 * 用 LineTraceSingleForObjects 进行检测，并支持可配置 DrawDebug。
 * 
 * 默认策略：若命中 Actor 且该 Actor 是 ActorClass，则判定无效。
 */
UCLASS(BlueprintType, EditInlineNew)
class NEONGAME_API UNeonRespawnPointValidator_LineTraceForbiddenClass : public UNeonRespawnPointValidator
{
	GENERATED_BODY()
public:
	/** TraceStart = Candidate.Location + TraceStartOffset */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	FVector TraceStartOffset = FVector::ZeroVector;

	/** TraceEnd = Candidate.Location + TraceEndOffset */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	FVector TraceEndOffset = FVector(0.f, 0.f, 5000.f);

	/** 参与检测的 ObjectTypes（对应 LineTraceSingleForObjects） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	TArray<TEnumAsByte<EObjectTypeQuery>> TraceObjectTypes = { EObjectTypeQuery::ObjectTypeQuery1 };

	/** 若命中 Actor 且该 Actor 不是此类，则判定无效；为空则表示“命中任何 Actor 都无效”。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trace")
	TSubclassOf<AActor> ForbiddenClass;

	/** DrawDebug 配置 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	TEnumAsByte<EDrawDebugTrace::Type> DrawDebugType = EDrawDebugTrace::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0"))
	float DrawTime = 10.f;

	virtual bool IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const override;
};