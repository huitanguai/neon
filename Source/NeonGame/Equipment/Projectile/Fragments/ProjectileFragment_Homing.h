// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "Equipment/Projectile/NeonProjectileMovementComponent.h"
#include "ProjectileFragment_Homing.generated.h"

class ANeonCharacterBase;
// Homing机制
UENUM()
enum class ETargetMode : uint8
{
	// No Homing
	None, 
	ActorRootComp,
	ActorMeshSocket,
	StaticLocation,
};

UENUM()
enum class EAccelPolicyType : uint8
{
	None, // Fixed Accel Magnitude
	Increment,
	CurveByDistance,
	CurveByTime
};

UENUM(BlueprintType)
enum class EStageExitConditionType : uint8
{
	// 不自动退出
	None         UMETA(DisplayName="None"),              
	// 持续时间
	ByTime       UMETA(DisplayName="Time Elapsed"),
	// 平面距离
	ByXYDistance UMETA(DisplayName="XY Distance"),       
	ByZDiff      UMETA(DisplayName="Z Height Difference"),
	// 3D 距离
	ByDistance      UMETA(DisplayName="3D Difference")

	// ByHitTarget,
	// BySpeedBelowThreshold ...
};

// TODO：and or not
USTRUCT(BlueprintType)
struct FStageExitCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EStageExitConditionType Type = EStageExitConditionType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Threshold = 0.f;  // 时间/距离
};

// === 加速度策略 ===
USTRUCT(BlueprintType)
struct FAccelPolicy
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Accel")
	EAccelPolicyType AccelType = EAccelPolicyType::None;

	// 初始追踪强度的保底时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing")
	float InitialStrengthDuration = 1.5f;

	// 如果有Target时的初始跟踪强度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Accel")
	float InitialHomingMagnitude = 500.f;

	// Increment 模式参数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Accel", meta = (EditCondition="AccelType == EAccelPolicyType::Increment", EditConditionHides))
	float AccelIncrement = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Accel", meta = (EditCondition="AccelType != EAccelPolicyType::None", EditConditionHides))
	float AccelUpdateInterval = 1.f;

	// 曲线模式参数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Accel", meta = (EditCondition="AccelType == EAccelPolicyType::CurveByDistance || AccelType == EAccelPolicyType::CurveByTime", EditConditionHides))
	TObjectPtr<UCurveFloat> AccelCurve = nullptr;
};

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENoiseAbsFlags : uint8
{
	None    = 0 UMETA(Hidden),
	X		= 1 << 0,
	Y		= 1 << 1,
	Z		= 1 << 2
};
ENUM_CLASS_FLAGS(ENoiseAbsFlags);

// 不同阶段导航配置
USTRUCT(BlueprintType)
struct FGuidanceStageConfig
{
	GENERATED_BODY()
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	FName Name;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	ETargetMode TargetMode = ETargetMode::None;

	// 这个参数是可以覆盖Projectile Launch params的参数 TODO
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="TargetMode == ETargetMode::ActorMeshSocket", EditConditionHides))
	FName SocketName;

	// TODO 当前锁定位置的偏差
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="TargetMode != ETargetMode::None", EditConditionHides))
	FVector Offset = FVector::ZeroVector;

	// 噪声倍率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="TargetMode != ETargetMode::None", EditConditionHides))
	float NoiseScale = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float GravityScaleOverride = 1.f;

	// 退出当前阶段的条件，目前是或的关系 TODO：and or not
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TArray<FStageExitCondition> ExitConditions;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FAccelPolicy AccelPolicy;

	// 三个方向的噪声的强度， 0-1
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector DownNoiseScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Noise", meta=(Bitmask, BitmaskEnum="/Script/NeonGame.ENoiseAbsFlags"))
	int32 NoiseAbsFlags = 0;
};

struct FProjectileHomingData
{
	FTimerHandle HomingTimerHandle; // Increment 定时器
	TObjectPtr<ANeonCharacterBase> Character = nullptr;
	double LaunchTime = 0.0f;
	double StageStartTime = 0.f;
	FVector NoiseSeed;

	// === 新增阶段状态 ===
	int32 CurrentStageIndex = 0;
	float OriginalGravityScale = 1.f;

	// 汇总到一个运行时包，减少散落字段
	FProjectileHomingRuntime Runtime;
};

/**
 * 可以重构成两个fragment
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Homing : public UProjectileFragment
{
	GENERATED_BODY()
	
public:
	// Initialize NoiseSeed
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	
	virtual void OnProjectileTick(ANeonProjectileBase* Projectile, float DeltaTime) const override;
	
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	FORCEINLINE bool IsUsingNoise() const { return bUseNoise; }

	
protected:
	// TODO 需要在导弹销毁的时候调用！
	void ClearHomingData(TWeakObjectPtr<ANeonProjectileBase> Projectile) const;

	// 使用GUID生成相同随机的Seed
	const FVector GenerateNoiseFromSeed(int32 Seed) const;

	// 根据ExitConditions判断是否可以离开当前Stage
	bool CheckStageExit(ANeonProjectileBase* Projectile, const FGuidanceStageConfig& Stage,
	                    const FProjectileHomingData& Data) const;

	// 进入下一个Stage，如果当前Stage是最后一个，将会做停止操作
	void EnterNextStage(ANeonProjectileBase* Projectile, FProjectileHomingData& Data) const;

	// 一次性的 TargetComp/HomingLocation 设置
	void UpdateCurrentStage(ANeonProjectileBase* Projectile, const FProjectileHomingData& Data, const FGuidanceStageConfig& Stage) const;

	void ApplyNoise(ANeonProjectileBase* Projectile, const FProjectileHomingData& Data, const FVector&
	                DownNoiseScale, float DeltaTime, float Scale, int32 NoiseAbsFlags) const;

	// Increment 策略定时器回调
	void OnAccelPolicyUpdate(TWeakObjectPtr<ANeonProjectileBase> Projectile, const FGuidanceStageConfig Stage) const;
	
	// 进入阶段时初始化加速度策略
	void SetupAccelPolicy(ANeonProjectileBase* Projectile, const FGuidanceStageConfig& Stage, FProjectileHomingData& Data) const;

protected:
	// 是否在Stage结束之后爆炸？？
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Stage")
	bool bExplodeAfterFinalStage = true;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Stage")
	TArray<FGuidanceStageConfig> Stages;

	// 当目标Invalid时追踪目标最后的位置, 如果目标失效时，是否自动回退到 LastKnownTargetLoc。TODO Stage 参数？
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing", meta = (AllowPrivateAccess = "true"))
	bool bAllowHomingInvalidTarget = false;

	// 是否启用导弹扰动？
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing", meta = (AllowPrivateAccess = "true"))
	bool bUseNoise = true;
	
	// 控制噪音大小，越小导弹的抖动越不激烈，注意当噪音过大超过追踪强度时，会无法追踪
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing", meta = (AllowPrivateAccess = "true", EditCondition = "bUseNoise", EditConditionHides))
	float NoiseAmplitude = 1.f;

	// 控制噪声频率，越大噪声变化频率越大，导弹的抖动频率也会更大
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing", meta = (AllowPrivateAccess = "true", EditCondition = "bUseNoise", EditConditionHides))
	float NoiseFrequency = 0.2f;

	// 控制噪声差别，值越小不同导弹的噪声轨迹会更相似
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Homing", meta = (AllowPrivateAccess = "true", EditCondition = "bUseNoise", EditConditionHides))
	float NoiseRandomness = 10000.f;
};
