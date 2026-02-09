#pragma once

#include "CoreMinimal.h"
#include "CollisionShape.h"
#include "UObject/Object.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Misc/EngineVersionComparison.h"

#include "NeonMeleeTraceCommon.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNeonMeleeTrace, Log, All);

class UWorld;

/// <summary>
/// Trace Setting
/// </summary>
UCLASS(Config = Game, DefaultToInstanced)
class NEONGAME_API UNeonMeleeTraceSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Debug")
	FLinearColor TraceColor = FLinearColor::Green;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Debug")
	FLinearColor TraceHitColor = FLinearColor::Red;
};

/// <summary>
/// Trace Help Function
/// </summary>
namespace NeonMeleeTrace
{
	void DrawDebugTrace(const UObject* WorldContextObject,
		const FCollisionShape& CollisionShape,
		const FTransform& StartTransform,
		const FTransform& EndTransform,
		EDrawDebugTrace::Type DrawDebugType,
		bool bHit,
		const TArray<FHitResult>& HitResults,
		float DrawTime);
	void DrawDebugSphereTraceMulti(const UWorld* World,
		const FVector& Start,
		const FVector& End,
		float Radius,
		EDrawDebugTrace::Type DrawDebugType,
		bool bHit,
		const TArray<FHitResult>& Hits,
		const FLinearColor& TraceColor,
		const FLinearColor& TraceHitColor,
		float DrawTime);
	void DrawDebugSweptSphere(const UWorld* InWorld,
		FVector const& Start,
		FVector const& End,
		float Radius,
		FColor const& Color,
		bool bPersistentLines,
		float LifeTime,
		uint8 DepthPriority = 0);
	void DrawDebugLineTraceMulti(const UWorld* World,
		const FVector& Start,
		const FVector& End,
		EDrawDebugTrace::Type DrawDebugType,
		bool bHit,
		const TArray<FHitResult>& HitResults,
		const FLinearColor& TraceColor,
		const FLinearColor& TraceHitColor,
		float DrawTime);
	void DrawDebugCapsuleTraceMulti(const UWorld* World,
		const FVector& Start,
		const FVector& End,
		const FQuat& Orientation,
		float Radius,
		float HalfHeight,
		EDrawDebugTrace::Type DrawDebugType,
		bool bHit,
		const TArray<FHitResult>& HitResults,
		const FLinearColor& TraceColor,
		const FLinearColor& TraceHitColor,
		float DrawTime);
	void DrawDebugBoxTraceMulti(const UWorld* World,
		const FVector& Start,
		const FVector& End,
		const FVector& HalfSize,
		const FRotator& Orientation,
		EDrawDebugTrace::Type DrawDebugType,
		bool bHit,
		const TArray<FHitResult>& HitResults,
		const FLinearColor& TraceColor,
		const FLinearColor& TraceHitColor,
		float DrawTime);
}

/// <summary>
/// Trace Shape Define
/// </summary>
UCLASS(Abstract, BlueprintType, EditInlineNew, DefaultToInstanced)
class NEONGAME_API UNeonMeleeTraceShape : public UObject
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const;
	virtual FQuat GetRotationOffset() const;
};

UCLASS()
class NEONGAME_API UNeonMeleeTraceShape_Line : public UNeonMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UNeonMeleeTraceShape_Line* MakeLineShape();
};

UCLASS()
class NEONGAME_API UNeonMeleeTraceShape_Sphere : public UNeonMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UNeonMeleeTraceShape_Sphere* MakeSphereShape(float Radius);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float Radius = 1.0f;
};

UCLASS()
class NEONGAME_API UNeonMeleeTraceShape_Capsule : public UNeonMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;
	virtual FQuat GetRotationOffset() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UNeonMeleeTraceShape_Capsule* MakeCapsuleShape(float Radius, float HalfHeight, const FRotator& RotationOffset);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float Radius = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float HalfHeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FRotator RotationOffset;
};

