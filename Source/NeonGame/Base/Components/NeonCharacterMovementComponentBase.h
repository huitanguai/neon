// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectPtr.h"
#include "RootMotion/VMM_Types.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Curves/CurveFloat.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NeonCharacterMovementComponentBase.generated.h"

class UNeonJumpDataAsset;
class UNeonGameplayGlobalGameSetting;
class ANeonCharacterBase;
struct FNeonGameplayAbilityTargetData_ObstacleCrossing;
class UNiagaraSystem;
struct FNeonMovementSpeedModification;

DECLARE_DELEGATE_RetVal_OneParam(float, FMovementAcceptableRadiusSignature,bool);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMovementDirectionSignature, UNeonCharacterMovementComponentBase*, InMovementComp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMovementAbilitySignature, UNeonCharacterMovementComponentBase*, InMovementComp, bool, InTrigger);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDiveLandedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPredictLandingSignature, const FHitResult&, Hit);

UENUM(BlueprintType)
enum ENeonCustomMovementMode : uint8
{
	CMOVE_None = 0 UMETA(DisplayName = "None"),
	CMOVE_Skill = 1 UMETA(DisplayName = "Skill"),
	// 绳索
	CMOVE_Roping = 2 UMETA(DisplayName = "Roping"),
	CMOVE_MAX UMETA(Hidden)
};

struct FNeonMovingSweepSingleCheckResult
{
	bool bBlockingHit = false;
	bool bOffsetStart = false;
};

/**
 * UNeonCharacterMovementComponentBase
 *
 *	The base character movement component class used by this project.
 */
UCLASS(Config = Game)
class NEONGAME_API UNeonCharacterMovementComponentBase : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:

	UNeonCharacterMovementComponentBase(const FObjectInitializer& ObjectInitializer);

	/** Character movement component belongs to */
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<ANeonCharacterBase> CharacterBase;

#pragma region Owner

public:

	//Begin UActorComponent Interface
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void PostLoad() override;
	virtual void InitCollisionParams(FCollisionQueryParams& OutParams, FCollisionResponseParams& OutResponseParam) const override;
	virtual bool IsMovingOnGround() const override;
	//End UActorComponent Interface

	/** Initialize updated component */
	virtual void SetUpdatedComponent(USceneComponent* NewUpdatedComponent) override;

	/** Perform movement on an autonomous client */
	virtual void PerformMovement(float InDeltaTime) override;
	virtual void StartNewPhysics(float deltaTime, int32 Iterations) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void CalcAnimatedMotionVelocity(const float InDeltaSeconds, float Friction, bool bFluid, float BrakingDeceleration);

	virtual void PhysCustom(float deltaTime, int32 Iterations) override;
	/**
	 * React to new transform from network update. Sets bNetworkSmoothingComplete to false to ensure future smoothing updates.
	 * IMPORTANT: It is expected that this function triggers any movement/transform updates to match the network update if desired.
	 */
	virtual void SmoothCorrection(const FVector& OldLocation, const FQuat& OldRotation, const FVector& NewLocation, const FQuat& NewRotation) override;

	/**
	 * Check position error within ServerCheckClientError(). Set bNetworkLargeClientCorrection to true if the correction should be prioritized (delayed less in SendClientAdjustment).
	 */
	virtual bool ServerExceedsAllowablePositionError(float ClientTimeStamp, float DeltaTime, const FVector& Accel, const FVector& ClientWorldLocation,
	                                                 const FVector& RelativeClientLocation, UPrimitiveComponent* ClientMovementBase, FName ClientBaseBoneName,
	                                                 uint8 ClientMovementMode) override;

	virtual float GetMaxSpeed() const override;
	virtual void ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations) override;

	UFUNCTION(BlueprintCallable)
	virtual void FlushServerMoves() override;
	
#pragma endregion

#pragma region AccelerationDeceleration
	
	// Speed Scale Configuration DataAsset
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AccelerationDeceleration|Config")
	TObjectPtr<class UNeonSpeedScaleDataAsset> SpeedScaleConfig;

	// Target speed ratio
	UPROPERTY(Category = "AccelerationDeceleration", EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TargetSpeedRatio = 1.0f;

	UPROPERTY(Category = "AccelerationDeceleration", EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TargetSpeedRatioWithPatrolParty = 1.0f;

	// Target speed ratio
	UPROPERTY(Category = "AccelerationDeceleration", EditDefaultsOnly, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TargetSlopeSpeedRatio = 1.0f;
	
	// Current speed scale value (MontagePlayRate)
	UPROPERTY(BlueprintReadOnly, Category = "AccelerationDeceleration")
	float RateScale = 1.0f;

	// Current stride scale (StrideWarpping Scale)
	UPROPERTY(BlueprintReadOnly, Category = "AccelerationDeceleration")
	float StrideScale = 1.0f;

	// The Outcome of Speed Scale Calculation (StrideScale × RateScale)
	UPROPERTY(BlueprintReadOnly, Category = "AccelerationDeceleration")
	float CachedSpeedScaleRatio = 1.0f;

	//SetSpeedScaleInterface
	UFUNCTION(BlueprintCallable, Category = "AccelerationDeceleration")
	void SetSpeedScale(float TargetRatio);
	// DistributeSpeedScale (By Scaling Stride Scale And Rate Scale)
	void DistributeSpeedScale(float TargetRatio);

	// SetTargetAbsoluteSpeed
	UFUNCTION(BlueprintCallable, Category = "AccelerationDeceleration")
	void SetTargetAbsoluteSpeed(float TargetSpeed);
	
	UFUNCTION(BlueprintCallable, Category = "AccelerationDeceleration")
	float GetCurrentAnimationAverageSpeed() const;
	
	UFUNCTION(BlueprintCallable, Category = "AccelerationDeceleration")
	float GetCurrentAnimationSpeed() const;

#pragma endregion


public:

	FMovementAcceptableRadiusSignature MovementAcceptableRadiusDelegate;

	UFUNCTION(BlueprintPure, Category = "Trajectory")
	virtual float GetAcceptableRadius(bool bIsMaxDist) const;

	/*virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep, FHitResult* OutHit = NULL, ETeleportType Teleport = ETeleportType::None) override;*/
	UFUNCTION(BlueprintPure, Category = "Trajectory")
	bool	IsEnableClientPredictMove() const { return bIsEnableClientPredictMove; }
public:
	UPhysicalMaterial* GetCurrentPhysicsMaterial();

protected:
	void PhysSkill(float deltaTime, int32 Iterations);

#pragma region Network

protected:

	/**
	* Since the engine currently does not support the blending of root bone montages, we need to use this parameter to avoid the server frequently correcting the client's position.
	* It should scale dynamically based on the animation max speed
	* @see ServerExceedsAllowablePositionError
	*/
	UPROPERTY(Category = "Character Movement (Networking)", EditDefaultsOnly, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float NetworkBlendRootMotionClientCorrectionDistance = 200.f;

	//允许客户端的移动预测
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Networking")
	bool		bIsEnableClientPredictMove;


	virtual void SimulateMovement(float DeltaTime);

#pragma endregion


#pragma region Rotation

public:

	FQuat CurAdditiveRotation = FQuat::Identity;

	/** The rotation value of the current character is usually controlled locally, which is more timely and smooth than ActorRotation */
	FQuat CharacterRotation;

	/** Ignores update physicas rotation. Stacked state storage, Use accessor function IgnoreMoveInput() */
	UPROPERTY(Transient)
	uint8 IgnoreUpdatePhysicsCharacterRotation;

	/** Mark a frame to update only one rotation */
	uint64 PhysicsRotationFrame;

	/** Flag perform rotation state */
	TOptional<bool> bCanPerformRotation;

	/** Last simulate root motion rotation @See::PhysicsRotation() */
	TOptional<FQuat> LastRootMotionRotation;

	//Decide the smooth transition of CMC Rotation
	float RotationAlpha = 1.f;

	/** Track if character was in targeted mode last frame */
	bool bWasInTargetedMode = false;

	/** Rotation additive scale. X - Y: 0 - 180, Z - W: 1 - X */
	UPROPERTY(Category = "Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	FVector2D RotationScaleRange;
	
	/**
	 * If true, rotate the Character toward the direction of acceleration, using RotationRate as the rate of rotation change. Overrides UseControllerDesiredRotation.
	 * Normally you will want to make sure that other settings are cleared, such as bUseControllerRotationYaw on the Character.
	 */
	UPROPERTY(Category="Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	uint8 bEnableCustomRotation:1;
	
	/**
	 * If true, rotate the Character toward the direction of acceleration, using RotationRate as the rate of rotation change. Overrides UseControllerDesiredRotation.
	 * Normally you will want to make sure that other settings are cleared, such as bUseControllerRotationYaw on the Character.
	 */
	UPROPERTY(Category="Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	uint8 bDebugRotation:1;
		
	// TODO
	UPROPERTY(Category="Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	bool bCanPerformRotationAsTargeted = true;

	UPROPERTY(Category="Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer BlockedRotationTags;
	
	UPROPERTY(Category="Character Movement (Rotation Settings)", EditAnywhere, BlueprintReadWrite)
	FRuntimeFloatCurve RotationSmoothSpeedCurve;

public:

	/** Returns true if update physics rotation input is ignored. */
	UFUNCTION(BlueprintCallable, Category = "Rotation")
	virtual bool IsUpdateRotationIgnored() const;

	/** This indicates that OnCharacterRotationChanged will update actor rotation, then animation rotation not executed */
	UFUNCTION(BlueprintCallable, Category = "Rotation")
	virtual void SetIgnoreRotationInput(bool bNewLookInput);

	/** Stops ignoring look input by resetting the update physics rotation state. */
	UFUNCTION(BlueprintCallable, Category = "Rotation")
	virtual void ResetIgnoreRotationUpdated();

	/** Decide whether to rotate the character */
	virtual bool CanPerformRotation();

	/** Return desired character rotation */
	virtual void CalculateDesiredRotation(FRotator& OutRotation);

	/** Perform rotation over deltaTime */
	/** Perform movement on an autonomous client */
	virtual void PhysicsRotation(float DeltaTime) override;
	UFUNCTION(BlueprintCallable, Category = Rotation)
	virtual void PhysicsLocallyRotation(float DeltaTime, float InIncrementalAngle = -1.f);

	/** Perform rotation over deltaTime */
	/** Perform movement on an autonomous client */
	virtual void PhysicsDesiredRotation(const float InDeltaSeconds, const FRotator& InDesiredRotation, const float* InIncrementalAngle = nullptr, FQuat* OutRotation = nullptr);

	//转向速度接口
	virtual float GetRotationSmoothSpeed (float InRemaingAngle,float InDeltaSeconds);
	
	/**
	 * Updates Character Rotation
	 * This is used internally during movement updates.
	 * @param	InLocallyControlled				is locally controller
	 * @param	InRotation						additive character rotation
	 */
	virtual void AddCharacterRotation(const FQuat& InAdditiveRotation);

	/**
	 * Updates Character Rotation
	 * This is used internally during movement updates.
	 * @param	InLocallyControlled				is locally controller
	 * @param	InRotation						desired character rotation
	 */
	virtual void OnServerMove_PerformMovement(const FCharacterNetworkMoveData& MoveData) override;

	/**
	 * Updates Character Rotation Changed
	 * This is used internally during movement updates.
	 * @param	InRotation						desired character rotation
	 */
	virtual bool OnSetCharacterRotation(const FQuat& InRotation);

public:

	/** Return the character owner delta updated rotation */
	const FQuat GetCharacterDeltaQuat();

	/** Return the character owner rotation */
	const FQuat& GetCharacterQuat() const { return CharacterRotation; }

	/** Return the character owner rotation */
	UFUNCTION(BlueprintPure, Category = Rotation)
	const FRotator GetCharacterRotation() const { return CharacterRotation.Rotator(); }

#pragma endregion


#pragma region Movement Input

public:

	UFUNCTION(BlueprintPure, Category = Rotation)
	EInputDirection GetCharacterInputDirection() const { return InputDirection; }

	/** Returns whether there is movement input, from the Controller */
	uint8 bHasPlayerInput : 1;

	UPROPERTY(Transient)
	uint8 bRescueDownedInputMode : 1;

	/** Cached current moving montage cardinal direction weight */
	FVector4 DirectionWeight;

	/** The current local rotation of movement, based on the character direct front */
	FRotator MovementRotation;

	/** The last local rotation of movement, based on the character direct front */
	FRotator LastMovementRotation;

	/** The current local rotation of movement, based on the character direct front */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Input)
	FRotator InputRotation;

	/** The last local rotation of movement, based on the character direct front */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Input)
	FRotator LastInputRotation;

	/** Character current movement direction, based on the character direct front */
	EInputDirection InputDirection;

	/** Character last movement direction, based on the character direct front */
	EInputDirection LastInputDirection;

	/** Character current movement direction, based on the character direct front */
	EAngleDirection MovementDirection;

	/** Character last movement direction, based on the character direct front */
	EAngleDirection LastMovementDirection;

	/** Character current movement cardinal direction, based on the character direct front */
	ECardinalDirection MovementCardinalDirection;

	/** Character last movement cardinal direction, based on the character direct front */
	ECardinalDirection LastMovementCardinalDirection;

protected:
	FRotator			CachedInputRotation;
	EInputDirection		CachedInputDirection;
	FRotator			CachedMovementRotation;
	EAngleDirection		CachedMovementDirection;
	ECardinalDirection	CachedMovementCardinalDirection;
	bool				bIsCachedMovementState;
public:

	/** Called movement direction changed */
	FMovementDirectionSignature MovementDirectionDelegate;

	/** Called movement ability changed */
	FMovementAbilitySignature MovementAbilityDelegate;
	
	/** Determine if there is a movement control input */
	UFUNCTION(BlueprintCallable, Category = Input)
	virtual void SetMovementInput(bool InHasMovement);

	UFUNCTION(BlueprintCallable, Category = Input)
	void SetRescueDownedInputMode(bool bEnable);

	UFUNCTION(BlueprintPure, Category = Input)
	bool IsRescueDownedInputMode() const { return bRescueDownedInputMode; }

	/** Revert last movement direction to pervious direction */
	virtual void RevertMovementInput();

	/** Reset last movement direction to current direction */
	virtual void ResetMovementDirection();

	/** Set MovementDirection To None */
	virtual void EmptyMovementDirection();

	/** Response cached movement direction changed */
	UFUNCTION(BlueprintCallable, Category = Input)
	virtual void ResponseMovementDirectionChanged(bool VerifyInput = false);

	/** Response movement input direction changed */
	virtual void ResponseInputDirection(const EInputDirection InInputDirection, const FRotator InInputRotation);

	/** Response movement input ability changed, Jump, Climb, Vault, etc. */
	virtual void ResponseMovementAbilityInput(bool InTrigger);

	/** Cache the root motion translation of the last tag changed event */
	TOptional<FVector> RootMotionTranslation;

	void ApplyAirControl(float InDeltaSeconds, const ANeonCharacterBase* NeonCharacterBase, const FVector& InRawVector);
	virtual void SetRootMotionParams(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams);
	bool ValidateParameters(float InDeltaSeconds);
	void ProcessRootMotionRotation(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams);
	FVector ProcessRootMotionTranslation(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams);
	FVector ProcessNonZeroTranslation(float InDeltaSeconds, const FVector& theMotionTranslation);
	float CalculateAnimatedSpeed(const FVector& RootMotionVelocity, ANeonCharacterBase* NeonCharacterBase);
	FVector ProcessLocalControlledInput(float AnimatedSpeed, ANeonCharacterBase* NeonCharacterBase, const FVector& MotionTranslation);
	FVector ProcessZeroTranslation(float InDeltaSeconds);
	float CalculateAxisValue(float AnimatedSpeed, float MaxSpeed);
	void PerformCharacterMovement(float InDeltaSeconds);
	bool IsListenServerAutonomousProxy() const;

	virtual void ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds) override;

public:
	/** Returns the adjust input rotation of rotation mode */
	UFUNCTION(BlueprintPure, Category = Movement)
	FRotator GetAdjustMovementRotation() const;

	/** Returns whether there is movement input */
	UFUNCTION(BlueprintPure, Category = Movement)
	FORCEINLINE bool HasPlayerInput() const { return bHasPlayerInput; }

	/** Returns whether there is movement input */
	UFUNCTION(BlueprintPure, Category = Movement)
	FORCEINLINE bool HasValidPlayerInput() const { return bHasPlayerInput && !IsMoveInputIgnored(); }

	/** Returns whether there is Z velocity */
	UFUNCTION(BlueprintPure, Category = Movement)
	FORCEINLINE bool IsVerticalMoving() const { return Velocity.Z != 0.f; }

	/** Returns whether there is XY velocity */
	UFUNCTION(BlueprintPure, Category = Movement)
	FORCEINLINE bool IsHorizontalMoving() const { return Velocity.Size2D() > 0.99f; }

	/** Returns the current maximum input speed */
	FORCEINLINE float GetMaxInputSpeed() const { return FMath::Max(GetMaxSpeed() * AnalogInputModifier, GetMinAnalogSpeed()); }

	/** Returns the current movement rotation */
	FORCEINLINE const FRotator& GetMovementRotation() const { return MovementRotation; }

	/** Returns the last movement rotation */
	FORCEINLINE const FRotator& GetLastMovementRotation() const { return LastMovementRotation; }

	/** Returns the current movement direction */
	FORCEINLINE const EAngleDirection& GetMovementDirection() const { return MovementDirection; }

	/** Returns the last movement direction */
	FORCEINLINE const EAngleDirection& GetLastMovementDirection() const { return LastMovementDirection; }

	/** Returns the current movement cardinal direction */
	ECardinalDirection GetAdjustMovementCardinalDirection() const;

	/** Returns the last movement cardinal direction */
	ECardinalDirection GetAdjustLastMovementCardinalDirection() const;

	/** Return desired input angle direction. Example: Start, Pivot */
	FRotator GetDesiredInputDirection() const;

	/** Returns the current movement cardinal direction */
	FORCEINLINE const ECardinalDirection& GetMovementCardinalDirection() const { return MovementCardinalDirection; }

	/** Returns the last movement cardinal direction */
	FORCEINLINE const ECardinalDirection& GetLastMovementCardinalDirection() const { return LastMovementCardinalDirection; }

#pragma endregion


#pragma region Blueprint Function
public:

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StartMovement(EInputDirection InInputDirection);

	// 如果是玩家正常停止输入，建议使用该函数，内部会包含方向有效性判断
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StopMovement();

	// 如果是系统强制停止（如被击晕、被控制、切换状态等），使用该强制立即停止移动，跳过所有条件判断
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void ForceStopMovement();
	
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void LockMovement(bool bLock);
#pragma endregion

#pragma region RMS
protected:
	bool bRMSPriority = false;
public:
	virtual bool HasAnimRootMotion() const override;
	
	UFUNCTION(BlueprintCallable, Category = "RMS")
	bool IsRMSPriority() const;
	
	UFUNCTION(BlueprintCallable, Category = "RMS")
	void SetRMSPriority(bool bNewRMSPriority, bool bClearRM = true);
#pragma endregion RMS

#pragma region Jump
public:
	UFUNCTION()
	void InitializeJumpMontage(UAnimMontage* JumpMontage);
	UFUNCTION()
	void ClearJumpState();
	void PredictLanding();
	virtual void PhysFalling(float deltaTime, int32 Iterations) override;
	void ExitJumping(float deltaTime, int32 Iterations);
	bool UpdateJumpMontage(float deltaTime);
	void UpdateJumpStage();
	bool HandleFallingInputAndObstacle() const;
	void UpdateJumpRotation(float deltaTime);
	void PerformMovementAndLanding(float deltaTime, int32 Iterations);
	virtual void PhysJumping(float deltaTime, int32 Iterations);

	virtual FVector AirControl(float deltaTime);

	float GetFallStartHeight() const
	{
		return FallStartHeight;
	}

	ELandingType DetermineLandingType() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UNeonJumpDataAsset> JumpDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "PredictLanding")
	float PredictionTime = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "PredictLanding")
	bool bDrawPredictLanding = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "PredictLanding")
	bool bDrawPredictFalling = false;
	
	FPredictLandingSignature PredictLandingDelegate;

	void SetJumpStartTargetRotation(const FRotator& NewRotation);

	FString GetJumpInfoString();
	
	// 记录起跳位置
	void RecordJumpStartLocation();

	// 记录起跳位置
	void RecordJumpLandLocation();

	// 计算落地角度差
	void CalculateJumpLandAngleDifference();

	/** 获取跳跃落地运动数据（包含位置、位移、角度等完整信息） */
	FORCEINLINE const FJumpLandingMotionData& GetJumpLandingMotionData() const { return CachedJumpLandingMotionData; }

	/** 获取起跳和落地的角度差 */
	float GetJumpLandAngleDifference();
	
	/** 返回起跳位置 */
	FORCEINLINE FVector GetJumpStartLocation() const { return CachedJumpLandingMotionData.JumpStartLocation; }

	/** 返回落地位置 */
	FORCEINLINE FVector GetJumpLandLocation() const { return CachedJumpLandingMotionData.JumpLandLocation; }
	
private:
	UPROPERTY()
	TObjectPtr<UAnimMontage> CurrentJumpMontage;
	
	bool bHasBroadcastPredictLanding = false;
	
	float CurrentMontageTime;
	FJumpMotionAnalysis CurrentAnalysis;
	static constexpr float SampleRate = 0.016f;
	float FallStartHeight;
	FVector AdditionalAirVelocity = FVector::ZeroVector;
	int32 JumpStartFrame = 0;
	const int32 MinJumpFrames = 3;
	EJumpStage CurrentJumpStage;

	FRotator JumpStartTargetRotation = FRotator::ZeroRotator;
	
	float JumpRotationInterpTime = 0.f;

	float JumpRotationInterpDuration = 0.f;

	/** 跳跃落地运动数据缓存（包含所有位置、位移、角度等数据） */
	FJumpLandingMotionData CachedJumpLandingMotionData;
	
#pragma endregion Jump

#pragma region ObstacleCrossing
public:
	FFindFloorResult CurrentObstacle;
	
	void NeonAdjustInvalidNormal(FVector CheckDir, FHitResult& Hit) const;
	FNeonMovingSweepSingleCheckResult NeonSweepSingleCheck(FName TraceTag, FVector Start, FVector Delta, FHitResult& Hit, ECollisionShape::Type ShapeType = ECollisionShape::Type::Capsule, bool bOffsetStart = true, bool bAdjustInvalidNormal = true, FCollisionShape* CustomCollisionShape = nullptr) const;
	FNeonMovingSweepSingleCheckResult ComputeObstacleDist(const FVector& CapsuleLocation, float SweepDistance, FFindFloorResult& OutFloorResult, ECollisionShape::Type ShapeType, FCollisionShape* CustomCollisionShape = nullptr);
	bool CheckObstacleNormal(const FHitResult& HitResult);
	bool CheckFacingObstacle(const FHitResult& HitResult, bool bUseClimbRotation = true, bool InIsAutoClimb = false, bool bCheckClimbBigJump = false);
	bool CheckAccelFacingObstacle(const FHitResult& Hit, bool bCheckClimbBigJump = false);
	bool CheckObstacleCrossing(float& ObstacleHeight, float& ObstacleHorizontalDistance, FVector& ObstacleHeightStartLocation, FVector& ObstacleHeightEndLocation);
	virtual void PhysObstacleCrossing(float deltaTime, int32 Iterations);

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: ObstacleCrossing")
	bool bObstacleCrossingDebug = false;
#pragma endregion ObstacleCrossing

#pragma region Dive
public:

	UPROPERTY(BlueprintAssignable)
	FOnDiveLandedDelegate OnDiveLanded;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Prone")
	TObjectPtr<UCapsuleComponent> ProneCapsuleCollisionComponent;

	void SetProneCapsuleCollisionComponent(UCapsuleComponent* InProneCapsuleCollisionComponent)
	{
		ProneCapsuleCollisionComponent = InProneCapsuleCollisionComponent;
	}

	FVector LastRootMotionVelocity = FVector::ZeroVector;
	float DiveGravity = -500.f;
	bool bEnableDiveGravity = false;
	FVector Dive2FallInheritVelocity = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive")
	float Dive2FloorDeltaZ = 10.f;

	virtual void PhysDiving(float deltaTime, int32 Iterations);
	virtual void DivingMoveAlongFloor(const FVector& InVelocity, float DeltaSeconds, FStepDownResult* OutStepDownResult = NULL);
	
	FVector GetLastRootMotionVelocity()
	{
		return LastRootMotionVelocity;
	}

	float GetDiveGravity()
	{
		return DiveGravity;
	}

	void SetDiveGravity(float InGravity)
	{
		DiveGravity = InGravity;
	}

	void SetEnableDiveGravity(bool bEnable)
	{
		bEnableDiveGravity = bEnable;
	}
	
	bool IsEnableDiveGravity()
	{
		return bEnableDiveGravity;
	}

	void SetDive2FallInheritVelocity(FVector V)
	{
		Dive2FallInheritVelocity = V;
	}

	FVector GetDive2FallInheritVelocity()
	{
		return Dive2FallInheritVelocity;
	}
#pragma endregion Dive

#pragma region Prone
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prone")
	float ProneHalfHeight = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character Movement: Walking")
	float ExtraCollisionComponentStep = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prone")
	float bDebugProne = false;

	float WallCollisionPenetrate = 0;

	void EnableProneCollisionComponent(bool bEnable);

	virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep, FHitResult* OutHit = nullptr, ETeleportType Teleport = ETeleportType::None) override;
	virtual bool MoveCollisionComponentEx(UShapeComponent* ShapeComponent, const FVector& Delta, FHitResult& BoxOutHit, FHitResult& LineOutHit);
	virtual bool SweepCollisionComponentEx(UShapeComponent* ShapeComponent, FVector TraceStart, FVector TraceEnd, const FVector& Delta, FHitResult& OutHit);
	
#pragma endregion Prone


#pragma region AnimationState
public:
	bool bBlockRootMotion = false;

	void SetBlockRootMotion(bool b)
	{
		bBlockRootMotion = b;
	}

	bool IsBlockRootMotion()
	{
		return bBlockRootMotion;
	}

#pragma endregion AnimationState

#pragma region GM
public:
	float GMMaxSpeed = 0.f;

	void PrintSpeedInfo() const;
#pragma endregion GM

#pragma region [Path Request]
public:
	UFUNCTION(BlueprintCallable)
	virtual void RequestRootMotionMove(const FVector& MoveDirection);

	bool IsPathRequestBlocked() const;

#pragma endregion 


#pragma region Walking
public:
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;
	virtual void OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity) override;
	virtual void PhysWalking(float deltaTime, int32 Iterations) override;
	void ClearFootData();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	bool bDebugFootEffect = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	bool bEnableFootEffect = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	FName FootLName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	FName FootRName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	float FootCoolDown = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	float Foot2FloorUpZ = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	float Foot2FloorDownZ = 15.f;

	// 脚踩地面特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FootEffect")
	TObjectPtr<UNiagaraSystem> FootEffect;

	float FootLEffectTime = 0.f;
	float FootREffectTime = 0.f;

	FVector FootLUpLocation = FVector::ZeroVector;
	FVector FootLCurrentLocation = FVector::ZeroVector;

	FVector FootRUpLocation = FVector::ZeroVector;
	FVector FootRCurrentLocation = FVector::ZeroVector;

#pragma endregion

	
#pragma region Slope
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	float CurrentSlopeAngle = 0.f;

	// Key: 坡度角/Value: 速度缩放
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	FRuntimeFloatCurve SlopeSpeedScaleCurve;

#if 0// 会影响动画倍率 先关闭
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	FRuntimeFloatCurve SlopeStrideScaleCurve;
#endif
	
#pragma endregion


#pragma region Rope
public:
	virtual void PhysRoping(float deltaTime, int32 Iterations);

	FVector RopeTargetLocation = FVector::ZeroVector;
#pragma endregion
};