UCLASS()
class NEONGAME_API UNeonMeleeTraceShape_Box : public UNeonMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;
	virtual FQuat GetRotationOffset() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UNeonMeleeTraceShape_Box* MakeBoxShape(const FVector& Extent, const FRotator& RotationOffset);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FVector Extent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FRotator RotationOffset;
};

UENUM(BlueprintType)
enum class ENeonMeleeTraceType : uint8
{
	// 默认检测方式
	Default,
	// 使用物理胶囊体信息检测
	PhysicsBody,
};


/// <summary>
/// Trace Info
/// </summary>
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonMeleeTraceInfo
{
	GENERATED_BODY()

	// 检测类型
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	ENeonMeleeTraceType TraceType = ENeonMeleeTraceType::Default;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::Default", EditConditionHides),  Category = "General")
	FName StartBoneOrSocketName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::Default", EditConditionHides), Category = "General")
	FName EndBoneOrSocketName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::Default", EditConditionHides), Instanced, Category = "General")
	TObjectPtr<UNeonMeleeTraceShape> TraceShape;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::Default", EditConditionHides), Category = "General")
	int32 TraceDensity = 5;
	
	// 用于射线检测物理胶囊体骨骼名字
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::PhysicsBody", EditConditionHides), Category = "General")
	TArray<FName> PhysicsBodyBoneNames;
	// 物理胶囊体检测密度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (EditCondition = "TraceType == ENeonMeleeTraceType::PhysicsBody", EditConditionHides), Category = "General")
	int32 PhysicsBodyTraceDensity = 1;
	// 检测频率，如果为0则使用检测频率为每帧检测
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	float TraceTimeInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	FGameplayTag GameplayTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo", DisplayName = "是否启用自定义冲击力方向")
	bool bUseCustomHitDirection = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo", meta = (EditCondition = "bUseCustomHitDirection", EditConditionHides), DisplayName = "以怪物的正前方为参考方向  0-360作为冲击力方向")
	float CustomHitDirection = .0f;
};

class AActor;
class UMeshComponent;

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonMeleeTraceInstanceHandle
{
	GENERATED_BODY()

	FNeonMeleeTraceInstanceHandle() = default;
	FNeonMeleeTraceInstanceHandle(uint32 InTraceHash) : TraceHash(InTraceHash) {};

	UPROPERTY()
	uint32 TraceHash = TNumericLimits<uint32>::Max();

	bool operator==(const FNeonMeleeTraceInstanceHandle& Other) const { return TraceHash == Other.TraceHash; }
};

USTRUCT()
struct NEONGAME_API FNeonPhysicsBodyState
{
	GENERATED_BODY()

	float Radius = 0.f;
	float HalfHeight = 0.f;
	FTransform Transform = FTransform::Identity;
};


USTRUCT()
struct NEONGAME_API FNeonActiveMeleeTraceInfo
{
	GENERATED_BODY()

	FNeonMeleeTraceInstanceHandle TraceHandle;
	int32 TraceDensity = 1;
	FQuat RotationOffset;
	FCollisionShape TraceCollisionShape;
	TWeakObjectPtr<UMeshComponent> SourceMeshComponent;
	TSet<TWeakObjectPtr<AActor>> HitActors;
	TArray<FVector> PreviousFrameSampleLocations;
	FName StartBoneOrSocketName;
	FName EndBoneOrSocketName;
	FGameplayTag GameplayTag;
	float TraceTimeCount = 0.f;
	float TraceTimeInterval = 0.1f;

	// 检测类型
	ENeonMeleeTraceType TraceType = ENeonMeleeTraceType::Default;
	// 物理胶囊体骨骼名字
	TArray<FName> PhysicsBodyBoneNames;
	// 物理胶囊体检测上一帧数据
	TMap<FName, TArray<FNeonPhysicsBodyState>> PreviousFramePhysicsBodyStates;
};