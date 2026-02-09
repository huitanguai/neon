// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCharacterMovementComponentBase.h"

#include "AIController.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "NeonJumpDataAsset.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Base/Data/NeonSpeedScaleDataAsset.h"
#include "Kismet/KismetStringLibrary.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_Types.h"
#include "GameFramework/Controller.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Character/NeonCharacterDefines.h"
#include "GameFramework/Character.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/NeonAICommon.h"
#include "GameFramework/PhysicsVolume.h"
#include "Shader/ShaderTypes.h"
#include "Components/CapsuleComponent.h"
#include "Niagara/Classes//NiagaraSystem.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Character/LyraCharacter.h"
#include "VisualLogger/VisualLogger.h"
#include "LyraLogChannels.h"
#include "AI/Character/NeonAICharacter.h"
#include "System/NeonDownedGlobalSettings.h"
#include "System/NeonDownedSettings.h"
#include "Tools/NeonLogSetting.h"

DEFINE_LOG_CATEGORY(LogNeonCMC);

DECLARE_CYCLE_STAT(TEXT("NeonChar RootMotionSource Apply"), STAT_NeonCharacterMovementRootMotionSourceApply, STATGROUP_Character);
DECLARE_CYCLE_STAT(TEXT("NeonChar PhysFalling"), STAT_NeonCharPhysFalling, STATGROUP_Character);
DECLARE_CYCLE_STAT(TEXT("NeonChar PhysDiving"), STAT_NeonCharPhysDiving, STATGROUP_Character);

// UE_DISABLE_OPTIMIZATION_SHIP

UNeonCharacterMovementComponentBase::UNeonCharacterMovementComponentBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	  , CharacterRotation(ForceInitToZero)
	  , IgnoreUpdatePhysicsCharacterRotation(0)
	  , PhysicsRotationFrame(0), RotationScaleRange(FVector2D(1.f))
	  , bDebugRotation(0), bHasPlayerInput(false), bRescueDownedInputMode(false)
	  , DirectionWeight(FVector(1.f))
	  , MovementRotation(ForceInitToZero)
	  , LastMovementRotation(ForceInitToZero)
	  , InputRotation(), LastInputRotation(), InputDirection(), LastInputDirection(),
	  MovementDirection(EAngleDirection::MAX)
	  , LastMovementDirection(EAngleDirection::MAX)
	  , MovementCardinalDirection(ECardinalDirection::MAX)
	  , LastMovementCardinalDirection(ECardinalDirection::MAX), CurrentMontageTime(0), FallStartHeight(0), CurrentJumpStage()
{
	TargetSpeedRatio = 1.f;
	RateScale = 1.f;
	StrideScale = 1.f;
	bEnableCustomRotation = false;
	SpeedScaleConfig = nullptr;

	// @TODO
	bServerAcceptClientAuthoritativePosition = true;

	if (FRichCurve* CurvePtr = RotationSmoothSpeedCurve.GetRichCurve())
	{
		CurvePtr->UpdateOrAddKey(0.f, 10.f);
		CurvePtr->UpdateOrAddKey(180.f, 250.f);
	}
	if (FRichCurve* CurvePtr = SlopeSpeedScaleCurve.GetRichCurve())
	{
		CurvePtr->UpdateOrAddKey(-45.f, 1.2f);
		CurvePtr->UpdateOrAddKey(0.f, 1.f);
		CurvePtr->UpdateOrAddKey(45.f, 0.5f);
	}


#if 0// 会影响动画倍率 先关闭
	if (FRichCurve* CurvePtr = SlopeStrideScaleCurve.GetRichCurve())
	{
		CurvePtr->UpdateOrAddKey(-45.f, 0.833f);
		CurvePtr->UpdateOrAddKey(0.f, 1.f);
		CurvePtr->UpdateOrAddKey(45.f, 1.2f);
	}
#endif
}

#pragma region Owner
void UNeonCharacterMovementComponentBase::InitializeComponent()
{
	Super::InitializeComponent();
	DistributeSpeedScale(TargetSpeedRatio * TargetSlopeSpeedRatio);
	if (JumpDataAsset)
	{
		GravityScale = JumpDataAsset->GravityScale;
	}
}

TAutoConsoleVariable<bool> CVarVirtualMotionMatching_EnableSlopeSpeed(TEXT("a.CharacterMovement.EnableSlopeSpeed"), true, TEXT(" "));
TAutoConsoleVariable<bool> CVarVirtualMotionMatching_DebugSlope(TEXT("a.CharacterMovement.DebugSlope"), false, TEXT(" "));
TAutoConsoleVariable<bool> CVarVirtualMotionMatching_EnableRotationCurve(TEXT("a.VirtualMotionMatching.EnableRotationCurve"), true, TEXT(" "));
TAutoConsoleVariable<int32> CVarVirtualMotionMatching_DebugMovementDirection(TEXT("a.VirtualMotionMatching.DebugMovementDirection"), 0, TEXT("Debug virtual motion matching movement direction data. "));
static TAutoConsoleVariable<int32> CVarCMC_DebugSpeedInfo(TEXT("a.CMC.Debug.SpeedInfo"), 0, TEXT("Print character speed info: 0=Off, 1=AI Only, 2=Player Only, 3=All"));

void UNeonCharacterMovementComponentBase::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// Super
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Debug speed info
	if (CVarCMC_DebugSpeedInfo.GetValueOnAnyThread() > 0)
	{
		PrintSpeedInfo();
	}

	// NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("ZLF_TickComponent::ActorLocation:%s"), *GetOwner()->GetActorLocation().ToString());
	 //NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("%d, %hs"), GFrameCounter, __FUNCTION__);
#if ENABLE_DRAW_DEBUG
	if (CVarVirtualMotionMatching_DebugMovementDirection.GetValueOnAnyThread() > 0 && CharacterOwner)
	{
		FString theDebugString = FString::Printf(TEXT("UNeonCharacterMovementComponentBase::TickComponent:: LockRotation: %s, LockMovement: %s")
			, *UKismetStringLibrary::Conv_BoolToString(IsUpdateRotationIgnored())
			, *UKismetStringLibrary::Conv_BoolToString(CharacterOwner->GetController() ? CharacterOwner->GetController()->IsMoveInputIgnored() : false));
		UKismetSystemLibrary::PrintString(this, theDebugString, true, true, FLinearColor::Red, 0.f);

		FVector theActorLocation = UpdatedComponent->GetComponentLocation();
		FRotator theLookingRotation(0.f, CharacterOwner->GetControlRotation().Yaw, 0.f);
		UKismetSystemLibrary::DrawDebugArrow(this, theActorLocation, theActorLocation + theLookingRotation.Vector() * 100.f, 100.f, FLinearColor::Blue, 0.f, 2.f);
		::DrawDebugString(GetWorld(), theActorLocation, TEXT("Control Rotation"), nullptr, FColor::Blue, 0.f, true, 2.f);
		theActorLocation.Z += 30.f;
		UKismetSystemLibrary::DrawDebugArrow(this, theActorLocation, theActorLocation + CharacterRotation.Vector() * 100.f, 100.f, FLinearColor::Green, 0.f, 2.f);
		::DrawDebugString(GetWorld(), theActorLocation, TEXT("Character Rotation (本地插值)"), nullptr, FColor::Green, 0.f, true, 2.f);
		theActorLocation.Z += 30.f;
		UKismetSystemLibrary::DrawDebugArrow(this, theActorLocation, theActorLocation + CharacterOwner->GetActorRotation().Vector() * 100.f, 100.f, FLinearColor::Red, 0.f, 2.f);
		::DrawDebugString(GetWorld(), theActorLocation, TEXT("Capsule Rotation (最终结果)"), nullptr, FColor::Red, 0.f, true, 2.f);
		theActorLocation.Z += 30.f;
		FRotator theDesiredRotation = theLookingRotation;
		CalculateDesiredRotation(theDesiredRotation);
		UKismetSystemLibrary::DrawDebugArrow(this, theActorLocation, theActorLocation + theDesiredRotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 0.f, 2.f);
		::DrawDebugString(GetWorld(), theActorLocation, TEXT("Input Rotation"), nullptr, FColor::Yellow, 0.f, true, 2.f);
	}
#endif // ENABLE_DRAW_DEBUG
}

void UNeonCharacterMovementComponentBase::PostLoad()
{
	Super::PostLoad();

	// Initialize character owner rotation
	CharacterRotation = UpdatedComponent ? UpdatedComponent->GetComponentQuat() : FQuat::Identity;
}

void UNeonCharacterMovementComponentBase::InitCollisionParams(FCollisionQueryParams& OutParams,
	FCollisionResponseParams& OutResponseParam) const
{
	Super::InitCollisionParams(OutParams, OutResponseParam);
	OutParams.bReturnPhysicalMaterial = true;
}

bool UNeonCharacterMovementComponentBase::IsMovingOnGround() const
{
	return ((MovementMode == MOVE_Walking) || MovementMode == MOVE_NavWalking) && UpdatedComponent;
}

void UNeonCharacterMovementComponentBase::SetUpdatedComponent(USceneComponent* NewUpdatedComponent)
{
	Super::SetUpdatedComponent(NewUpdatedComponent);

	// Initialize the animation skill character owner
	CharacterBase = Cast<ANeonCharacterBase>(CharacterOwner);

	// Initialize character owner rotation
	CharacterRotation = NewUpdatedComponent ? NewUpdatedComponent->GetComponentQuat() : FQuat::Identity;
}

void UNeonCharacterMovementComponentBase::PerformMovement(float InDeltaTime)
{
	bAllowPhysicsRotationDuringAnimRootMotion = CVarVMM_EnableRootMotion.GetValueOnAnyThread();

	Super::PerformMovement(InDeltaTime);

#if 0
	// Check the rotation updated state
	if (PhysicsRotationFrame == GFrameCounter)
	{
		return;
	}

	// Try physics desired rotation - RootMotion
	bCanPerformRotation = CanPerformRotation();

	// If don't perform rotation, we should reset the value.
	if (bCanPerformRotation.GetValue() == false)
	{
		bCanPerformRotation.Reset();
		return;
	}

	// We should reset last simulate motion rotation?
	if (LastRootMotionRotation.IsSet())
	{
		MoveUpdatedComponent(FVector::ZeroVector, LastRootMotionRotation->Inverse() * UpdatedComponent->GetComponentQuat(), true);
		LastRootMotionRotation.Reset();
	}

	// Physics rotation again
	PhysicsRotation(InDeltaTime);
#endif
}

void UNeonCharacterMovementComponentBase::StartNewPhysics(float deltaTime, int32 Iterations)
{
	if ((deltaTime < MIN_TICK_TIME) || (Iterations >= MaxSimulationIterations) || !HasValidData())
	{
		return;
	}

	if (UpdatedComponent->IsSimulatingPhysics())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UCharacterMovementComponent::StartNewPhysics: UpdateComponent (%s) is simulating physics - aborting."), *UpdatedComponent->GetPathName());
		return;
	}

	const bool bSavedMovementInProgress = bMovementInProgress;
	bMovementInProgress = true;

	 
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("StartNewPhysics Start: MovementMode:%d, ActorLocation:%s, ActorRotator:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString(), *UpdatedComponent->GetComponentRotation().ToString());
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("StartNewPhysics Start: MovementMode:%d, ActorLocation:%s, ActorRotator:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString(), *UpdatedComponent->GetComponentRotation().ToString());
#endif
	}

	switch (MovementMode)
	{
	case MOVE_None:
		break;
	case MOVE_Walking:
		PhysWalking(deltaTime, Iterations);
		break;
	case MOVE_NavWalking:
		PhysNavWalking(deltaTime, Iterations);
		break;
	case MOVE_Falling:
		PhysFalling(deltaTime, Iterations);
		break;
	case MOVE_Flying:
		PhysFlying(deltaTime, Iterations);
		break;
	case MOVE_Swimming:
		PhysSwimming(deltaTime, Iterations);
		break;
	case MOVE_Climbing:
		PhysObstacleCrossing(deltaTime, Iterations);
		break;
	case MOVE_Jumping:
		PhysJumping(deltaTime, Iterations);
		break;
	case MOVE_Diving:
		PhysDiving(deltaTime, Iterations);
		break;
	case MOVE_Custom:
		PhysCustom(deltaTime, Iterations);
		break;
	default:
		NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("%s has unsupported movement mode %d"), *CharacterOwner->GetName(), int32(MovementMode));
		SetMovementMode(MOVE_None);
		break;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("StartNewPhysics End: MovementMode:%d, ActorLocation:%s, ActorRotator:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString(), *UpdatedComponent->GetComponentRotation().ToString());
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("StartNewPhysics End: MovementMode:%d, ActorLocation:%s, ActorRotator:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString(), *UpdatedComponent->GetComponentRotation().ToString());
#endif
	}

	bMovementInProgress = bSavedMovementInProgress;
	if (bDeferUpdateMoveComponent)
	{
		SetUpdatedComponent(DeferredUpdatedMoveComponent);
	}
}

void UNeonCharacterMovementComponentBase::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(CharacterOwner);
	if ((IsMovingOnGround()
		|| MovementMode == MOVE_Climbing
		|| (nullptr != NeonCharacterBase && NeonCharacterBase->GetNeonCharacterState().HasState(ENeonCharacterState::Dive)))
		&& bUseVirtualRootMotion)
	{
		CalcAnimatedMotionVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
	}
	else
	{
		Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
	}

	// @TEST
// 	if (IsFalling())
// 	{
// 	float Speed = Velocity.Size2D();
// 		float NewSpeed = Velocity.Size2D();
// 		const float DeltaSpeed = NewSpeed - Speed;
// 		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%d, Old: %f, New: %f."), GFrameCounter, Speed, NewSpeed);
// 
// 		if (FMath::Abs(DeltaSpeed) > 200.f)
// 		{
// 			check(0);
// 		}
// 	}
}

void UNeonCharacterMovementComponentBase::CalcAnimatedMotionVelocity(const float InDeltaSeconds, float Friction, bool bFluid, float BrakingDeceleration)
{
	// Do not update velocity when using root motion or when SimulatedProxy and not simulating root motion - SimulatedProxy are repped their Velocity
	if (!HasValidData() || HasAnimRootMotion() || InDeltaSeconds < MIN_TICK_TIME || (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy && !bWasSimulatingRootMotion))
	{
		return;
	}

	const float MaxAccel = GetMaxAcceleration();
	float MaxSpeed = GetMaxSpeed();

	// Check if path following requested movement
	bool bZeroRequestedAcceleration = true;
	FVector RequestedAcceleration = FVector::ZeroVector;
	float RequestedSpeed = 0.0f;
	if (ApplyRequestedMove(InDeltaSeconds, MaxAccel, MaxSpeed, Friction, BrakingDeceleration, RequestedAcceleration, RequestedSpeed))
	{
		bZeroRequestedAcceleration = false;
	}

	// Path following above didn't care about the analog modifier, but we do for everything else below, so get the fully modified value.DirectionSpeedMap
	// Use max of requested speed and max speed if we modified the speed in ApplyRequestedMove above.
	// const float MaxInputSpeed = FMath::Max(MaxSpeed * AnalogInputModifier, 0.f);

	float MaxInputSpeed = 0.f;
	if (CharacterBase->GetNeonCharacterState().bDive)
	{
		float DiveSpeed = 0.f;
		if (CharacterBase->GetNeonCharacterState().DiveStep == (int)ECharacterDiveStep::Dive2Fall)
		{
			DiveSpeed = GetDive2FallInheritVelocity().Size();
		}
		else
		{
			DiveSpeed = LastRootMotionVelocity.Size();
		}
		if (DiveSpeed < GetMaxSpeed())
		{
			DiveSpeed = GetMaxSpeed();
		}
		MaxInputSpeed = FMath::Max(DiveSpeed * AnalogInputModifier, 0.f);
	}
	else
	
	{
		MaxInputSpeed = FMath::Max(MaxSpeed * AnalogInputModifier, 0.f);
	}
	
	float TmpMaxSpeed = FMath::Max(RequestedSpeed, MaxInputSpeed);
	
	Velocity = Acceleration.GetSafeNormal() * MaxInputSpeed;
	Velocity = Velocity.GetClampedToMaxSize(TmpMaxSpeed);

	if (bUseRVOAvoidance)
	{
		CalcAvoidanceVelocity(InDeltaSeconds);
	}

	//UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%d, %hs, Offset: %s, Speed: %f."), GFrameCounter, __FUNCTION__, *Velocity.ToString(), CurrentSpeed2);
	//UE_LOG(LogVirtualMotionMatching, Error, TEXT("%d, %hs, Speed: %f."), GFrameCounter, __FUNCTION__, CurrentSpeed2);
}

// FVector UNeonCharacterMovementComponentBase::CalcFallingVelocity(float InDeltaSeconds, FVector InInitalVelocity)
// {
// 	const FVector OldVelocity = InInitalVelocity;
// 	FVector FallAcceleration = GetFallingLateralAcceleration(InDeltaSeconds);
// 	const FVector GravityRelativeFallAcceleration = RotateWorldToGravity(FallAcceleration);
// 	FallAcceleration = RotateGravityToWorld(FVector(GravityRelativeFallAcceleration.X, GravityRelativeFallAcceleration.Y, 0));
// 	const bool bHasLimitedAirControl = ShouldLimitAirControl(InDeltaSeconds, FallAcceleration);
//
// 	const float MaxDecel = GetMaxBrakingDeceleration();
// 	{
// 		TGuardValue<FVector> RestoreAcceleration(Acceleration, FallAcceleration);
// 		if (HasCustomGravity())
// 		{
// 			InInitalVelocity = FVector::VectorPlaneProject(InInitalVelocity, RotateGravityToWorld(FVector::UpVector));
// 			const FVector GravityRelativeOffset = OldVelocity - InInitalVelocity;
// 			CalcVelocity(InDeltaSeconds, FallingLateralFriction, false, MaxDecel);
// 			InInitalVelocity += GravityRelativeOffset;
// 		}
// 		else
// 		{
// 			InInitalVelocity.Z = 0.f;
// 			CalcVelocity(InDeltaSeconds, FallingLateralFriction, false, MaxDecel);
// 			InInitalVelocity.Z = OldVelocity.Z;
// 		}
// 	}
//
// 	const FVector Gravity = -GetGravityDirection() * GetGravityZ();
// 	return NewFallVelocity(InInitalVelocity, Gravity, InDeltaSeconds);
// }

void UNeonCharacterMovementComponentBase::PhysCustom(float deltaTime, int32 Iterations)
{
	Super::PhysCustom(deltaTime, Iterations);
	switch (CustomMovementMode)
	{
	case CMOVE_Skill:
		PhysSkill(deltaTime, Iterations);
	case CMOVE_Roping:
		PhysRoping(deltaTime, Iterations);
	default:
		break;
	}
}

void UNeonCharacterMovementComponentBase::SmoothCorrection(const FVector& OldLocation, const FQuat& OldRotation, const FVector& NewLocation, const FQuat& NewRotation)
{
	// Always copy the new character rotation - VRM
	// Root Motion don't copy it.
	CharacterRotation = NewRotation;
	//UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UNeonCharacterMovementComponentBase::SmoothCorrection, Rot: %s."), *CharacterRotation.ToString());

	// Super
	Super::SmoothCorrection(OldLocation, OldRotation, NewLocation, NewRotation);
}

bool UNeonCharacterMovementComponentBase::ServerExceedsAllowablePositionError(
	float ClientTimeStamp,
	float DeltaTime,
	const FVector& Accel,
	const FVector& ClientWorldLocation,
	const FVector& RelativeClientLocation,
	UPrimitiveComponent* ClientMovementBase,
	FName ClientBaseBoneName,
	uint8 ClientMovementMode)
{
	const uint8 CurrentPackedMovementMode = PackNetworkMovementMode();

	if (CurrentPackedMovementMode == MOVE_Jumping && ClientMovementMode == MOVE_Falling)
	{
		constexpr float AllowedTimeWindow = 0.5f;
		if (DeltaTime <= AllowedTimeWindow)
		{
			NEON_UE_LOG(this, LogNeonCMC, Verbose, TEXT("Allowing Jumping->Falling transition. DeltaTime: %.3f, Character: %s"),
			       DeltaTime,
			       *GetNameSafe(CharacterOwner));
			return false;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("Large time discrepancy in Jumping->Falling transition. DeltaTime: %.3f, Character: %s"),
			       DeltaTime,
			       *GetNameSafe(CharacterOwner));
			return true;
		}
	}

	if (HasRootMotionSources())
	{
		return false;
	}

	// 对于其他情况，使用默认的检查逻辑
	return Super::ServerExceedsAllowablePositionError(
		ClientTimeStamp,
		DeltaTime,
		Accel,
		ClientWorldLocation,
		RelativeClientLocation,
		ClientMovementBase,
		ClientBaseBoneName,
		ClientMovementMode
	);
}

float UNeonCharacterMovementComponentBase::GetMaxSpeed() const
{
	float OutputValue = 0.f;
	switch(MovementMode)
	{
	case MOVE_Walking:
		OutputValue = IsCrouching() ? MaxWalkSpeedCrouched : MaxWalkSpeed;
		break;
	case MOVE_NavWalking:
		OutputValue = IsCrouching() ? MaxWalkSpeedCrouched : MaxWalkSpeed;
		break;
	case MOVE_Swimming:
		OutputValue = MaxSwimSpeed;
		break;
	case MOVE_Climbing:
	case MOVE_Flying:
		OutputValue = MaxFlySpeed;
		break;
	case MOVE_Jumping:
		OutputValue = 1200.f;
		break;
	case MOVE_Custom:
		switch (CustomMovementMode)
		{
		case CMOVE_Roping:
			OutputValue = 1200.f;
			break;
		default:
			OutputValue = MaxCustomMovementSpeed;
			break;
		}
		break;
	case MOVE_None:
	default:
		OutputValue = 0.f;
		break;
	case MOVE_Falling:
		if (JumpDataAsset)
		{
			OutputValue = JumpDataAsset->MaxFallingSpeed;	
		}
		else
		{
			OutputValue = 2000.f;
		}
		break;
	case MOVE_Diving:
		break;
	case MOVE_MAX:
		break;
	}

	return OutputValue /** CachedSpeedScaleRatio*/;
}

#pragma region AccelerationDeceleration

static void OnGlobalSpeedScaleChanged(IConsoleVariable* Variable);

static TAutoConsoleVariable<float> CVar_GlobalSpeedScale(
	TEXT("a.MovementComponent.SpeedScale"),
	1.f,
	TEXT("Global speed scale that affects stride scale distribution"),
	FConsoleVariableDelegate::CreateStatic(&OnGlobalSpeedScaleChanged)
);

void UNeonCharacterMovementComponentBase::SetSpeedScale(float TargetRatio)
{
	TargetSpeedRatio = TargetRatio;
	const float ActualRatio = TargetRatio * TargetSlopeSpeedRatio;

#if ENABLE_VISUAL_LOG
	UE_VLOG(GetOwner(), LogNeonCMC, Log, TEXT("[SetSpeedScale] %s: TargetRatio=%.3f, SlopeRatio=%.3f,ActualRatio=%.3f"), *GetNameSafe(GetOwner()), TargetRatio, TargetSlopeSpeedRatio, ActualRatio);
#endif

	DistributeSpeedScale(ActualRatio);
}

void UNeonCharacterMovementComponentBase::DistributeSpeedScale(float TargetRatio)
{
	// Apply console variable to the target ratio for distribution
	const float GlobalSpeedScale = CVar_GlobalSpeedScale.GetValueOnAnyThread();
	float AdjustedTargetRatio = TargetRatio * GlobalSpeedScale;

	// Use DataAsset configuration if available, otherwise use default values
	float MinStride = 0.5f, MaxStride = 1.5f;

	if (SpeedScaleConfig)
	{
		MinStride = SpeedScaleConfig->MinStrideScale;
		MaxStride = SpeedScaleConfig->MaxStrideScale;
	}

	// Set the StrideScale (limited to avoid animation distortion)
	StrideScale = FMath::Clamp(AdjustedTargetRatio, MinStride, MaxStride);
	
	// Set remaining to RateScale (NO LIMIT - can achieve any speed)
	RateScale = AdjustedTargetRatio / StrideScale;

	// CachedSpeedScaleRatio to return the Correct Speed Limit
	CachedSpeedScaleRatio = StrideScale * RateScale;
}

void UNeonCharacterMovementComponentBase::SetTargetAbsoluteSpeed(float TargetSpeed)
{
	// 获取当前动画的基准速度
	const float BaseSpeed = UVMM_Library::GetCurrentAnimationAverageSpeed(CharacterBase);

	if (BaseSpeed > 0.0f)
	{
		const float TargetScale = TargetSpeed / BaseSpeed;
		const float ClampedScale = FMath::Clamp(TargetScale, 0.3f, 3.0f);
		SetSpeedScale(ClampedScale);

#if ENABLE_VISUAL_LOG
		UE_VLOG(GetOwner(), LogNeonCMC, Log,
			TEXT("[SetTargetAbsoluteSpeed] Target=%.0f | BaseSpeed=%.0f | Scale=%.3f")
			, TargetSpeed, BaseSpeed, ClampedScale);
#endif
	}
}

float UNeonCharacterMovementComponentBase::GetCurrentAnimationAverageSpeed() const
{
	const float AnimationSpeed = UVMM_Library::GetCurrentAnimationAverageSpeed(CharacterBase);
	return AnimationSpeed;
}

float UNeonCharacterMovementComponentBase::GetCurrentAnimationSpeed() const
{
	const float AnimationSpeed = UVMM_Library::GetCurrentAnimationSpeed(CharacterBase);
	return AnimationSpeed;
}

static void OnGlobalSpeedScaleChanged(IConsoleVariable* Variable)
{
	if (Variable)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (UWorld* World = Context.World())
			{
				for (TActorIterator<APawn> It(World); It; ++It)
				{
					if (auto* MovementComp = (*It)->GetComponentByClass<UNeonCharacterMovementComponentBase>())
					{
						MovementComp->DistributeSpeedScale(MovementComp->TargetSpeedRatio * MovementComp->TargetSlopeSpeedRatio);
					}
				}
			}
		}
	}
}
#pragma endregion

void UNeonCharacterMovementComponentBase::ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations)
{
	// 记录跳跃落地位置
	RecordJumpLandLocation();
	
	// SCOPE_CYCLE_COUNTER(STAT_CharProcessLanded);
	if( IsFalling() || IsJumping())
	{
		if (GetGroundMovementMode() == MOVE_NavWalking)
		{
			// verify navmesh projection and current floor
			// otherwise movement will be stuck in infinite loop:
			// navwalking -> (no navmesh) -> falling -> (standing on something) -> navwalking -> ....

			const FVector TestLocation = GetActorFeetLocation();
			FNavLocation NavLocation;

			const bool bHasNavigationData = FindNavFloor(TestLocation, NavLocation);
			if (!bHasNavigationData || NavLocation.NodeRef == INVALID_NAVNODEREF)
			{
				SetGroundMovementMode(MOVE_NavWalking);
				// GroundMovementMode = MOVE_Walking;
				// UE_LOG(LogNavMeshMovement, Verbose, TEXT("ProcessLanded(): %s tried to go to NavWalking but couldn't find NavMesh! Using Walking instead."), *GetNameSafe(CharacterOwner));
			}
		}

		SetPostLandedPhysics(Hit);
	}
	
	if( CharacterOwner && CharacterOwner->ShouldNotifyLanded(Hit) )
	{
		CharacterOwner->Landed(Hit);
	}
	
	IPathFollowingAgentInterface* PFAgent = GetPathFollowingAgent();
	if (PFAgent)
	{
		PFAgent->OnLanded();
	}

	StartNewPhysics(remainingTime, Iterations);
}

void UNeonCharacterMovementComponentBase::FlushServerMoves()
{
	// Send pendingMove to server if this character is replicating movement
	if (CharacterOwner && CharacterOwner->IsReplicatingMovement() && (CharacterOwner->GetLocalRole() == ROLE_AutonomousProxy))
	{
		FNetworkPredictionData_Client_Character* ClientData = GetPredictionData_Client_Character();
		if (!ClientData)
		{
			return;
		}

		// ZLF->TODO: FlushServerMoves是把PendingMove发送到服务器
		// 但是, 同帧类如果先触发CallServerMovePacked, PendingMove == nullptr, 这个时候在改变移动数据，FlushServerMoves是没有效果的;
		// 当加速度不为0时, 尝试发送一个0.016f, Acceleration的数据包到服务器来解决此问题; 但是这样会导致多发了一个数据包;不一定是一个合理的解决方案, 后续在思考如何解决;
		if (ClientData->PendingMove.IsValid())
		{
			bool bMovementModeChange = false;
			{
				const UWorld* MyWorld = GetWorld();
				ClientData->ClientUpdateRealTime = MyWorld->GetRealTimeSeconds();

				FSavedMovePtr NewMove = ClientData->PendingMove;

				bMovementModeChange = NewMove->StartPackedMovementMode != MovementMode;
			

				ClientData->PendingMove = nullptr;

				UE_CLOG(CharacterOwner && UpdatedComponent, LogNetPlayerMovement, Verbose, TEXT("ClientMove (Flush) Time %f Acceleration %s Velocity %s Position %s DeltaTime %f Mode %s MovementBase %s.%s (Dynamic:%d) DualMove? %d"),
					NewMove->TimeStamp, *NewMove->Acceleration.ToString(), *Velocity.ToString(), *UpdatedComponent->GetComponentLocation().ToString(), NewMove->DeltaTime, *GetMovementName(),
					*GetNameSafe(NewMove->EndBase.Get()), *NewMove->EndBoneName.ToString(), MovementBaseUtility::IsDynamicBase(NewMove->EndBase.Get()) ? 1 : 0, ClientData->PendingMove.IsValid() ? 1 : 0);

				if (ShouldUsePackedMovementRPCs())
				{
					CallServerMovePacked(NewMove.Get(), nullptr, nullptr);
				}
				else
				{
					CallServerMove(NewMove.Get(), nullptr);
				}
			}


			// 如果GA依赖于移动模式顺序, 要保证客户端和服务器移动模式一直, 否则会执行失败;
			// 当移动模式改变, 在发一个数据包强刷服务器的移动模式;
			if (bMovementModeChange)
			{
				ReplicateMoveToServer(0.016f, FVector::ZeroVector);

				if (ClientData->PendingMove.IsValid())
				{
					const UWorld* MyWorld = GetWorld();
					ClientData->ClientUpdateRealTime = MyWorld->GetRealTimeSeconds();

					FSavedMovePtr NewMove = ClientData->PendingMove;
					ClientData->PendingMove = nullptr;

					UE_CLOG(CharacterOwner && UpdatedComponent, LogNetPlayerMovement, Verbose, TEXT("ClientMove (Flush) Time %f Acceleration %s Velocity %s Position %s DeltaTime %f Mode %s MovementBase %s.%s (Dynamic:%d) DualMove? %d"),
						NewMove->TimeStamp, *NewMove->Acceleration.ToString(), *Velocity.ToString(), *UpdatedComponent->GetComponentLocation().ToString(), NewMove->DeltaTime, *GetMovementName(),
						*GetNameSafe(NewMove->EndBase.Get()), *NewMove->EndBoneName.ToString(), MovementBaseUtility::IsDynamicBase(NewMove->EndBase.Get()) ? 1 : 0, ClientData->PendingMove.IsValid() ? 1 : 0);

					if (ShouldUsePackedMovementRPCs())
					{
						CallServerMovePacked(NewMove.Get(), nullptr, nullptr);
					}
					else
					{
						CallServerMove(NewMove.Get(), nullptr);
					}
				}
			}
		}
		else
		{	
			ReplicateMoveToServer(0.016f, FVector::ZeroVector);
			// Acceleration = FVector::ZeroVector;

			if (ClientData->PendingMove.IsValid())
			{
				const UWorld* MyWorld = GetWorld();
				ClientData->ClientUpdateRealTime = MyWorld->GetRealTimeSeconds();

				FSavedMovePtr NewMove = ClientData->PendingMove;
				ClientData->PendingMove = nullptr;

				UE_CLOG(CharacterOwner && UpdatedComponent, LogNetPlayerMovement, Verbose, TEXT("ClientMove (Flush) Time %f Acceleration %s Velocity %s Position %s DeltaTime %f Mode %s MovementBase %s.%s (Dynamic:%d) DualMove? %d"),
					NewMove->TimeStamp, *NewMove->Acceleration.ToString(), *Velocity.ToString(), *UpdatedComponent->GetComponentLocation().ToString(), NewMove->DeltaTime, *GetMovementName(),
					*GetNameSafe(NewMove->EndBase.Get()), *NewMove->EndBoneName.ToString(), MovementBaseUtility::IsDynamicBase(NewMove->EndBase.Get()) ? 1 : 0, ClientData->PendingMove.IsValid() ? 1 : 0);

				if (ShouldUsePackedMovementRPCs())
				{
					CallServerMovePacked(NewMove.Get(), nullptr, nullptr);
				}
				else
				{
					CallServerMove(NewMove.Get(), nullptr);
				}
			}
			
		}
	}
}

float UNeonCharacterMovementComponentBase::GetAcceptableRadius(bool bIsMaxDist) const
{
	float AcceptableRadius = -1.f;
	if (MovementAcceptableRadiusDelegate.IsBound())
	{
		AcceptableRadius =  MovementAcceptableRadiusDelegate.Execute(bIsMaxDist);
	}

	// Simple predict blend out...
	if (AcceptableRadius < 0.f)
	{
		AcceptableRadius = Velocity.Size() * 0.2f;
	}

	return AcceptableRadius;
}

//
//bool UNeonCharacterMovementComponentBase::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep, FHitResult* OutHit /*= NULL*/, ETeleportType Teleport /*= ETeleportType::None*/)
//{
//	FRotator OldRotation = CharacterOwner->GetActorRotation();
//	FRotator NewRotation2 = NewRotation.Rotator();
//	const FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(NewRotation2, OldRotation);
//	if (FMath::Abs(DeltaRot.Yaw) > 100.f)
//	{
//		check(0);
//	}
//	return Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);
//}

#pragma endregion


#pragma region Rotation
bool UNeonCharacterMovementComponentBase::IsUpdateRotationIgnored() const
{
	return (IgnoreUpdatePhysicsCharacterRotation > 0);
}

TAutoConsoleVariable<bool> CVarMovementComponent_DebugIngoreRotationInput(TEXT("a.MovementComponent.DebugIngoreRotationInput"), false, TEXT(" "));

void UNeonCharacterMovementComponentBase::SetIgnoreRotationInput(bool bNewLookInput)
{
	//辅助计数 继续累加IgnoreUpdatePhysicsCharacterRotation改变的数量
	const int32 OldCount = IgnoreUpdatePhysicsCharacterRotation;
	IgnoreUpdatePhysicsCharacterRotation = FMath::Max(IgnoreUpdatePhysicsCharacterRotation + (bNewLookInput ? +1 : -1), 0);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonCMC, Log, TEXT("%llu, %hs: [SetIgnoreRotationInput] %s, OldCount:%d -> NewCount:%d"),
		GFrameCounter, __FUNCTION__,
		bNewLookInput ? TEXT("LOCK(+1)") : TEXT("UNLOCK(-1)"),
		OldCount, IgnoreUpdatePhysicsCharacterRotation);
#endif

	if (CVarMovementComponent_DebugIngoreRotationInput.GetValueOnAnyThread())
	{
		FDebug::DumpStackTraceToLog(ELogVerbosity::Warning);
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%llu, %hs, LockInput: %s, OldCount: %d, NewCount: %d."),
			GFrameCounter, __FUNCTION__, *UKismetStringLibrary::Conv_BoolToString(bNewLookInput),
			OldCount, IgnoreUpdatePhysicsCharacterRotation);
	}
}

void UNeonCharacterMovementComponentBase::ResetIgnoreRotationUpdated()
{

	const int32 OldCount = IgnoreUpdatePhysicsCharacterRotation;
	IgnoreUpdatePhysicsCharacterRotation = 0;

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonCMC, Warning, TEXT("%llu, %hs: [RESET] IgnoreUpdatePhysicsCharacterRotation reset from %d to 0! Check if this is intentional!"),
		GFrameCounter, __FUNCTION__, OldCount);
#endif

	if (CVarMovementComponent_DebugIngoreRotationInput.GetValueOnAnyThread())
	{
		FDebug::DumpStackTraceToLog(ELogVerbosity::Warning);
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%llu, %hs: [RESET] Counter reset from %d to 0"),
			GFrameCounter, __FUNCTION__, OldCount);
	}
}

bool UNeonCharacterMovementComponentBase::CanPerformRotation()
{
	check(CharacterOwner);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonCMC, Verbose, TEXT("%llu, %hs: [CHECK] Current IgnoreRotationCount: %d"),
		GFrameCounter, __FUNCTION__, IgnoreUpdatePhysicsCharacterRotation);
#endif

	// Check the cached state is valid
	if (bCanPerformRotation.IsSet())
	{
		// Cache the value
		const bool theValue = bCanPerformRotation.GetValue();

		// Reset the cached value
		bCanPerformRotation.Reset();

		// Return the result
		return theValue;
	}

	// Check the movement rotation mode is valid
	if (!(bOrientRotationToMovement || bUseControllerDesiredRotation))
	{
		return false;
	}

	// Check the movement rotation locked state
	if (IsUpdateRotationIgnored())
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("%llu, %hs: [BLOCKED] Rotation is ignored, Count: %d"),
			GFrameCounter, __FUNCTION__, IgnoreUpdatePhysicsCharacterRotation);
#endif
		return false;
	}

	// Check the movement mode is valid
	if (MovementMode == MOVE_Custom || MovementMode == MOVE_Diving)
	{
		return false;
	}

	// Check the character owner controlled state
	if (!CharacterOwner->IsLocallyControlled())
	{
		return false;
	}

	// @Muchen 修复匍匐过程还能旋转问题
	if (CharacterBase->GetNeonCharacterState().bProne)
	{
		return false;
	}
	
	// @TODO gameplay tag callback
	if (UAbilitySystemComponent* AbilityComponent = CharacterBase->GetAbilitySystemComponent())
	{
		if (AbilityComponent->HasAnyMatchingGameplayTags(BlockedRotationTags))
		{
			return false;
		}
	}

	// @TODO
	if (CharacterBase && CharacterBase->IsPlayerControlled() && CharacterBase->IsTargetedRotationMode4GameplayTag() && bCanPerformRotationAsTargeted)
	{
		return true;
	}

	// If haven't any movement input, we don't perform rotation
	if (!HasPlayerInput())
	{
		return false;
	}

	// Check the velocity size
	if (!IsHorizontalMoving())
	{
		return false;
	}

	// Success
	return true;
}

void UNeonCharacterMovementComponentBase::CalculateDesiredRotation(FRotator& OutRotation)
{
	FRotator theAdjustRotation = FRotator::ZeroRotator;

	float theWeightSize = DirectionWeight.Size();
	const FVector4 theWeightDir = (theWeightSize > SMALL_NUMBER) ? (DirectionWeight / theWeightSize) : FVector4(FVector(1.f), 1.f);
	DirectionWeight = theWeightDir;

	if (CharacterBase->IsPivotalRotationMode4GameplayTag() && JumpDataAsset)
	{
		if (IsMovingOnGround())
		{
			theAdjustRotation = MovementRotation;
			OutRotation = (theAdjustRotation.Quaternion() * OutRotation.Quaternion()).Rotator();
		}
		else
		{
			FRotator CurrentRotation = UpdatedComponent->GetComponentRotation();

			FRotator TargetWorldRotation = (MovementRotation.Quaternion() * OutRotation.Quaternion()).Rotator();

			float AngleDifference = FMath::Abs(FRotator::NormalizeAxis(
				TargetWorldRotation.Yaw - CurrentRotation.Yaw));
			
			if (AngleDifference <= JumpDataAsset->RotationThresholdInAir)
			{
				theAdjustRotation = MovementRotation;
				OutRotation = (theAdjustRotation.Quaternion() * OutRotation.Quaternion()).Rotator();
			}
			else
			{
				OutRotation = CurrentRotation;
			}
		}
	}
}

void UNeonCharacterMovementComponentBase::PhysicsRotation(float DeltaSeconds)
{
	if (!bUseVirtualRootMotion)
	{
		Super::PhysicsRotation(DeltaSeconds);
	}
}

void UNeonCharacterMovementComponentBase::PhysicsLocallyRotation(float DeltaTime, float InIncrementalAngle)
{
	LastRootMotionRotation.Reset();
	if (bDebugRotation)
	{
		check(0);
	}

	if (!CVarVMM_EnableRootMotion.GetValueOnAnyThread())
	{
		if (!bEnableCustomRotation)
		{
			Super::PhysicsRotation(DeltaTime);
			return;
		}
	}

#if 1
	// If is playing root motion, we should sync the custom rotation
	if (true || HasAnimRootMotion())
	{
		CharacterRotation = UpdatedComponent->GetComponentQuat();
	}
#endif

#if 1
	// Always cache the root motion additive rotation
	if (HasAnimRootMotion())
	{
		const FQuat RootMotionRotationQuat = RootMotionParams.GetRootMotionTransform().GetRotation();
		if (!RootMotionRotationQuat.IsIdentity(UE_KINDA_SMALL_NUMBER))
		{
			RotationAlpha = 0.f;
			//UE_LOG(LogVirtualMotionMatching, Warning, TEXT("Has root rotation, Rot: %s."), *RootMotionRotationQuat.Rotator().ToString());
			LastRootMotionRotation = RootMotionRotationQuat;
			return;
		}
	}
#endif

	// Check perform rotation condition
	if (!CanPerformRotation())
	{
		RotationAlpha = 0.f;
		return;
	}

	RotationAlpha = UKismetMathLibrary::FInterpTo_Constant(RotationAlpha, 1.f, DeltaTime, 5.f);

	PhysicsRotationFrame = GFrameCounter;
	
	// Calculate desired character rotation
	FRotator theDesiredRotation = CharacterOwner->GetControlRotation();
	CalculateDesiredRotation(theDesiredRotation);

	// Set desired rotation
	PhysicsDesiredRotation(DeltaTime, theDesiredRotation, InIncrementalAngle >= 0.f ? &InIncrementalAngle :nullptr);
}

void UNeonCharacterMovementComponentBase::PhysicsDesiredRotation(const float InDeltaSeconds, const FRotator& InDesiredRotation
                                                                 , const float* InIncrementalAngle, FQuat* OutRotation)
{
	// Get current character rotation
	FRotator theCurrentRotation = CharacterRotation.Rotator()/*UpdatedComponent->GetComponentRotation()*/;

	// Calculate desired character rotation
	FRotator theDesiredRotation = InDesiredRotation;

	// Adjust rotation axis
	if (ShouldRemainVertical())
	{
		theDesiredRotation.Pitch = 0.f;
		theDesiredRotation.Yaw = FRotator::NormalizeAxis(theDesiredRotation.Yaw);
		theDesiredRotation.Roll = 0.f;
	}
	else
	{
		theDesiredRotation.Normalize();
	}

	// Accumulate a desired new rotation.
	const float AngleTolerance = 1e-3f;

	// Update character rotation
	if (!theCurrentRotation.Equals(theDesiredRotation, AngleTolerance))
	{
		// Set the new rotation.
		theDesiredRotation.DiagnosticCheckNaN(TEXT("UNeonCharacterMovementComponentBase::PhysicsRotation(): DesiredRotation"));

#if 1 // Choose additive rotation mode
		// Calculate the remaining angle
		const float theRemainingAngle = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, theCurrentRotation).Yaw;

		// Get the circle angle additive value
		
		
		float theAnimIncrementalAngle = InIncrementalAngle != nullptr ? *InIncrementalAngle : RotationRate.Yaw;
		const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
		if (InIncrementalAngle == nullptr && bRescueDownedInputMode && Settings)
		{
			theAnimIncrementalAngle *= FMath::Max(0.0f, Settings->RescueDownedRotationSpeedScale);
		}

		// Calculate the frame max additive value, we always use 60FPS in setting
		const float theMaxIncrementalAngle = theAnimIncrementalAngle * (InDeltaSeconds / (1.f / 60.f));

		// Calculate the additive angle in the frame
		float theAdditiveAngle = FMath::Clamp(theRemainingAngle, -theMaxIncrementalAngle, theMaxIncrementalAngle);

		if (InDeltaSeconds != FLT_MAX)
		{
			// Calculate the foot offset alpha
			float theFootOffsetAlpha = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 10.f), FVector2D(0.f, 1.f), Velocity.Size());
	
			// @TODO
			if (CharacterBase->IsTargetedRotationMode4GameplayTag())
			{
				theFootOffsetAlpha = 1.f;
			}

			// Blend the additive angle weight
			// The constraint of left and right rotation should be added.
			// If it's a right foot offset, we can allow 90 degrees to the right and 45 degrees to the left
			theAdditiveAngle *= theFootOffsetAlpha;
			theAdditiveAngle *= RotationAlpha;
		}

		// Use procedural additive rotation
		if (RotationScaleRange != FVector2D(1.f))
		{
			const float theScale = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 180.f), FVector2D(RotationScaleRange.X, RotationScaleRange.Y), FMath::Abs(theRemainingAngle));
			theAdditiveAngle *= theScale;
		}

		// If is playing root motion, we should sync the custom rotation
		if (HasAnimRootMotion())
		{
			const FRotator theMotionRotation = RootMotionParams.GetRootMotionTransform().Rotator();
			if (!FMath::IsNearlyEqual(0.f, theMotionRotation.Yaw, 0.01f))
			{
				CharacterRotation = UpdatedComponent->GetComponentQuat();
			}
		}

#if 0
		FString theDebugString = FString::Printf(TEXT("%hs, %s, Additive: %f, MaxAngle: %f, FootOffsetAlpha: %f, RotationAlpha: %f")
			, __FUNCTION__, *GetNameSafe(CharacterOwner), theAdditiveAngle, theMaxIncrementalAngle, 1.f, RotationAlpha);
		UKismetSystemLibrary::PrintString(this, theDebugString, true, true, FLinearColor::Red, 0.f);
#endif

		// Check the final additive angle is valid
		if (FMath::Abs(theAdditiveAngle) <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		// Calculate desired rotation
		FQuat theNewRotation = UKismetMathLibrary::ComposeRotators(theCurrentRotation, FRotator(0.f, theAdditiveAngle, 0.f)).Quaternion();

		// Calculate delta updated rotation in last frame
		const FRotator theDeltaUpdatedRotation = (GetLastUpdateQuat().Inverse() * theNewRotation).Rotator();

		float SmoothSpeed = GetRotationSmoothSpeed(theRemainingAngle, InDeltaSeconds);

		// Choose smooth rotation?
		if (true || FMath::Abs(theDeltaUpdatedRotation.Yaw) > 2.f)
		{
			// Calculate new rotation
			theNewRotation = FMath::QInterpTo(CharacterRotation, theNewRotation, InDeltaSeconds, SmoothSpeed);
		}
#else
		FQuat theNewRotation = FMath::QInterpTo(CharacterRotation, FQuat(theDesiredRotation), InDeltaSeconds, RotationRate.Yaw);
#endif

		UE_VLOG(this, LogNeonCMC, Log, TEXT("%llu, %hs, Rot: %s, Targetd: %d, Gun: %d")
			, GFrameCounter, __FUNCTION__, *theNewRotation.Rotator().ToString()
			, static_cast<int32>(CharacterBase->IsTargetedRotationMode4GameplayTag())
			, static_cast<int32>(CharacterBase->GetNeonCharacterState().bHoldGun));

		// Notify character change the rotation
		if (OutRotation == nullptr)
		{
			OnSetCharacterRotation(theNewRotation);
		}
		else
		{
			*OutRotation = theNewRotation;
		}
	}
}

float UNeonCharacterMovementComponentBase::GetRotationSmoothSpeed(float InRemaingAngle, float InDeltaSeconds)
{
	float SmoothSpeed = 250.f;
	if (CVarVirtualMotionMatching_EnableRotationCurve.GetValueOnAnyThread())
	{
		if (const FRichCurve* CurvePtr = RotationSmoothSpeedCurve.GetRichCurveConst())
		{
			if (CurvePtr->HasAnyData())
			{
				SmoothSpeed = CurvePtr->Eval(FMath::Abs(InRemaingAngle));
			}
		}
	}
	const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	if (bRescueDownedInputMode && Settings)
	{
		SmoothSpeed *= FMath::Max(0.0f, Settings->RescueDownedRotationSpeedScale);
	}
	return SmoothSpeed;
}

void UNeonCharacterMovementComponentBase::AddCharacterRotation(const FQuat& InAdditiveRotation)
{
	// NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("ZLF->AddCharacterRotation, InAdditiveRotation:%s, CharacterRotation:%s, Q1Q2;%s"), *InAdditiveRotation.Rotator().ToString(), *CharacterRotation.Rotator().ToString(), *(InAdditiveRotation * CharacterRotation).Rotator().ToString());
	OnSetCharacterRotation((InAdditiveRotation * CharacterRotation));
}

void UNeonCharacterMovementComponentBase::OnServerMove_PerformMovement(const FCharacterNetworkMoveData& MoveData)
{
	Super::OnServerMove_PerformMovement(MoveData);
	FRotator NewRotation = CharacterRotation.Rotator();
	NewRotation.Yaw = FRotator::NormalizeAxis(FRotator::DecompressAxisFromShort(MoveData.CharacterYaw));
	OnSetCharacterRotation(NewRotation.Quaternion());
}

bool UNeonCharacterMovementComponentBase::OnSetCharacterRotation(const FQuat& InRotation)
{
	CurAdditiveRotation = CharacterRotation * InRotation.Inverse();
	CurAdditiveRotation.Normalize();
	// Cache the rotation
	CharacterRotation = InRotation;

	// Rotate the root component
	return MoveUpdatedComponent(FVector::ZeroVector, InRotation, false);
}

const FQuat UNeonCharacterMovementComponentBase::GetCharacterDeltaQuat()
{
	const FQuat theLastUpdatedQuat = GetLastUpdateQuat();
	return (theLastUpdatedQuat.Inverse() * CharacterRotation);
}
#pragma endregion


#pragma region Movement Input
void UNeonCharacterMovementComponentBase::SetMovementInput(bool InHasMovement)
{
	// Response condition changed only
	if (bHasPlayerInput == InHasMovement)
	{
		return;
	}

	bHasPlayerInput = InHasMovement;
}

void UNeonCharacterMovementComponentBase::SetRescueDownedInputMode(bool bEnable)
{
	bRescueDownedInputMode = bEnable ? 1 : 0;
}

void UNeonCharacterMovementComponentBase::RevertMovementInput()
{
	if (bIsCachedMovementState)
	{
		InputRotation = LastInputRotation;
		InputDirection = LastInputDirection;
		MovementRotation = LastMovementRotation;
		MovementDirection = LastMovementDirection;
		MovementCardinalDirection = LastMovementCardinalDirection;

		LastInputRotation = CachedInputRotation;
		LastInputDirection = CachedInputDirection;
		LastMovementRotation = CachedMovementRotation;
		LastMovementDirection = CachedMovementDirection;
		LastMovementCardinalDirection = CachedMovementCardinalDirection;
		bIsCachedMovementState = false;
	}

}

void UNeonCharacterMovementComponentBase::ResetMovementDirection()
{
	LastMovementDirection = MovementDirection;
	LastMovementCardinalDirection = MovementCardinalDirection;
}

void UNeonCharacterMovementComponentBase::EmptyMovementDirection()
{
	MovementDirection = EAngleDirection::MAX;
}

void UNeonCharacterMovementComponentBase::ResponseMovementDirectionChanged(bool VerifyInput)
{
	// @Muchen
	// 默认需要不进行输入验证；
	// 当需要验证输入的时候，代表需要响应的是包含输入的运动状态，例如Start；
	// 避免因为BlockInputTag之后刷新移动，因为没有移动输入信息，最终走向ResponseStop分支的情况；如飞扑后按空格起身到一半时会播放停步动画。
	if (VerifyInput && !HasValidPlayerInput())
	{
		return;
	}
	
	// Check the direction delegates is bound
	if (!MovementDirectionDelegate.IsBound())
	{
		return;
	}

	// Response delegate callback
#if 0
	MovementDirectionDelegate.Broadcast(LastMovementDirection, MovementDirection
		, LastMovementCardinalDirection, MovementCardinalDirection, LastMovementRotation, MovementRotation);
#else
	MovementDirectionDelegate.Broadcast(this);
#endif
}

void UNeonCharacterMovementComponentBase::ResponseInputDirection(const EInputDirection InInputDirection, const FRotator InInputRotation)
{
	// Convert the input direction to angle direction
	const EAngleDirection theMovementDirection = UVMM_Library::ConvertToAngleDirection(InInputDirection, LastInputRotation);

#if 1 // Always response any input changed now.
	// Response direction changed only
	if ((MovementDirection == theMovementDirection))
	{

		NEON_UE_LOG(GetCharacterOwner(), LogNeonVMM, Verbose, TEXT("VMM Response Input Direction is blocked by the same MovementDirection.%s"),
			*UEnum::GetDisplayValueAsText(MovementDirection).ToString()
			);

		return;
	}
#endif

	// Cache the last direction data
	bIsCachedMovementState = true;
	CachedInputRotation = LastInputRotation;
	CachedInputDirection = LastInputDirection;
	CachedMovementRotation = LastMovementRotation;
	CachedMovementDirection = LastMovementDirection;
	CachedMovementCardinalDirection = LastMovementCardinalDirection;

	LastInputRotation = InputRotation;
	LastInputDirection = InputDirection;
	LastMovementRotation = MovementRotation;
	LastMovementDirection = MovementDirection;
	LastMovementCardinalDirection = MovementCardinalDirection;

	// Cache current direction data
	InputDirection = InInputDirection;
	InputRotation = InInputRotation;
	MovementDirection = theMovementDirection;
	MovementCardinalDirection = UVMM_Library::ConvertToCardinalDirection(theMovementDirection);

#if 0
	// If is velocity rotation, we always use forward direction animation
	if (true && MovementCardinalDirection != ECardinalDirection::MAX)
	{
		MovementCardinalDirection = ECardinalDirection::Forward;
	}
#endif

	// Determine
	switch (theMovementDirection)
	{
	case EAngleDirection::ForwardLF:
	case EAngleDirection::ForwardRF:
		MovementRotation.Yaw = 0.f;
		break;

	case EAngleDirection::ForwardLeft:
		MovementRotation.Yaw = -45.f;
		break;
	case EAngleDirection::ForwardRight:
		MovementRotation.Yaw = 45.f;
		break;
	case EAngleDirection::Left:
		MovementRotation.Yaw = -90.f;
		break;
	case EAngleDirection::Right:
		MovementRotation.Yaw = 90.f;
		break;
	case EAngleDirection::BackwardLeft:
		MovementRotation.Yaw = -135.f;
		break;
	case EAngleDirection::BackwardRight:
		MovementRotation.Yaw = 135.f;
		break;
	case EAngleDirection::BackwardLF:
		MovementRotation.Yaw = -180.f;
		break;
	case EAngleDirection::BackwardRF:
		MovementRotation.Yaw = 180.f;
		break;
	}

	// On movement input changed
	SetMovementInput(theMovementDirection != EAngleDirection::MAX);

	// Apply cached movement direction
	ResponseMovementDirectionChanged();
	bIsCachedMovementState = false;
	NEON_UE_LOG(GetCharacterOwner(), LogNeonVMM, Verbose, TEXT("Onwer:%s,MovementRotation : %s -> %s "),
		*GetCharacterOwner()->GetName(),
		*(LastMovementRotation).ToString(),
		*(MovementRotation).ToString()
	);
}

void UNeonCharacterMovementComponentBase::ResponseMovementAbilityInput(bool InTrigger)
{
	// Response delegate callback
	if (MovementAbilityDelegate.IsBound())
	{
		MovementAbilityDelegate.Broadcast(this, InTrigger);
	}
}


static TAutoConsoleVariable<float> CVar_StaticAnimatedSpeed(TEXT("a.MovementComponent.StaticAnimatedSpeed"), 0.f, TEXT(""));

void UNeonCharacterMovementComponentBase::ApplyAirControl(float InDeltaSeconds, const ANeonCharacterBase* NeonCharacterBase, const FVector& InRawVector)
{
	if (!NeonCharacterBase || !JumpDataAsset)
	{
		return;
	}

	if (MovementMode == MOVE_Jumping || MovementMode == MOVE_Falling)
	{
		FVector2D Input2D = NeonCharacterBase->GetLastInputMove();
		const FRotator ControlRotation = CharacterOwner->GetControlRotation();
		const FRotator YawRotation(0, ControlRotation.Yaw, 0);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		FVector PlayerInput = (ForwardDirection * Input2D.Y + RightDirection * Input2D.X).GetSafeNormal();

		if (!PlayerInput.IsNearlyZero())
		{
			FVector CurrentAirControlAcceleration = PlayerInput.GetSafeNormal() * JumpDataAsset->AirControlAcceleration * InDeltaSeconds;
			AdditionalAirVelocity += CurrentAirControlAcceleration;
			AdditionalAirVelocity = AdditionalAirVelocity.GetClampedToMaxSize(JumpDataAsset->MaxAirControlSpeed);

			if (FMath::IsNearlyZero(InRawVector.X, 0.01f) && FMath::IsNearlyZero(InRawVector.Y, 0.01f))
			{
				// 检查与角色当前朝向的角度
				float AngleWithForward = FMath::Acos(FVector::DotProduct(AdditionalAirVelocity.GetSafeNormal(), CharacterOwner->GetActorForwardVector()));
				// 将配置的度数转换为弧度
				float RotationThresholdInRadians = FMath::DegreesToRadians(JumpDataAsset->RotationThresholdInAir);
				if (AngleWithForward > RotationThresholdInRadians)
				{
					AdditionalAirVelocity = FVector::ZeroVector;
				}
			}
			else
			{
				FVector RawNormal = InRawVector.GetSafeNormal();
    
				// 将AdditionalAirVelocity分解为平行和垂直于原始向量的分量
				float ParallelMagnitude = FVector::DotProduct(AdditionalAirVelocity, RawNormal);
				FVector ParallelComponent = ParallelMagnitude * RawNormal;
				FVector PerpendicularComponent = AdditionalAirVelocity - ParallelComponent;

				// 检查合成向量是否会导致反向移动
				FVector CombinedVector = InRawVector + AdditionalAirVelocity;
				if (FVector::DotProduct(CombinedVector, InRawVector) < 0)
				{
					// 如果合成向量会导致反向移动，将平行分量调整为使结果恰好为零
					ParallelComponent = -InRawVector;
					AdditionalAirVelocity = ParallelComponent + PerpendicularComponent;
				}

				// 检查新向量与原始向量之间的角度
				FVector NewDirection = (InRawVector + AdditionalAirVelocity).GetSafeNormal();
				float AngleWithRaw = FMath::Acos(FVector::DotProduct(NewDirection, RawNormal));
				if (AngleWithRaw > PI / 2) // 90度
				{
					// 如果角度大于90度，将平行分量调整为使结果恰好为零
					ParallelComponent = -InRawVector;
					AdditionalAirVelocity = ParallelComponent + PerpendicularComponent;
				}
			}

			AddInputVector(AdditionalAirVelocity, true);
		}
		else
		{
			float DecelerationAmount = JumpDataAsset->AirControlDeceleration * InDeltaSeconds;
			if (AdditionalAirVelocity.SizeSquared() > DecelerationAmount * DecelerationAmount)
			{
				AdditionalAirVelocity -= AdditionalAirVelocity.GetSafeNormal() * DecelerationAmount;
				AddInputVector(AdditionalAirVelocity, true);
			}
			else
			{
				AdditionalAirVelocity = FVector::ZeroVector;
			}
		}
	}
	else
	{
		AdditionalAirVelocity = FVector::ZeroVector;
	}
}

void UNeonCharacterMovementComponentBase::SetRootMotionParams(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams)
{
	if (IsBlockRootMotion())
	{
		return;
	}

    if (!ValidateParameters(InDeltaSeconds))
    {
        return;
    }
	
	if (CharacterOwner->IsLocallyControlled())
	{
		ProcessRootMotionRotation(InDeltaSeconds, InRootMotionParams);
		FVector rawInputVector = ProcessRootMotionTranslation(InDeltaSeconds, InRootMotionParams);
		ApplyAirControl(InDeltaSeconds, CharacterBase, rawInputVector);
		PerformCharacterMovement(InDeltaSeconds);
	}
	else if(IsEnableClientPredictMove())
	{
		//@FZJ:完全主控的客户端的预测逻辑，主要是记录动画速度,为怪物使用
		ProcessRootMotionRotation(InDeltaSeconds, InRootMotionParams);
		FVector rawInputVector = ProcessRootMotionTranslation(InDeltaSeconds, InRootMotionParams);
		//PerformCharacterMovement(InDeltaSeconds);
	}

}


void UNeonCharacterMovementComponentBase::SimulateMovement(float DeltaTime)
{

	if (bIsEnableClientPredictMove)
	{
		if (!LastRootMotionVelocity.IsNearlyZero())
		{
			Velocity = LastRootMotionVelocity;
		}
	}

	Super::SimulateMovement(DeltaTime);
}


bool UNeonCharacterMovementComponentBase::ValidateParameters(float InDeltaSeconds)
{
    ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(CharacterOwner);
    if (!NeonCharacterBase || InDeltaSeconds <= 0.f)
    {
        return false;
    }
    return true;
}

void UNeonCharacterMovementComponentBase::ProcessRootMotionRotation(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams)
{
	// 倒地不能旋转,这里没有写CanPerformRotation里面，因为松开按键的时候不知道什么原因会走这个函数里的上面的分支
	if (CharacterBase && CharacterBase->IsDowned())
	{
		return;
	}
    const FRotator LocalRootMotionRotation = InRootMotionParams.GetRootMotionTransform().Rotator();
    bool bHasRootMotionRotation = !LocalRootMotionRotation.IsNearlyZero(0.001f);

    const FTransform WorldSpaceRootMotionTransform = CharacterOwner->GetMesh()->ConvertLocalRootMotionToWorld(InRootMotionParams.GetRootMotionTransform());
    InRootMotionParams.Set(WorldSpaceRootMotionTransform);

    if (bHasRootMotionRotation)
    {
        const FRotator WorldRootMotionRotation = InRootMotionParams.GetRootMotionTransform().Rotator();
    	AddCharacterRotation(FQuat(WorldRootMotionRotation));
    }
    else
    {
        PhysicsLocallyRotation(InDeltaSeconds);
    }
}

FVector UNeonCharacterMovementComponentBase::ProcessRootMotionTranslation(float InDeltaSeconds, FRootMotionMovementParams& InRootMotionParams)
{
    const FVector theMotionTranslation = InRootMotionParams.GetRootMotionTransform().GetTranslation();
    FVector rawInputVector = FVector::ZeroVector;

	// 倒地不再有水平位移
    if (CharacterBase && CharacterBase->IsDowned())
    {
	    return rawInputVector;
    }
	
    if (!theMotionTranslation.IsNearlyZero())
    {
        rawInputVector = ProcessNonZeroTranslation(InDeltaSeconds, theMotionTranslation);
    }
    else
    {
        rawInputVector = ProcessZeroTranslation(InDeltaSeconds);
    }

    return rawInputVector;
}

FVector UNeonCharacterMovementComponentBase::ProcessNonZeroTranslation(float InDeltaSeconds, const FVector& theMotionTranslation)
{
    ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(CharacterOwner);
    FVector rawRootMotionInputVector = FVector::ZeroVector;

    FVector theRootMotionVelocity = theMotionTranslation / InDeltaSeconds;

	if (NeonCharacterBase->GetNeonCharacterState().bDive)
	{
		LastRootMotionVelocity = theRootMotionVelocity;

		if (IsEnableDiveGravity() 
			&& NeonCharacterBase->GetNeonCharacterState().DiveStep == (int)ECharacterDiveStep::Dive2Fall)
		{
			theRootMotionVelocity = GetDive2FallInheritVelocity();
		}
	}
	
    float AnimatedSpeed = CalculateAnimatedSpeed(theRootMotionVelocity, NeonCharacterBase);

    RootMotionTranslation = theMotionTranslation;
	
    if (GetCharacterOwner()->IsLocallyControlled())
    {
        rawRootMotionInputVector = ProcessLocalControlledInput(AnimatedSpeed, NeonCharacterBase, theMotionTranslation);
    }

    return rawRootMotionInputVector;
}

float UNeonCharacterMovementComponentBase::CalculateAnimatedSpeed(const FVector& RootMotionVelocity, ANeonCharacterBase* NeonCharacterBase)
{
    float AnimatedSpeed = RootMotionVelocity.Size2D();
    if (MovementMode == MOVE_Climbing || 
        NeonCharacterBase->GetNeonCharacterState().HasState(ENeonCharacterState::Dive) ||
        !IsMovingOnGround())
    {
        AnimatedSpeed = RootMotionVelocity.Size();
    }

    if (CVar_StaticAnimatedSpeed.GetValueOnAnyThread() > 0.f && !GetCharacterOwner()->IsPlayerControlled())
    {
        AnimatedSpeed = CVar_StaticAnimatedSpeed.GetValueOnAnyThread();
    }

    return AnimatedSpeed;
}

FVector UNeonCharacterMovementComponentBase::ProcessLocalControlledInput(float AnimatedSpeed, ANeonCharacterBase* NeonCharacterBase, const FVector& MotionTranslation)
{
    const float MaxSpeed = GetMaxSpeed();
    float theAxisValue = CalculateAxisValue(AnimatedSpeed, MaxSpeed);
    
	/*
    if (NeonCharacterBase->GetNeonCharacterState().bDive && 
        (IsEnableDiveGravity() && NeonCharacterBase->GetNeonCharacterState().DiveStep == (int)ECharacterDiveStep::Dive2Fall))
    {
        const FVector InputVector = DiveInputDir * theAxisValue;
        AddInputVector(InputVector, true);
        return InputVector;
    }
    else
	*/
    {
        const FVector InputVector = MotionTranslation.GetSafeNormal() * theAxisValue;
        AddInputVector(InputVector, true);
        return InputVector;
    }
}

FVector UNeonCharacterMovementComponentBase::ProcessZeroTranslation(float InDeltaSeconds)
{
    ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(CharacterOwner);
    if (GetCharacterOwner()->IsLocallyControlled() &&
        NeonCharacterBase->GetNeonCharacterState().bDive && 
        (IsEnableDiveGravity() && NeonCharacterBase->GetNeonCharacterState().DiveStep == (int)ECharacterDiveStep::Dive2Fall))
    {
		FVector MotionTranslation = GetDive2FallInheritVelocity()* InDeltaSeconds;
        float AnimatedSpeed = GetDive2FallInheritVelocity().Size();
        float theAxisValue = CalculateAxisValue(AnimatedSpeed, GetMaxSpeed());

        const FVector InputVector = MotionTranslation.GetSafeNormal() * theAxisValue;
        AddInputVector(InputVector, true);
        return InputVector;
    }
    
    RootMotionTranslation.Reset();
    return FVector::ZeroVector;
}

float UNeonCharacterMovementComponentBase::CalculateAxisValue(float AnimatedSpeed, float MaxSpeed)
{
    if (GMMaxSpeed <= 0.0001f)
    {
        return MaxSpeed > 0.f ? (AnimatedSpeed / MaxSpeed) : 0.f;
    }
    return GMMaxSpeed;
}

void UNeonCharacterMovementComponentBase::PerformCharacterMovement(float InDeltaSeconds)
{
    FVector InputVector = ConsumeInputVector();
    ControlledCharacterMove(InputVector, InDeltaSeconds);

    if (IsListenServerAutonomousProxy())
    {
        ServerAutonomousProxyTick(InDeltaSeconds);
    }
}

bool UNeonCharacterMovementComponentBase::IsListenServerAutonomousProxy() const
{
    return GetCharacterOwner()->IsLocallyControlled() 
        && (GetCharacterOwner()->GetRemoteRole() == ROLE_AutonomousProxy);
}

void UNeonCharacterMovementComponentBase::ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds)
{
	if (MovementMode == MOVE_Custom && CustomMovementMode == CMOVE_Skill)
	{
		Acceleration = InputVector;
		AnalogInputModifier = ComputeAnalogInputModifier();

		if (CharacterOwner->GetLocalRole() == ROLE_Authority)
		{
			PerformMovement(DeltaSeconds);
		}
		else if (CharacterOwner->GetLocalRole() == ROLE_AutonomousProxy && IsNetMode(NM_Client))
		{
			ReplicateMoveToServer(DeltaSeconds, Acceleration);
		}
		return;
	}
	Super::ControlledCharacterMove(InputVector, DeltaSeconds);
}

FRotator UNeonCharacterMovementComponentBase::GetAdjustMovementRotation() const
{
	// If is velocity rotation mode, we use movement rotation
	if (CharacterBase->IsPivotalRotationMode4GameplayTag())
	{
		return GetMovementRotation();
	}

	// Choose movement direction
	switch (MovementDirection)
	{
	case EAngleDirection::ForwardLeft:
		return FRotator(0.f, -45.f, 0.f);

	case EAngleDirection::ForwardRight:
		return FRotator(0.f, 45.f, 0.f);

	case EAngleDirection::BackwardLeft:
		return FRotator(0.f, 45.f, 0.f);

	case EAngleDirection::BackwardRight:
		return FRotator(0.f, -45.f, 0.f);
	}

	// INVALID
	return FRotator::ZeroRotator;
}

ECardinalDirection UNeonCharacterMovementComponentBase::GetAdjustMovementCardinalDirection() const
{
	return (HasPlayerInput() && CharacterBase->IsPivotalRotationMode4GameplayTag()) ? ECardinalDirection::Forward : GetMovementCardinalDirection();
}

ECardinalDirection UNeonCharacterMovementComponentBase::GetAdjustLastMovementCardinalDirection() const
{
	return (CharacterBase->IsPivotalRotationMode4GameplayTag()) ? ECardinalDirection::Forward : GetLastMovementCardinalDirection();
}

FRotator UNeonCharacterMovementComponentBase::GetDesiredInputDirection() const
{
	// Define the default foot direction type
	EAngleDirection theFootDirection = EAngleDirection::MAX;

	// Check the avatar actor is valid
	if (!CharacterBase)
	{
		return FRotator::ZeroRotator;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	CharacterBase->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = CharacterBase->GetActorRotation();

	// Get the input rotation
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (CharacterBase->IsPivotalRotationMode4GameplayTag())
	{
		theInputRotation = GetAdjustMovementRotation();
	}

	FRotator theLocalViewRotation = theEyeRot - theAvatarRotation;
	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	// Calculate the start direction type
	theFootDirection = UVMM_Library::GetAngleDirectionType(theDesiredInputRotation.Yaw);

	// Return the result
	FRotator WorldRotation = UKismetMathLibrary::ComposeRotators(theEyeRot, theInputRotation);
	WorldRotation.Roll = 0.f;
	WorldRotation.Pitch = 0.f;
	return WorldRotation;
}

#pragma endregion


#pragma region Blueprint Function
void UNeonCharacterMovementComponentBase::StartMovement(EInputDirection InInputDirection)
{
	if (AController* MyController = GetController())
	{
		if (MyController->IsMoveInputIgnored())
		{
			return;
		}
	}

	ResponseInputDirection(InInputDirection, MovementRotation);
}


void UNeonCharacterMovementComponentBase::StopMovement()
{
	ResponseInputDirection(EInputDirection::MAX, MovementRotation);
}

void UNeonCharacterMovementComponentBase::ForceStopMovement()
{
	// 设置为没有输入状态
	SetMovementInput(false);

	// 清空当前移动方向
	InputDirection = EInputDirection::MAX;
	MovementDirection = EAngleDirection::MAX;
	MovementCardinalDirection = ECardinalDirection::MAX;

	// 清空当前旋转
	InputRotation = FRotator::ZeroRotator;
	MovementRotation = FRotator::ZeroRotator;

	// 可选：清空加速度和速度（如果需要立即停止物理运动）
	Acceleration = FVector::ZeroVector;
	Velocity = FVector::ZeroVector;

	// 立即停止物理运动
	StopMovementImmediately();
	
	// 清空输入向量
	ConsumeInputVector();

	// 触发方向改变回调，For VMM 状态更换
	ResponseMovementDirectionChanged();
}

void UNeonCharacterMovementComponentBase::LockMovement(bool bLock)
{
	if (AController* MyController = GetController())
	{
		MyController->SetIgnoreMoveInput(bLock);
	}

	if (bLock)
	{
		StopMovement();
	}
}

#pragma endregion

#pragma region RMS
bool UNeonCharacterMovementComponentBase::HasAnimRootMotion() const
{
	return !IsRMSPriority() && RootMotionParams.bHasRootMotion;
}

bool UNeonCharacterMovementComponentBase::IsRMSPriority() const
{
	return bRMSPriority;
}

void UNeonCharacterMovementComponentBase::SetRMSPriority(bool bNewRMSPriority, bool bClearRM)
{
	bRMSPriority = bNewRMSPriority;
	if (bClearRM)
	{
		RootMotionParams.Clear();
		RootMotionParams.Set(FTransform());
		RootMotionParams.Clear();
	}
}

#pragma endregion

UPhysicalMaterial* UNeonCharacterMovementComponentBase::GetCurrentPhysicsMaterial()
{
	// 场景中有一些SM没有碰撞，因此必须用射线检测才能正确返回物理材质
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NeonFootstepTrace), false, CharacterOwner);
    
	// 一些SM为单面模型
	Params.bTraceComplex = true; 
	Params.bReturnPhysicalMaterial = true;
	
	const float TraceDist = MaxStepHeight + 50.0f;
	const FVector Start = CharacterOwner->GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + TraceDist);

	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return  Hit.PhysMaterial.Get();
	}

	return nullptr;
}

void UNeonCharacterMovementComponentBase::PhysSkill(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME || CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}
	
	const FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FQuat PawnRotation = UpdatedComponent->GetComponentQuat();
	bJustTeleported = false;

	RestorePreAdditiveRootMotionVelocity();
	Velocity += Acceleration * deltaTime;
	//Velocity = Velocity.GetClampedToMaxSize(GetMaxSpeed());
	//NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("superJump:%llu Acc:%s，%s"),GFrameNumber,*Acceleration.ToString(),*Velocity.ToString());
	
	ApplyRootMotionToVelocity(deltaTime);
	
	const FVector Adjusted = Velocity * deltaTime;
	FHitResult Hit(1.f);
	
	SafeMoveUpdatedComponent(Adjusted, PawnRotation, true, Hit);

	if (Hit.Time < 1.f)
	{
		HandleImpact(Hit, deltaTime, Adjusted);
		SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
	}

	if (!bJustTeleported && !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
	}
}

#pragma region Jump
void UNeonCharacterMovementComponentBase::InitializeJumpMontage(UAnimMontage* JumpMontage)
{
	if (!JumpMontage)
	{
		return;
	}

	CurrentJumpMontage = JumpMontage;
	CurrentMontageTime = 0.f;
	
	if (ULyraAbilitySystemComponent* AbilityComp = Cast<ULyraAbilitySystemComponent>(CharacterBase->GetAbilitySystemComponent()))
	{
		const FLocomotionMontageReplicatedInfo& MontageInfo = AbilityComp->LocallyLocomotionMontageInfo;
		if (const FLocomotionParams* Params = MontageInfo.GetLocomotionParams())
		{
			if (const FLocomotionJumpParam* JumpParam = Params->GetCustomParam<FLocomotionJumpParam>())
			{
				CurrentAnalysis = JumpParam->JumpAnalysis;
				NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Using baked jump data for montage: %s (Pre: %.3f, Launch: %.3f, Fall: %.3f)"),
				       *GetNameSafe(JumpMontage),
				       CurrentAnalysis.PreLaunchEndTime,
				       CurrentAnalysis.LaunchEndTime,
				       CurrentAnalysis.FallingEndTime);
				return;
			}
		}
	}

	NEON_UE_LOG(this, LogNeonCMC, Error, TEXT("No baked jump data found for montage: %s"), *GetNameSafe(JumpMontage));
}

void UNeonCharacterMovementComponentBase::ClearJumpState()
{
	CurrentJumpMontage = nullptr;
	CurrentMontageTime = 0.f;
	JumpStartFrame = 0;
	CurrentJumpStage = EJumpStage::MAX;
}

void UNeonCharacterMovementComponentBase::PredictLanding()
{
	if (!bHasBroadcastPredictLanding && Velocity.SizeSquared() > KINDA_SMALL_NUMBER)
	{
		const float CapsuleRadius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float CapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

		FVector Start = UpdatedComponent->GetComponentLocation();

		FVector PredictedEnd = Start + Velocity * PredictionTime;

		TArray<AActor*> ActorsToIgnore;
		ActorsToIgnore.Add(CharacterOwner);

		ETraceTypeQuery TraceType = UEngineTypes::ConvertToTraceType(ECC_Visibility);

		FHitResult PredictHit;
		
		bool bHit = UKismetSystemLibrary::CapsuleTraceSingle(
			this,
			Start,
			PredictedEnd,
			CapsuleRadius,
			CapsuleHalfHeight,
			TraceType,
			false,
			ActorsToIgnore,
			EDrawDebugTrace::None,
			PredictHit,
			true,
			FLinearColor::Green,
			FLinearColor::Red,
			3.0f
		);

		if (bHit && IsValidLandingSpot(PredictHit.Location, PredictHit))
		{
#if ENABLE_DRAW_DEBUG
			if (bDrawPredictLanding)
			{
				FVector DebugPoint1 = FVector(Start.X, Start.Y, Start.Z - CapsuleHalfHeight);
				FVector DebugPoint2 = FVector(PredictedEnd.X, PredictedEnd.Y, PredictedEnd.Z - CapsuleHalfHeight);
				FVector DebugPoint3 = FVector(PredictHit.Location.X, PredictHit.Location.Y, PredictHit.Location.Z - CapsuleHalfHeight);
				const float DrawDuration = 3.0f;
				DrawDebugSphere(GetWorld(), DebugPoint1, 10.f, 12, FColor::Green, false, DrawDuration);
				DrawDebugSphere(GetWorld(), DebugPoint2, 10.f, 12, FColor::Blue, false, DrawDuration);
				DrawDebugLine(GetWorld(), DebugPoint1, DebugPoint2, FColor::Yellow, false, DrawDuration, 0, 2.0f);
				DrawDebugSphere(GetWorld(), DebugPoint3, 15.f, 12, FColor::Red, false, DrawDuration);
			}
#endif

			NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("预测落地检测有效，尝试响应移动跳跃落地逻辑"));
			RecordJumpLandLocation();
			PredictLandingDelegate.Broadcast(PredictHit);
			bHasBroadcastPredictLanding = true;
		}
	}
}

void UNeonCharacterMovementComponentBase::PhysFalling(float deltaTime, int32 Iterations)
{
	SCOPE_CYCLE_COUNTER(STAT_NeonCharPhysFalling);

	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	const FVector FallAcceleration = ProjectToGravityFloor(Acceleration);
	const bool bHasLimitedAirControl = ShouldLimitAirControl(deltaTime, FallAcceleration);

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(CharacterBase->GetAbilitySystemComponent());

	bool bValidDirectInput = false;
	if (HasValidPlayerInput())
	{
		FVector2D Value = CharacterBase->GetLastInputMove();
		double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);
		EInputDirection TmpInputDirection = UVMM_Library::GetInputDirectionType(InAngle, 22.5f);
		const EAngleDirection TmpAngleDirection = UVMM_Library::ConvertToAngleDirection(TmpInputDirection, GetMovementRotation());

		if (EAngleDirection::ForwardLF == TmpAngleDirection
			|| EAngleDirection::ForwardRF == TmpAngleDirection
			|| EAngleDirection::ForwardLeft == TmpAngleDirection
			|| EAngleDirection::ForwardRight == TmpAngleDirection)
		{
			bValidDirectInput = true;
		}
	}

	float remainingTime = deltaTime;
	while ((remainingTime >= MIN_TICK_TIME) && (Iterations < MaxSimulationIterations))
	{
		if (nullptr != LyraAbilitySystemComponent && bValidDirectInput && LyraAbilitySystemComponent->FallingCheckObstacleCrossing(false))
		{
			return;
		}

		Iterations++;
		float timeTick = GetSimulationTimeStep(remainingTime, Iterations);
		remainingTime -= timeTick;

		const FVector OldLocation = UpdatedComponent->GetComponentLocation();
		const FQuat PawnRotation = UpdatedComponent->GetComponentQuat();
		bJustTeleported = false;

		const FVector OldVelocityWithRootMotion = Velocity;

		RestorePreAdditiveRootMotionVelocity();

		const FVector OldVelocity = Velocity;

		// Apply input
		const float MaxDecel = GetMaxBrakingDeceleration();
		if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
		{
			// Compute Velocity
			{
				// Acceleration = FallAcceleration for CalcVelocity(), but we restore it after using it.
				TGuardValue<FVector> RestoreAcceleration(Acceleration, FallAcceleration);
				if (HasCustomGravity())
				{
					Velocity = ProjectToGravityFloor(Velocity);
					const FVector GravityRelativeOffset = OldVelocity - Velocity;
					CalcVelocity(timeTick, FallingLateralFriction, false, MaxDecel);
					Velocity += GravityRelativeOffset;
				}
				else
				{
					Velocity.Z = 0.f;
					CalcVelocity(timeTick, FallingLateralFriction, false, MaxDecel);
					Velocity.Z = OldVelocity.Z;
				}
			}
		}

		// Compute current gravity
		const FVector Gravity = -GetGravityDirection() * GetGravityZ();
		float GravityTime = timeTick;

		// If jump is providing force, gravity may be affected.
		bool bEndingJumpForce = false;
		if (CharacterOwner->JumpForceTimeRemaining > 0.0f)
		{
			// Consume some of the force time. Only the remaining time (if any) is affected by gravity when bApplyGravityWhileJumping=false.
			const float JumpForceTime = FMath::Min(CharacterOwner->JumpForceTimeRemaining, timeTick);
			GravityTime = bApplyGravityWhileJumping ? timeTick : FMath::Max(0.0f, timeTick - JumpForceTime);

			// Update Character state
			CharacterOwner->JumpForceTimeRemaining -= JumpForceTime;
			if (CharacterOwner->JumpForceTimeRemaining <= 0.0f)
			{
				CharacterOwner->ResetJumpState();
				bEndingJumpForce = true;
			}
		}

		// Apply gravity
		Velocity = NewFallVelocity(Velocity, Gravity, GravityTime);

		//UE_LOG(LogCharacterMovement, Log, TEXT("dt=(%.6f) OldLocation=(%s) OldVelocity=(%s) OldVelocityWithRootMotion=(%s) NewVelocity=(%s)"), timeTick, *(UpdatedComponent->GetComponentLocation()).ToString(), *OldVelocity.ToString(), *OldVelocityWithRootMotion.ToString(), *Velocity.ToString());
		ApplyRootMotionToVelocity(timeTick);
		DecayFormerBaseVelocity(timeTick);

		// See if we need to sub-step to exactly reach the apex. This is important for avoiding "cutting off the top" of the trajectory as framerate varies.
		const FVector::FReal GravityRelativeOldVelocityWithRootMotionZ = GetGravitySpaceZ(OldVelocityWithRootMotion);
		if (CharacterMovementCVars::ForceJumpPeakSubstep && GravityRelativeOldVelocityWithRootMotionZ > 0.f && GetGravitySpaceZ(Velocity) <= 0.f && NumJumpApexAttempts < MaxJumpApexAttemptsPerSimulation)
		{
			const FVector DerivedAccel = (Velocity - OldVelocityWithRootMotion) / timeTick;
			const FVector::FReal GravityRelativeDerivedAccelZ = GetGravitySpaceZ(DerivedAccel);
			if (!FMath::IsNearlyZero(GravityRelativeDerivedAccelZ))
			{
				const float TimeToApex = -GravityRelativeOldVelocityWithRootMotionZ / GravityRelativeDerivedAccelZ;

				// The time-to-apex calculation should be precise, and we want to avoid adding a substep when we are basically already at the apex from the previous iteration's work.
				const float ApexTimeMinimum = 0.0001f;
				if (TimeToApex >= ApexTimeMinimum && TimeToApex < timeTick)
				{
					const FVector ApexVelocity = OldVelocityWithRootMotion + (DerivedAccel * TimeToApex);
					if (HasCustomGravity())
					{
						Velocity = ProjectToGravityFloor(ApexVelocity); // Should be nearly zero anyway, but this makes apex notifications consistent.
					}
					else
					{
						Velocity = ApexVelocity;
						Velocity.Z = 0.f; // Should be nearly zero anyway, but this makes apex notifications consistent.
					}

					// We only want to move the amount of time it takes to reach the apex, and refund the unused time for next iteration.
					const float TimeToRefund = (timeTick - TimeToApex);

					remainingTime += TimeToRefund;
					timeTick = TimeToApex;
					Iterations--;
					NumJumpApexAttempts++;

					// Refund time to any active Root Motion Sources as well
					for (TSharedPtr<FRootMotionSource> RootMotionSource : CurrentRootMotion.RootMotionSources)
					{
						const float RewoundRMSTime = FMath::Max(0.0f, RootMotionSource->GetTime() - TimeToRefund);
						RootMotionSource->SetTime(RewoundRMSTime);
					}
				}
			}
		}

		if (bNotifyApex && (GetGravitySpaceZ(Velocity) < 0.f))
		{
			// Just passed jump apex since now going down
			bNotifyApex = false;
			NotifyJumpApex();
		}
		
		Velocity = Velocity.GetClampedToMaxSize(GetMaxSpeed());

		// Compute change in position (using midpoint integration method).
		FVector Adjusted = 0.5f * (OldVelocityWithRootMotion + Velocity) * timeTick;

		// Special handling if ending the jump force where we didn't apply gravity during the jump.
		if (bEndingJumpForce && !bApplyGravityWhileJumping)
		{
			// We had a portion of the time at constant speed then a portion with acceleration due to gravity.
			// Account for that here with a more correct change in position.
			const float NonGravityTime = FMath::Max(0.f, timeTick - GravityTime);
			Adjusted = (OldVelocityWithRootMotion * NonGravityTime) + (0.5f * (OldVelocityWithRootMotion + Velocity) * GravityTime);
		}

		PredictLanding();
		
		// Move
		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(Adjusted, PawnRotation, true, Hit);

		if (!HasValidData())
		{
			return;
		}

		float LastMoveTimeSlice = timeTick;
		float subTimeTickRemaining = timeTick * (1.f - Hit.Time);

		if (IsSwimming()) //just entered water
		{
			remainingTime += subTimeTickRemaining;
			StartSwimming(OldLocation, OldVelocity, timeTick, remainingTime, Iterations);
			return;
		}
		else if (Hit.bBlockingHit)
		{
			if (IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit))
			{
				remainingTime += subTimeTickRemaining;
				ProcessLanded(Hit, remainingTime, Iterations);
				return;
			}
			else
			{
				// Compute impact deflection based on final velocity, not integration step.
				// This allows us to compute a new velocity from the deflected vector, and ensures the full gravity effect is included in the slide result.
				Adjusted = Velocity * timeTick;

				// See if we can convert a normally invalid landing spot (based on the hit result) to a usable one.
				if (!Hit.bStartPenetrating && ShouldCheckForValidLandingSpot(timeTick, Adjusted, Hit))
				{
					const FVector PawnLocation = UpdatedComponent->GetComponentLocation();
					FFindFloorResult FloorResult;
					FindFloor(PawnLocation, FloorResult, false);

					// Note that we only care about capsule sweep floor results, since the line trace may detect a lower walkable surface that our falling capsule wouldn't actually reach yet.
					if (!FloorResult.bLineTrace && FloorResult.IsWalkableFloor() && IsValidLandingSpot(PawnLocation, FloorResult.HitResult))
					{
						remainingTime += subTimeTickRemaining;
						ProcessLanded(FloorResult.HitResult, remainingTime, Iterations);
						return;
					}
				}

				HandleImpact(Hit, LastMoveTimeSlice, Adjusted);

				// If we've changed physics mode, abort.
				if (!HasValidData() || !IsFalling())
				{
					return;
				}

				// Limit air control based on what we hit.
				// We moved to the impact point using air control, but may want to deflect from there based on a limited air control acceleration.
				FVector VelocityNoAirControl = OldVelocity;
				FVector AirControlAccel = Acceleration;
				if (bHasLimitedAirControl)
				{
					// Compute VelocityNoAirControl
					{
						// Find velocity *without* acceleration.
						TGuardValue<FVector> RestoreAcceleration(Acceleration, FVector::ZeroVector);
						TGuardValue<FVector> RestoreVelocity(Velocity, OldVelocity);
						if (HasCustomGravity())
						{
							Velocity = ProjectToGravityFloor(Velocity);
							const FVector GravityRelativeOffset = OldVelocity - Velocity;
							CalcVelocity(timeTick, FallingLateralFriction, false, MaxDecel);
							VelocityNoAirControl = Velocity + GravityRelativeOffset;
						}
						else
						{
							Velocity.Z = 0.f;
							CalcVelocity(timeTick, FallingLateralFriction, false, MaxDecel);
							VelocityNoAirControl = FVector(Velocity.X, Velocity.Y, OldVelocity.Z);
						}

						VelocityNoAirControl = NewFallVelocity(VelocityNoAirControl, Gravity, GravityTime);
					}

					const bool bCheckLandingSpot = false; // we already checked above.
					AirControlAccel = (Velocity - VelocityNoAirControl) / timeTick;
					const FVector AirControlDeltaV = LimitAirControl(LastMoveTimeSlice, AirControlAccel, Hit, bCheckLandingSpot) * LastMoveTimeSlice;
					Adjusted = (VelocityNoAirControl + AirControlDeltaV) * LastMoveTimeSlice;
				}

				const FVector OldHitNormal = Hit.Normal;
				const FVector OldHitImpactNormal = Hit.ImpactNormal;
				FVector Delta = ComputeSlideVector(Adjusted, 1.f - Hit.Time, OldHitNormal, Hit);

				// Compute velocity after deflection (only gravity component for RootMotion)
				const UPrimitiveComponent* HitComponent = Hit.GetComponent();
				if (CharacterMovementCVars::UseTargetVelocityOnImpact && !Velocity.IsNearlyZero() && MovementBaseUtility::IsSimulatedBase(HitComponent))
				{
					const FVector ContactVelocity = MovementBaseUtility::GetMovementBaseVelocity(HitComponent, NAME_None) + MovementBaseUtility::GetMovementBaseTangentialVelocity(HitComponent, NAME_None, Hit.ImpactPoint);
					const FVector NewVelocity = Velocity - Hit.ImpactNormal * FVector::DotProduct(Velocity - ContactVelocity, Hit.ImpactNormal);
					Velocity = HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocityWithIgnoreZAccumulate() ? ProjectToGravityFloor(Velocity) + GetGravitySpaceComponentZ(NewVelocity) : NewVelocity;
				}
				else if (subTimeTickRemaining > UE_KINDA_SMALL_NUMBER && !bJustTeleported)
				{
					const FVector NewVelocity = (Delta / subTimeTickRemaining);
					Velocity = HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocityWithIgnoreZAccumulate() ? ProjectToGravityFloor(Velocity) + GetGravitySpaceComponentZ(NewVelocity) : NewVelocity;
				}

				if (subTimeTickRemaining > UE_KINDA_SMALL_NUMBER && (Delta | Adjusted) > 0.f)
				{
					// Move in deflected direction.
					SafeMoveUpdatedComponent(Delta, PawnRotation, true, Hit);

					if (Hit.bBlockingHit)
					{
						// hit second wall
						LastMoveTimeSlice = subTimeTickRemaining;
						subTimeTickRemaining = subTimeTickRemaining * (1.f - Hit.Time);

						if (IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit))
						{
							remainingTime += subTimeTickRemaining;
							ProcessLanded(Hit, remainingTime, Iterations);
							return;
						}

						HandleImpact(Hit, LastMoveTimeSlice, Delta);

						// If we've changed physics mode, abort.
						if (!HasValidData() || !IsFalling())
						{
							return;
						}

						// Act as if there was no air control on the last move when computing new deflection.
						if (bHasLimitedAirControl && GetGravitySpaceZ(Hit.Normal) > CharacterMovementConstants::VERTICAL_SLOPE_NORMAL_Z)
						{
							const FVector LastMoveNoAirControl = VelocityNoAirControl * LastMoveTimeSlice;
							Delta = ComputeSlideVector(LastMoveNoAirControl, 1.f, OldHitNormal, Hit);
						}

						FVector PreTwoWallDelta = Delta;
						TwoWallAdjust(Delta, Hit, OldHitNormal);

						// Limit air control, but allow a slide along the second wall.
						if (bHasLimitedAirControl)
						{
							const bool bCheckLandingSpot = false; // we already checked above.
							const FVector AirControlDeltaV = LimitAirControl(subTimeTickRemaining, AirControlAccel, Hit, bCheckLandingSpot) * subTimeTickRemaining;

							// Only allow if not back in to first wall
							if (FVector::DotProduct(AirControlDeltaV, OldHitNormal) > 0.f)
							{
								Delta += (AirControlDeltaV * subTimeTickRemaining);
							}
						}

						// Compute velocity after deflection (only gravity component for RootMotion)
						if (subTimeTickRemaining > UE_KINDA_SMALL_NUMBER && !bJustTeleported)
						{
							const FVector NewVelocity = (Delta / subTimeTickRemaining);
							Velocity = HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocityWithIgnoreZAccumulate() ? ProjectToGravityFloor(Velocity) + GetGravitySpaceComponentZ(NewVelocity) : NewVelocity;
						}

						// bDitch=true means that pawn is straddling two slopes, neither of which it can stand on
						bool bDitch = ((GetGravitySpaceZ(OldHitImpactNormal) > 0.f) && (GetGravitySpaceZ(Hit.ImpactNormal) > 0.f) && (FMath::Abs(GetGravitySpaceZ(Delta)) <= UE_KINDA_SMALL_NUMBER) && ((Hit.ImpactNormal | OldHitImpactNormal) < 0.f));
						SafeMoveUpdatedComponent(Delta, PawnRotation, true, Hit);
						if (Hit.Time == 0.f)
						{
							// if we are stuck then try to side step
							FVector SideDelta = ProjectToGravityFloor(OldHitNormal + Hit.ImpactNormal).GetSafeNormal();
							if (SideDelta.IsNearlyZero())
							{
								if (HasCustomGravity())
								{
									const FVector GravityRelativeHitNormal = RotateWorldToGravity(OldHitNormal);
									SideDelta = RotateGravityToWorld(FVector(GravityRelativeHitNormal.Y, -GravityRelativeHitNormal.X, 0.f)).GetSafeNormal();
								}
								else
								{
									SideDelta = FVector(OldHitNormal.Y, -OldHitNormal.X, 0).GetSafeNormal();
								}
							}
							SafeMoveUpdatedComponent(SideDelta, PawnRotation, true, Hit);
						}

						if (bDitch || IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit) || Hit.Time == 0.f)
						{
							remainingTime = 0.f;
							ProcessLanded(Hit, remainingTime, Iterations);
							return;
						}
						else if (GetPerchRadiusThreshold() > 0.f && Hit.Time == 1.f && GetGravitySpaceZ(OldHitImpactNormal) >= GetWalkableFloorZ())
						{
							// We might be in a virtual 'ditch' within our perch radius. This is rare.
							const FVector PawnLocation = UpdatedComponent->GetComponentLocation();
							const float ZMovedDist = FMath::Abs(GetGravitySpaceZ(PawnLocation - OldLocation));
							const float MovedDist2D = ProjectToGravityFloor(PawnLocation - OldLocation).Size();
							if (ZMovedDist <= 0.2f * timeTick && MovedDist2D <= 4.f * timeTick)
							{
								FVector GravityRelativeVelocity = RotateWorldToGravity(Velocity);
								GravityRelativeVelocity.X += 0.25f * GetMaxSpeed() * (RandomStream.FRand() - 0.5f);
								GravityRelativeVelocity.Y += 0.25f * GetMaxSpeed() * (RandomStream.FRand() - 0.5f);
								GravityRelativeVelocity.Z = FMath::Max<float>(JumpZVelocity * 0.25f, 1.f);
								Velocity = RotateGravityToWorld(GravityRelativeVelocity);
								Delta = Velocity * timeTick;
								SafeMoveUpdatedComponent(Delta, PawnRotation, true, Hit);
							}
						}
					}
				}
			}
		}

		const FVector GravityProjectedVelocity = ProjectToGravityFloor(Velocity);
		if (GravityProjectedVelocity.SizeSquared() <= UE_KINDA_SMALL_NUMBER * 10.f)
		{
			Velocity = GetGravitySpaceComponentZ(Velocity);
		}
	}
}

void UNeonCharacterMovementComponentBase::ExitJumping(float deltaTime, int32 Iterations)
{
	FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, true, nullptr);
	if (IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), CurrentFloor.HitResult))
	{
		NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("NEON_MOVEMENT: %s Frame:%lld [1] About to call ProcessLanded in ExitJumping (will set to MOVE_Walking)"),
			   (GetOwnerRole() == ROLE_Authority) ? TEXT("Server") : TEXT("Client"),
			   GFrameCounter);
		ProcessLanded(CurrentFloor.HitResult, 0.f, Iterations);
		return;
	}
	else
	{
		SetMovementMode(MOVE_Falling);
		StartNewPhysics(0.f, Iterations);
		NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("NEON_MOVEMENT: %s Frame:%lld [2] SetMovementMode to MOVE_Falling in ExitJumping"),
			   (GetOwnerRole() == ROLE_Authority) ? TEXT("Server") : TEXT("Client"),
			   GFrameCounter);
		return;
	}
}

bool UNeonCharacterMovementComponentBase::UpdateJumpMontage(float deltaTime)
{
	if (UAnimInstance* AnimInstance = CharacterOwner->GetMesh()->GetAnimInstance())
	{
		if (FAnimMontageInstance* MontageInstance = AnimInstance->GetInstanceForMontage(CurrentJumpMontage))
		{
			if (JumpStartFrame == 0)
			{
				JumpStartFrame = GFrameCounter;
			}

			float CurrentMontagePosition = MontageInstance->GetPosition();
			if (CurrentMontagePosition - CurrentMontageTime < 0.0001f &&
				(GFrameCounter - JumpStartFrame) > MinJumpFrames)
			{
				ExitJumping(0.f, 0);
				return false;
			}
			CurrentMontageTime = CurrentMontagePosition;
			return true;
		}
	}

	ExitJumping(0.f, 0);
	return false;
}

void UNeonCharacterMovementComponentBase::UpdateJumpStage()
{
	if (CurrentMontageTime <= CurrentAnalysis.PreLaunchEndTime)
	{
		CurrentJumpStage = EJumpStage::PreJump;
	}
	else if (CurrentMontageTime <= CurrentAnalysis.LaunchEndTime)
	{
		CurrentJumpStage = EJumpStage::Rising;
	}
	else if (CurrentMontageTime <= CurrentAnalysis.FallingEndTime)
	{
		CurrentJumpStage = EJumpStage::Falling;
	}
	else
	{
		CurrentJumpStage = EJumpStage::Landed;
	}
}

bool UNeonCharacterMovementComponentBase::HandleFallingInputAndObstacle() const
{
	if (CurrentJumpStage != EJumpStage::Falling)
		return false;

	bool bValidDirectInput = false;
	if (HasValidPlayerInput())
	{
		FVector2D Value = CharacterBase->GetLastInputMove();
		double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);
		EInputDirection TmpInputDirection = UVMM_Library::GetInputDirectionType(InAngle, 22.5f);
		const EAngleDirection TmpAngleDirection = UVMM_Library::ConvertToAngleDirection(TmpInputDirection, GetMovementRotation());

		if (TmpAngleDirection == EAngleDirection::ForwardLF ||
			TmpAngleDirection == EAngleDirection::ForwardRF ||
			TmpAngleDirection == EAngleDirection::ForwardLeft ||
			TmpAngleDirection == EAngleDirection::ForwardRight)
		{
			bValidDirectInput = true;
		}
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(CharacterBase->GetAbilitySystemComponent());

	if (LyraAbilitySystemComponent && bValidDirectInput && LyraAbilitySystemComponent->FallingCheckObstacleCrossing(false))
	{
		return true; // 拦截后跳出，不执行后续物理逻辑
	}

	return false;
}

void UNeonCharacterMovementComponentBase::UpdateJumpRotation(float deltaTime)
{
	if (!GetCharacterOwner()->IsLocallyControlled() || !JumpDataAsset)
	{
		bCanPerformRotation.Emplace(true);
		return;
	}

	if (JumpRotationInterpDuration <= 0.f)
	{
		bCanPerformRotation.Emplace(true);
		return;
	}

	if (JumpRotationInterpTime < JumpRotationInterpDuration)
	{
		bCanPerformRotation.Emplace(false);
		JumpRotationInterpTime += deltaTime;

		float Alpha = FMath::Clamp(JumpRotationInterpTime / JumpRotationInterpDuration, 0.f, 1.f);

		FRotator CurrentRotation = UpdatedComponent->GetComponentRotation();

		FRotator TargetRotation = FMath::Lerp(CurrentRotation, JumpStartTargetRotation, Alpha);

		PhysicsDesiredRotation(FLT_MAX, TargetRotation);
	}
	else
	{
		bCanPerformRotation.Emplace(true);
	}
}

void UNeonCharacterMovementComponentBase::PerformMovementAndLanding(float DeltaT, int32 Iterations)
{
	// float remainingTime = DeltaT;
	// while ((remainingTime >= MIN_TICK_TIME) && (Iterations < MaxSimulationIterations))
	{
		// Iterations++;
		// float deltaTime = GetSimulationTimeStep(remainingTime, Iterations);
		float deltaTime = DeltaT;
		// remainingTime -= deltaTime;

		const FVector OldLocation = UpdatedComponent->GetComponentLocation();
		const FQuat PawnRotation = UpdatedComponent->GetComponentQuat();
		bJustTeleported = false;

		RestorePreAdditiveRootMotionVelocity();

		CalcAnimatedMotionVelocity(deltaTime, 0.f, false, GetMaxBrakingDeceleration());

		// 这行实际上不起作用，因为我们的流程和原生不一样
		ApplyRootMotionToVelocity(deltaTime);

		if (bNotifyApex && (GetGravitySpaceZ(Velocity) < 0.f))
		{
			bNotifyApex = false;
			NotifyJumpApex();
		}

		// Compute change in position
		const FVector Adjusted = Velocity * deltaTime;
		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(Adjusted, PawnRotation, true, Hit);

		if (CurrentJumpStage == EJumpStage::Falling)
		{
			if (IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit))
			{
				// float subTimeTickRemaining = deltaTime * (1.f - Hit.Time);
				// remainingTime += subTimeTickRemaining;

				ProcessLanded(Hit, 0.f, Iterations);
				return;
			}
			else if (Hit.bBlockingHit)
			{
				const FVector AdjustedForFinal = Velocity * deltaTime;
				const FVector PawnLocation = UpdatedComponent->GetComponentLocation();
				const float NormalZDbg = GetGravitySpaceZ(Hit.Normal);

				if (!Hit.bStartPenetrating && ShouldCheckForValidLandingSpot(deltaTime, AdjustedForFinal, Hit))
				{
					FFindFloorResult FloorResult;
					FindFloor(PawnLocation, FloorResult, false);
					if (!FloorResult.bLineTrace && FloorResult.IsWalkableFloor() && IsValidLandingSpot(PawnLocation, FloorResult.HitResult))
					{
 						ProcessLanded(FloorResult.HitResult, 0.f, Iterations);
						return;
					}
				}

				if (!Hit.bStartPenetrating && NormalZDbg <= UE_KINDA_SMALL_NUMBER)
				{
					FFindFloorResult FloorResultFallback;
					FindFloor(PawnLocation, FloorResultFallback, false);
					if (FloorResultFallback.IsWalkableFloor())
					{
						float PawnRadius, PawnHalfHeight;
						CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);
						const float PotentialDropDistance = FMath::Abs((PawnLocation.Z - PawnHalfHeight) - FloorResultFallback.HitResult.ImpactPoint.Z);
						const bool bDescending = (GetGravitySpaceZ(Velocity) <= 0.f);
						if (IsValidLandingSpot(PawnLocation, FloorResultFallback.HitResult) && bDescending && PotentialDropDistance < 10.f)
						{
							ProcessLanded(FloorResultFallback.HitResult, 0.f, Iterations);
							return;
						}
					}
				}
			}

			const float CapsuleRadius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
			const float CapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

			FVector Start = UpdatedComponent->GetComponentLocation();
			FVector PredictedEnd = Start + Velocity * PredictionTime;

			TArray<AActor*> ActorsToIgnore;
			ActorsToIgnore.Add(CharacterOwner);

			ETraceTypeQuery TraceType = UEngineTypes::ConvertToTraceType(ECC_Visibility);

			FHitResult PredictHit;

			EDrawDebugTrace::Type DrawTraceType = EDrawDebugTrace::None;

#if ENABLE_DRAW_DEBUG
			if (bDrawPredictFalling)
			{
				DrawTraceType = EDrawDebugTrace::ForDuration;
			}
#endif

			bool bHit = UKismetSystemLibrary::CapsuleTraceSingle(
				this,
				Start,
				PredictedEnd,
				CapsuleRadius,
				CapsuleHalfHeight,
				TraceType,
				false,
				ActorsToIgnore,
				DrawTraceType,
				PredictHit,
				true
			);

			if (bHit && IsValidLandingSpot(PredictHit.Location, PredictHit))
			{
				NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("预测落地检测有效，尝试响应移动跳跃落地逻辑"));
				RecordJumpLandLocation();
				PredictLandingDelegate.Broadcast(PredictHit);
			}
		}

		if (Hit.Time < 1.f)
		{
			HandleImpact(Hit, deltaTime, Adjusted);
			SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
		}

		if (!bJustTeleported && !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
		{
			Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
		}

		if (CurrentJumpStage == EJumpStage::Landed)
		{
			bool bInitialCheck = IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit);
			if (!bInitialCheck)
			{
				FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, true, nullptr);
				bInitialCheck = IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), CurrentFloor.HitResult);
				if (bInitialCheck)
				{
					Hit = CurrentFloor.HitResult;
				}
			}

			// 添加一个额外的检查，确保不会突然下落太多
			float PawnRadius, PawnHalfHeight;
			CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);
			// 计算从胶囊体底部到地面的距离
			float PotentialDropDistance = FMath::Abs((UpdatedComponent->GetComponentLocation().Z - PawnHalfHeight) - Hit.ImpactPoint.Z);
			bool bSafeToLand = PotentialDropDistance < 10.f;

			if (bInitialCheck && bSafeToLand)
			{
				NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("NEON_MOVEMENT: %s Frame:%lld [5] About to call ProcessLanded in PhysJumping (CurrentJumpStage == Landed) (will set to MOVE_Walking)"),
					(GetOwnerRole() == ROLE_Authority) ? TEXT("Server") : TEXT("Client"),
					GFrameCounter);
				ProcessLanded(Hit, 0.f, Iterations);
				return;
			}
			else
			{
				SetMovementMode(MOVE_Falling);
				StartNewPhysics(deltaTime, Iterations);
				NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("NEON_MOVEMENT: %s Frame:%lld [6] SetMovementMode to MOVE_Falling in PhysJumping (CurrentJumpStage == Landed)"),
					(GetOwnerRole() == ROLE_Authority) ? TEXT("Server") : TEXT("Client"),
					GFrameCounter);
				return;
			}
		}

	}


}

void UNeonCharacterMovementComponentBase::PhysJumping(float DeltaT, int32 Iterations)
{
	if (DeltaT < MIN_TICK_TIME || CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysJumping1->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysJumping1->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#endif
	}

	// float remainingTime = DeltaT;
	// while ((remainingTime >= MIN_TICK_TIME) && (Iterations < MaxSimulationIterations))
	{
		// Iterations++;
		// float deltaTime = GetSimulationTimeStep(remainingTime, Iterations);
		float deltaTime = DeltaT;
		// remainingTime -= deltaTime;
	
		if (!CurrentJumpMontage)
		{
			ExitJumping(deltaTime, Iterations);
			return;
		}

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysJumping2->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysJumping2->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#endif
		}

		if (!UpdateJumpMontage(deltaTime))
		{
			return;
		}

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysJumping3->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysJumping3->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#endif
		}

		UpdateJumpStage();

		UpdateJumpRotation(deltaTime);
		if (HandleFallingInputAndObstacle())
		{
			return;
		}

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysJumping4->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysJumping4->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#endif
		}

		PerformMovementAndLanding(deltaTime, Iterations);

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysJumping5->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysJumping5->GFrameCounter:%lld, ActorLocation:%s, CurrentMontageTime:%f"), GFrameCounter, *CharacterOwner->GetActorLocation().ToString(), CurrentMontageTime);
#endif
		}
	}
}

FVector UNeonCharacterMovementComponentBase::AirControl(float deltaTime)
{
	return FVector::ZeroVector;
}

#pragma endregion Jump

#pragma region ObstacleCrossing
ELandingType UNeonCharacterMovementComponentBase::DetermineLandingType() const
{
	if (JumpDataAsset)
	{
		float CurrentHeight = GetOwner()->GetActorLocation().Z;
		float FallDistance = GetFallStartHeight() - CurrentHeight;

		if (FallDistance < JumpDataAsset->MediumLandingHeight)
		{
			return ELandingType::LightLanding;
		}
		else if (FallDistance < JumpDataAsset->HeavyLandingHeight)
		{
			return ELandingType::MediumLanding;
		}
		else
		{
			return ELandingType::HeavyLanding;
		}
	}
	return ELandingType::MAX;
}

void UNeonCharacterMovementComponentBase::SetJumpStartTargetRotation(const FRotator& NewRotation)
{
	JumpStartTargetRotation = NewRotation;
	JumpRotationInterpTime = 0.f;

	if (!JumpDataAsset)
	{
		JumpRotationInterpDuration = 0.f;
		return;
	}

	FRotator CurrentRotation = UpdatedComponent->GetComponentRotation();
	float AngleDiff = FMath::Abs(FRotator::NormalizeAxis(CurrentRotation.Yaw - JumpStartTargetRotation.Yaw));
	NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("AngleDiff = %f"), AngleDiff);

	if (JumpDataAsset->RotationInterpTimeCurve)
	{
		JumpRotationInterpDuration = JumpDataAsset->RotationInterpTimeCurve->GetFloatValue(AngleDiff);
	}
	else
	{
		JumpRotationInterpDuration = 0.2f;
	}
}

FString UNeonCharacterMovementComponentBase::GetJumpInfoString()
{
	FString JumpInfoString("");
	if (MovementMode == MOVE_Jumping)
	{
		// JumpStage
		FString JumpStageStr = StaticEnum<EJumpStage>()->GetNameStringByValue(static_cast<int64>(CurrentJumpStage));
        
		// 当前跳跃动画名字
		FString MontageName = (CurrentJumpMontage != nullptr) ? CurrentJumpMontage->GetName() : FString(TEXT("None"));
        
		// 当前动画时间，保留小数点后两位
		FString MontageTimeStr = FString::SanitizeFloat(CurrentMontageTime, 2);

		JumpInfoString = FString::Printf(TEXT("JumpStage: %s, Montage: %s, Time: %s"), 
										 *JumpStageStr, *MontageName, *MontageTimeStr);
	}
	else
	{
		JumpInfoString = FString(TEXT("Not In Jump Mode!"));
	}
	return JumpInfoString;
}

void UNeonCharacterMovementComponentBase::RecordJumpStartLocation()
{
	if (!CharacterOwner)
	{
		return;
	}
	
	// 重置跳跃运动数据缓存
	CachedJumpLandingMotionData.Reset();
	
	// 记录起跳位置（世界坐标）
	/*CachedJumpLandingMotionData.JumpStartLocation = UpdatedComponent->GetComponentLocation();*/
	const float CapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	CachedJumpLandingMotionData.JumpStartLocation = CharacterOwner->GetActorLocation() - FVector(0, 0, CapsuleHalfHeight);

	CachedJumpLandingMotionData.bHasRecordedJumpStartLocation = true;

	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("记录起跳位置（世界坐标）: Location=%s"),
		*CachedJumpLandingMotionData.JumpStartLocation.ToString());
}

void UNeonCharacterMovementComponentBase::RecordJumpLandLocation()
{
	if (!CharacterOwner)
	{
		return;
	}

	// 防止同一次跳跃重复记录落地位置
	if (CachedJumpLandingMotionData.bHasRecordedJumpLandLocation)
	{
		return;
	}

	// 记录落地位置（世界坐标）
	/*CachedJumpLandingMotionData.JumpLandLocation = UpdatedComponent->GetComponentLocation();*/
	const float CapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	CachedJumpLandingMotionData.JumpLandLocation = CharacterOwner->GetActorLocation() - FVector(0, 0, CapsuleHalfHeight);
	CachedJumpLandingMotionData.bHasRecordedJumpLandLocation = true;
	
	// 标记是否完成完整跳跃周期
	CachedJumpLandingMotionData.bIsValid = CachedJumpLandingMotionData.bHasRecordedJumpStartLocation && CachedJumpLandingMotionData.bHasRecordedJumpLandLocation;
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("记录落地位置（世界坐标）: Location=%s"),
		*CachedJumpLandingMotionData.JumpLandLocation.ToString());

	// 计算落地角度差
	CalculateJumpLandAngleDifference();
	
}

void UNeonCharacterMovementComponentBase::CalculateJumpLandAngleDifference()
{
	if (!CharacterOwner)
	{
		return;
	}
	
	// 验证前置条件，是否已经缓存了落地的位置信息
	if (!CachedJumpLandingMotionData.bHasRecordedJumpLandLocation || !CharacterOwner)
	{
		// 数据不完整的时候，清空缓存并退出
		CachedJumpLandingMotionData.Reset();
		return;
	}

	// 检查起跳位置是否有效（不为零向量）
	if (CachedJumpLandingMotionData.JumpStartLocation.IsNearlyZero())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("起跳位置无效，跳过跳跃落地的角度差计算"));
		CachedJumpLandingMotionData.Reset();
		return;
	}

	// 计算起跳和落地位置的水平和垂直差值
	FVector Delta = CachedJumpLandingMotionData.JumpLandLocation - CachedJumpLandingMotionData.JumpStartLocation;
	CachedJumpLandingMotionData.TotalDisplacement = Delta;
	
	// 获取重力方向（通常是 (0, 0, -1)，但支持自定义重力）
	FVector LocalGravityDirection = GetGravityDirection();
	
	// 计算垂直方向的位移（沿重力方向投影）
	float VerticalDisplacement = FVector::DotProduct(Delta, -LocalGravityDirection);
	CachedJumpLandingMotionData.VerticalDisplacement = VerticalDisplacement;
	
	// 计算水平方向的位移（垂直于重力方向的平面投影）
	FVector HorizontalDelta = Delta - (VerticalDisplacement * -LocalGravityDirection);
	float HorizontalDistance = HorizontalDelta.Size();
	CachedJumpLandingMotionData.HorizontalDisplacement = HorizontalDelta;
	CachedJumpLandingMotionData.HorizontalDistance = HorizontalDistance;

	// 计算落地角度差
	float CalculatedAngleDifference = 0.f;
	
	// 处理边界情况：如果水平距离几乎为0（垂直起跳/落地）
	if (HorizontalDistance < 1.0f)
	{
		// 如果是垂直起跳/落地，角度为90度或-90度
		if (FMath::Abs(VerticalDisplacement) > 1.0f)
		{
			CalculatedAngleDifference = (VerticalDisplacement > 0.f) ? 90.f : -90.f;
		}
		else
		{
			// 几乎原地起跳落地：角度为0
			CalculatedAngleDifference = 0.f;
		}
	}
	else
	{
		// 正常斜向跳跃：使用反正切计算角度
		// Atan2(垂直距离, 水平距离) = 落地坡度角
		// 正值：上坡跳跃（落地点高于起跳点）
		// 负值：下坡跳跃（落地点低于起跳点）
		CalculatedAngleDifference = FMath::RadiansToDegrees(FMath::Atan2(VerticalDisplacement, HorizontalDistance));
	}

	CachedJumpLandingMotionData.JumpLandAngleDifference = CalculatedAngleDifference;
	CachedJumpLandingMotionData.bIsValid = true;

	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, TEXT("起跳位置=%s | 落地位置=%s | 水平距离=%.2fcm | 垂直距离=%.2fcm | 起跳和落地角度差=%.2f°"),
		*CachedJumpLandingMotionData.JumpStartLocation.ToString(), 
		*CachedJumpLandingMotionData.JumpLandLocation.ToString(), 
		HorizontalDistance, 
		VerticalDisplacement, 
		CalculatedAngleDifference);
}

float UNeonCharacterMovementComponentBase::GetJumpLandAngleDifference()
{
	if (!CharacterOwner)
	{
		return 0.f;
	}
	
	// 如果已经有有效缓存，直接返回
	if (CachedJumpLandingMotionData.bIsValid && !FMath::IsNearlyZero(CachedJumpLandingMotionData.JumpLandAngleDifference))
	{
		return CachedJumpLandingMotionData.JumpLandAngleDifference;
	}

	// 如果缓存无效但数据完整，尝试实时计算
	if (CachedJumpLandingMotionData.bHasRecordedJumpStartLocation &&
		CachedJumpLandingMotionData.bHasRecordedJumpLandLocation &&
		!CachedJumpLandingMotionData.JumpStartLocation.IsNearlyZero())
	{
		CalculateJumpLandAngleDifference();
		return CachedJumpLandingMotionData.JumpLandAngleDifference;
	}

	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmJump, Verbose, 
		TEXT("跳跃数据不完整，返回结果0.f | 起跳数据有效性=%d | 落地数据有效性=%d"),
		CachedJumpLandingMotionData.bHasRecordedJumpStartLocation,
		CachedJumpLandingMotionData.bHasRecordedJumpLandLocation);

	return 0.f;
}


void UNeonCharacterMovementComponentBase::NeonAdjustInvalidNormal(FVector CheckDir, FHitResult& Hit) const
{
	float NowAngle = FMath::Acos(-Hit.Normal.GetSafeNormal2D() | CheckDir.GetSafeNormal2D()) * 180 / 3.14159;
	if (NowAngle > 90.f)
	{
		FVector CheckDirNormal = CheckDir.GetSafeNormal();
		Hit.ImpactNormal = (Hit.ImpactNormal - (2 * CheckDirNormal * (CheckDirNormal | Hit.ImpactNormal))).GetSafeNormal();
		Hit.Normal = (Hit.Normal - (2 * CheckDirNormal * (CheckDirNormal | Hit.Normal))).GetSafeNormal();
	}
}

FNeonMovingSweepSingleCheckResult UNeonCharacterMovementComponentBase::NeonSweepSingleCheck(FName TraceTag, FVector Start, FVector Delta, FHitResult& Hit, ECollisionShape::Type ShapeType, bool bOffsetStart, bool bAdjustInvalidNormal, FCollisionShape* CustomCollisionShape) const
{
	FNeonMovingSweepSingleCheckResult CheckResult;
	do
	{
		UWorld* World = GetWorld();
		if (nullptr == World)
		{
			break;
		}

		if (nullptr == CharacterOwner || nullptr == CharacterOwner->GetCapsuleComponent())
		{
			break;
		}

		FCollisionQueryParams QueryParams(NAME_None, false, CharacterOwner);
		QueryParams.TraceTag = TraceTag;

		FCollisionResponseParams ResponseParam;
		InitCollisionParams(QueryParams, ResponseParam);
		const ECollisionChannel CollisionChannel = UpdatedComponent->GetCollisionObjectType();

		float PawnRadius, PawnHalfHeight;
		CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);
		FCollisionShape CollisionShape;
		FQuat Rot = FQuat::Identity;
		FVector InStart = Start;
		FVector InEnd = Start + Delta;
		bool bBlockingHit = false;

		if (CustomCollisionShape)
		{
			CollisionShape = *CustomCollisionShape;
		}
		else if (ShapeType == ECollisionShape::Type::Capsule)
		{
			CollisionShape = FCollisionShape::MakeCapsule(PawnRadius, PawnHalfHeight);
		}
		else if (ShapeType == ECollisionShape::Type::Box)
		{
			float TargetRadius = PawnRadius * UE_INV_SQRT_2;
			CollisionShape = FCollisionShape::MakeBox(FVector(TargetRadius, TargetRadius, 1.f));
			FRotator Rotator = FRotator::ZeroRotator;
			Rot = FQuat(Rotator);
		}

		if (ShapeType == ECollisionShape::Type::Line)
		{
			bBlockingHit = World->LineTraceSingleByChannel(Hit, InStart, InEnd, CollisionChannel, QueryParams, ResponseParam);
		}
		else
		{
			bBlockingHit = World->SweepSingleByChannel(Hit, InStart, InEnd, Rot, CollisionChannel, CollisionShape, QueryParams, ResponseParam);
		}

		if (Hit.bStartPenetrating && bOffsetStart)
		{
			CheckResult.bOffsetStart = true;

			InStart = Start - (bOffsetStart ? Delta : FVector::ZeroVector);
			if (ShapeType == ECollisionShape::Type::Line)
			{
				bBlockingHit = World->LineTraceSingleByChannel(Hit, InStart, InEnd, CollisionChannel, QueryParams, ResponseParam);
			}
			else
			{
				bBlockingHit = World->SweepSingleByChannel(Hit, InStart, InEnd, Rot, CollisionChannel, CollisionShape, QueryParams, ResponseParam);
			}
		}

		if (bBlockingHit && bAdjustInvalidNormal)
		{
			NeonAdjustInvalidNormal(Delta, Hit);
		}

		CheckResult.bBlockingHit = bBlockingHit;

	} while (0);

	return CheckResult;
}

FNeonMovingSweepSingleCheckResult UNeonCharacterMovementComponentBase::ComputeObstacleDist(const FVector& CapsuleLocation, float SweepDistance, FFindFloorResult& OutFloorResult, ECollisionShape::Type ShapeType, FCollisionShape* CustomCollisionShape)
{
	FNeonMovingSweepSingleCheckResult SweepSingleCheckResult;
	if (nullptr == CharacterOwner || nullptr == CharacterOwner->GetCapsuleComponent())
	{
		return SweepSingleCheckResult;
	}

	OutFloorResult.Clear();

	FHitResult Hit(1.f);
	float TraceDist = SweepDistance;

	FVector ActorRotation = CharacterOwner->GetActorRotation().Vector().GetSafeNormal2D().GetSafeNormal2D();
	SweepSingleCheckResult = NeonSweepSingleCheck(FName(TEXT("ComputeObstacleDist")), CapsuleLocation, TraceDist * ActorRotation, Hit, ShapeType, true, true, CustomCollisionShape);

	/* 注释掉这块是因为之前改回射线检测后发现像梯子这种中间有很多缝隙的障碍物射线检测不到，导致没法爬
	// 由原来的胶囊体检测改成LineTrace是由于在调用ClimbAlongWall，往上跨越凸起物的时候，出现头前面是凸起物，但胶囊体中心是没有凸起物的墙（墙离胶囊体中心距离等于凸起物高度）
	// 然后进行胶囊体检测时，由于ClimbAlongWall检测得不够深，所以得到的ImpactNormal还是正常的，但FindClimbWall几乎是贴着墙做一个长距离的胶囊体检测
	// 得出的结果是头顶发生碰撞，然后法向量是(0,0,-1)，而我们期望得到的是正前方墙面的ImpactNormal，所以改用LineTrace，这也能符合我们的需求
	const ECollisionChannel CollisionChannel = UpdatedComponent->GetCollisionObjectType();
	FVector ActorRotation = CharacterOwner->GetCapsuleComponent()->GetComponentRotation().Vector().GetSafeNormal();
	FCollisionQueryParams QueryParams(NAME_None, false, CharacterOwner);
	FCollisionResponseParams ResponseParam;
	InitCollisionParams(QueryParams, ResponseParam);
	QueryParams.TraceTag = FName(TEXT("ComputeWallDistLineTrace"));

	FHitResult Hit(1.f);
	bool bBlockingHit = GetWorld()->LineTraceSingleByChannel(Hit, CapsuleLocation, CapsuleLocation + SweepDistance * ActorRotation, CollisionChannel, QueryParams);
	*/

	if (SweepSingleCheckResult.bBlockingHit)
	{
		if (SweepSingleCheckResult.bOffsetStart)
		{
			OutFloorResult.SetFromSweep(Hit, Hit.Time * SweepDistance * 2 - SweepDistance, true);
		}
		else
		{
			OutFloorResult.SetFromSweep(Hit, Hit.Time * SweepDistance, true);
		}
	}
	return SweepSingleCheckResult;
}

bool UNeonCharacterMovementComponentBase::CheckObstacleNormal(const FHitResult& HitResult)
{
	float TestNormalZ = 0.4f;
	UPrimitiveComponent* HitComponent = HitResult.GetComponent();
	if (!HitResult.bBlockingHit || FMath::Abs(HitResult.ImpactNormal.Z) >= TestNormalZ + KINDA_SMALL_NUMBER)
	{
		return false;
	}
	return true;
}

bool UNeonCharacterMovementComponentBase::CheckFacingObstacle(const FHitResult& HitResult, bool bUseClimbRotation, bool InIsAutoClimb, bool bCheckClimbBigJump)
{


	return true;
}

bool UNeonCharacterMovementComponentBase::CheckAccelFacingObstacle(const FHitResult& Hit, bool bCheckClimbBigJump)
{
	return true;
}


bool UNeonCharacterMovementComponentBase::CheckObstacleCrossing(float& ObstacleHeight, float& ObstacleHorizontalDistance, FVector& ObstacleHeightStartLocation, FVector& ObstacleHeightEndLocation)
{
	if (nullptr == CharacterOwner || nullptr == CharacterOwner->GetCapsuleComponent())
	{
		return false;
	}

	const float HeightCheckAdjust = -MAX_FLOOR_DIST;
	float SweepTraceDist = FMath::Max(MAX_FLOOR_DIST, 30.f + HeightCheckAdjust);

	float CapsuleRadius = 0.f, CapsuleHalfHeight = 0.f;
	CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(CapsuleRadius, CapsuleHalfHeight);
	FVector CapsuleComponentLocation = CharacterOwner->GetCapsuleComponent()->GetComponentLocation();

	CurrentObstacle.Clear();
	// 检测障碍物距离
	FCollisionShape CollisionShape = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);
	FNeonMovingSweepSingleCheckResult SweepSingleCheckResult = ComputeObstacleDist(CapsuleComponentLocation, SweepTraceDist, CurrentObstacle, ECollisionShape::Type::Capsule, &CollisionShape);
	if (!SweepSingleCheckResult.bBlockingHit)
	{
		return false;
	}

	if (CurrentObstacle.FloorDist > 5.f)
	{
		return false;
	}

	// 检查朝向面对障碍物角度
	FVector ActorForwardHorizontalVector = CharacterOwner->GetActorRotation().Vector().GetSafeNormal2D();
	float FaceToObstacleAngle = FMath::Acos(-CurrentObstacle.HitResult.Normal.GetSafeNormal2D() | ActorForwardHorizontalVector) * 180 / 3.14159;
	if (FaceToObstacleAngle >= 15.f)
	{
		return false;
	}

	// 检测障碍物倾斜角
	float ObstacleSlopeAngle = FMath::Acos(FVector::DotProduct(CurrentObstacle.HitResult.Normal.GetSafeNormal(), FVector::UpVector));
	if (ObstacleSlopeAngle >= 10.f)
	{
		return false;
	}

	// 检测障碍物高度
	FVector LastObstacleVector = FVector::ZeroVector;
	{
		// 检测各个阶段高度
		// 水平检测距离是否能踩的最小位置
		FHitResult HightHit1(1.f), HightHit2(1.f);
		float CheckMinHorizontalDistance = 30.0f;
		float CheckHights[6] = { 30.f, 50.f, 100.f, 150.f, 220.f, 225.f };
		int CheckIndex1 = 0;
		int CheckIndex2 = 0;
		bool bHightHit1 = false, bHightHit2 = false;
		for (; CheckIndex1 < 6; ++CheckIndex1)
		{
			float CheckHigth = CheckHights[CheckIndex1];
			FVector CheckHigthStart = CapsuleComponentLocation + FVector(0, 0, -CapsuleHalfHeight + CheckHigth);
			FVector CheckHigthEnd = CheckHigthStart + ActorForwardHorizontalVector * CheckMinHorizontalDistance;
			bHightHit1 = NeonSweepSingleCheck(FName(TEXT("CheckFootPoint")), CheckHigthStart, CheckHigthEnd - CheckHigthStart, HightHit1,
				ECollisionShape::Type::Box, false, false, nullptr).bBlockingHit;
			if (bHightHit1)
			{
				CheckIndex2 = CheckIndex1 + 1;
				break;
			}
		}
		int LastCheckIndex = CheckIndex1 >= CheckIndex2 ? CheckIndex1 : CheckIndex2;
		for (; CheckIndex2 < 6; ++CheckIndex2)
		{
			float CheckHigth = CheckHights[CheckIndex2];
			FVector CheckHigthStart = CapsuleComponentLocation + FVector(0, 0, -CapsuleHalfHeight + CheckHigth);
			FVector CheckHigthEnd = CheckHigthStart + ActorForwardHorizontalVector * CheckMinHorizontalDistance;
			bHightHit2 = NeonSweepSingleCheck(FName(TEXT("CheckFootPoint")), CheckHigthStart, CheckHigthEnd - CheckHigthStart, HightHit2,
				ECollisionShape::Type::Box, false, false, nullptr).bBlockingHit;
			if (bHightHit2)
			{
				LastCheckIndex = CheckIndex2;
			}
		}

		// 太矮了，或者太高了
		if ((CheckIndex1 == 0 && LastCheckIndex == 0) || (LastCheckIndex == 5) || (CheckIndex1 == 5))
		{
			return false;
		}

		// 向下在打一个射线, 判断障碍物高度
		FHitResult RealHeigthHit(1.f);
		float CheckHight1 = CheckHights[LastCheckIndex + 1];
		float CheckHight2 = CheckHights[LastCheckIndex];
		float CheckDistance = HightHit1.Distance >= HightHit2.Distance ? HightHit1.Distance : HightHit2.Distance;

		FVector CheckHigthStart = CapsuleComponentLocation + ActorForwardHorizontalVector * (CapsuleRadius + CheckDistance + 2.f) + FVector(0, 0, -CapsuleHalfHeight + CheckHight1);
		FVector CheckHigthEnd = CheckHigthStart + FVector(0, 0, -CapsuleHalfHeight * 3);
		bool bRealHeigthHit = NeonSweepSingleCheck(FName(TEXT("CheckRealHeigthPoint")), CheckHigthStart, CheckHigthEnd - CheckHigthStart, RealHeigthHit,
			ECollisionShape::Type::Line, false, false, nullptr).bBlockingHit;
		if (!bRealHeigthHit)
		{
			return false;
		}


		// 检测头 + 高度
		FHitResult HeadUpHit(1.f);
		float CheckHight = CheckHights[CheckIndex1 >= LastCheckIndex ? CheckIndex1 : LastCheckIndex];

		FVector CheckHeadUpStart = CapsuleComponentLocation + ActorForwardHorizontalVector * (CapsuleRadius + CheckDistance + 2.f);
		CheckHeadUpStart.Z = RealHeigthHit.ImpactPoint.Z + CapsuleHalfHeight + 1.f;
		FVector CheckHeadUpEnd = CheckHeadUpStart + FVector(0, 0, CapsuleHalfHeight);
		bool bHeadUpHit = NeonSweepSingleCheck(FName(TEXT("CheckHeadUpPoint")), CheckHeadUpStart, CheckHeadUpEnd - CheckHeadUpStart, HeadUpHit,
			ECollisionShape::Type::Capsule, false, false, &CollisionShape).bBlockingHit;
		if (bHeadUpHit)
		{
			// 没法通过一个人的高度
			return false;
		}

		// 检测头 + 玩家高度, 水平检测 + 水平距离30cm
		float CheckHorizontalDistance = CheckMinHorizontalDistance + 2 * CapsuleRadius;
		FHitResult HeadUpHorizontalHit(1.f);
		FVector CheckHeadUpHorizontalStart = CheckHeadUpStart + FVector(0, 0, CapsuleHalfHeight);
		FVector CheckHeadUpHorizontalEnd = CheckHeadUpStart + ActorForwardHorizontalVector * CheckHorizontalDistance;
		bool bHeadUpHorizontalHit = NeonSweepSingleCheck(FName(TEXT("CheckHeadUpPoint")), CheckHeadUpHorizontalStart, CheckHeadUpHorizontalEnd - CheckHeadUpHorizontalStart, HeadUpHorizontalHit,
			ECollisionShape::Type::Capsule, false, false, &CollisionShape).bBlockingHit;
		if (bHeadUpHorizontalHit)
		{
			// 被挡住了, 返回
			float Distance = (CheckHeadUpStart - HeadUpHorizontalHit.ImpactPoint).Size();
			ObstacleHorizontalDistance = Distance;
			if (Distance < CheckMinHorizontalDistance)
			{
				return false;
			}
		}

		ObstacleHeight = RealHeigthHit.ImpactPoint.Z - (CapsuleComponentLocation.Z - CapsuleHalfHeight);
		ObstacleHeightStartLocation = CapsuleComponentLocation + FVector(0, 0, RealHeigthHit.ImpactPoint.Z);


		// 左右检测，判断左右的距离
		// 检测通过, 执行GA

		// TODO: 直接改为胶囊体分级检测还简单一些
	}
	return true;
}

void UNeonCharacterMovementComponentBase::PhysObstacleCrossing(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	// CurrentObstacleCrossingTime += deltaTime;
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing1 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing1 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());
#endif
	}
	
	RestorePreAdditiveRootMotionVelocity();

	if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{
		if (bCheatFlying && Acceleration.IsZero())
		{
			Velocity = FVector::ZeroVector;
		}
		const float Friction = 0.5f * GetPhysicsVolume()->FluidFriction;
		CalcVelocity(deltaTime, Friction, true, GetMaxBrakingDeceleration());
	}


	ApplyRootMotionToVelocity(deltaTime);

	Iterations++;
	bJustTeleported = false;

	FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Adjusted = Velocity * deltaTime;
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing2 %lld, Net:%s, ActorLocation:%s, Velocity:%s, Adjusted:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString(), *Adjusted.ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing2 %lld, Net:%s, ActorLocation:%s, Velocity:%s, Adjusted:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString(), *Adjusted.ToString());
#endif
	}

	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Adjusted, UpdatedComponent->GetComponentQuat(), true, Hit);
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing3 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing3 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());
#endif
	}

	if (Hit.Time < 1.f)
	{
		const FVector VelDir = Velocity.GetSafeNormal();
		const float UpDown = VelDir | GetGravityDirection();
		
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing4 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing4 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());
#endif
		}

		bool bSteppedUp = false;
		if ((FMath::Abs(GetGravitySpaceZ(Hit.ImpactNormal)) < 0.2f) && (UpDown < 0.5f) && (UpDown > -0.2f) && CanStepUp(Hit))
		{
			const FVector::FReal StepZ = GetGravitySpaceZ(UpdatedComponent->GetComponentLocation());
			bSteppedUp = StepUp(GetGravityDirection(), Adjusted * (1.f - Hit.Time), Hit);
			if (bSteppedUp)
			{
				const FVector::FReal LocationZ = GetGravitySpaceZ(UpdatedComponent->GetComponentLocation()) + (GetGravitySpaceZ(OldLocation) - StepZ);
				SetGravitySpaceZ(OldLocation, LocationZ);
			}
		}
		 
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing5 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing5 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());
#endif
		}

		if (!bSteppedUp)
		{
			//adjust and try again
			HandleImpact(Hit, deltaTime, Adjusted);
			SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
		}

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing6 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing6 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), * CharacterOwner->GetActorLocation().ToString(), * Velocity.ToString());
#endif
		}
	}

	if (!bJustTeleported && !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing7 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("UNeonCharacterMovementComponentBase::PhysObstacleCrossing7 %lld, Net:%s, ActorLocation:%s, Velocity:%s"),
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *CharacterOwner->GetActorLocation().ToString(), *Velocity.ToString());
#endif
	}
}

#pragma endregion ObstacleCrossing


#pragma region Dive
void UNeonCharacterMovementComponentBase::PhysDiving(float deltaTime, int32 Iterations)
{
	SCOPE_CYCLE_COUNTER(STAT_NeonCharPhysDiving);

	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	if (nullptr == CharacterBase || nullptr == CharacterBase->GetCapsuleComponent())
	{

		return;
	}

	float ScaledCapsuleHalfHeight = CharacterBase->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	float ScaledCapsuleRadius = CharacterBase->GetCapsuleComponent()->GetScaledCapsuleRadius();

	const FVector FallAcceleration = ProjectToGravityFloor(GetFallingLateralAcceleration(deltaTime));
	const bool bHasLimitedAirControl = ShouldLimitAirControl(deltaTime, FallAcceleration);

	float remainingTime = deltaTime;
	while ((remainingTime >= MIN_TICK_TIME) && (Iterations < MaxSimulationIterations))
	{
		// float timeTick = deltaTime;
		
		Iterations++;
		float timeTick = GetSimulationTimeStep(remainingTime, Iterations);
		
		remainingTime -= timeTick;

		const FVector OldLocation = UpdatedComponent->GetComponentLocation();
		const FQuat PawnRotation = GetCharacterQuat();
		bJustTeleported = false;

#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			DrawDebugSphere(GetWorld(), OldLocation, 10, 1, FColor::Red, false, 50.f);
		}
#endif
#endif

		RestorePreAdditiveRootMotionVelocity();

		FVector OldVelocity = Velocity;
		CalcAnimatedMotionVelocity(timeTick, 0.f, false, GetMaxBrakingDeceleration());
		ApplyRootMotionToVelocity(timeTick);

		FHitResult Hit(1.f);
		FVector Adjusted = FVector::ZeroVector;

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCharacter, Log, TEXT("Dive->PhysDiving1: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());

			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving1: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving1: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#endif
		}

		if (IsEnableDiveGravity())
		{
			FVector Result = Velocity;
			/*`
			if (CharacterBase->GetNeonCharacterState().DiveStep == (uint8)ECharacterDiveStep::Dive2Fall)
			{
				// 如果是Dive2Fall阶段, 要使用继承的速度
				Result = Dive2FallInheritVelocity;
			}
			*/
			/*
			const FVector Gravity = -GetGravityDirection() * GetDiveGravity();
			// 应用重力
			Result += Gravity;
			// 不要超过终极速度
			const float TerminalLimit = FMath::Abs(GetPhysicsVolume()->TerminalVelocity);
			if (Result.SizeSquared() > FMath::Square(TerminalLimit))
			{
				const FVector GravityDir = Gravity.GetSafeNormal();
				if ((Result | GravityDir) > TerminalLimit)
				{
					Result = FVector::PointPlaneProject(Result, FVector::ZeroVector, GravityDir) + GravityDir * TerminalLimit;
				}
			}
			*/
			
			Velocity = Result;

			Adjusted = Velocity * timeTick;
			SafeMoveUpdatedComponent(Adjusted, PawnRotation, true, Hit);
			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
			{
				NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving2: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#if ENABLE_VISUAL_LOG
				UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving2: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#endif
			}

			FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
			if (CurrentFloor.bBlockingHit)
			{
				FVector OutLocation = FVector::ZeroVector;
				if (CurrentFloor.IsWalkableFloor())
				{
					OutLocation = UpdatedComponent->GetComponentLocation();
					OutLocation.Z = CurrentFloor.HitResult.ImpactPoint.Z + ScaledCapsuleHalfHeight;

					const FVector UpDir = FVector(0.f, 0.f, 1.f);
					const float AngCos = FVector::DotProduct(CurrentFloor.HitResult.ImpactNormal, UpDir);
					if (!FMath::IsNearlyZero(AngCos))
					{
						float DeltaZ = ScaledCapsuleRadius / AngCos - ScaledCapsuleRadius;
						OutLocation.Z += DeltaZ;
					}

					float DeltaZ = FMath::Abs(UpdatedComponent->GetComponentLocation().Z - OutLocation.Z);
					if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
					{
						NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving3: DeltaZ:%f, ActorLocation:%s, OutLocation:%s, ImpactPoint:%s"), DeltaZ, *UpdatedComponent->GetComponentLocation().ToString(), *OutLocation.ToString(), *CurrentFloor.HitResult.ImpactPoint.ToString());
#if ENABLE_VISUAL_LOG
						UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving3: DeltaZ:%f, ActorLocation:%s, OutLocation:%s, ImpactPoint:%s"), DeltaZ, *UpdatedComponent->GetComponentLocation().ToString(), *OutLocation.ToString(), *CurrentFloor.HitResult.ImpactPoint.ToString());
#endif
					}

					if (DeltaZ <= Dive2FloorDeltaZ)
					{
						AdjustFloorHeight();
						SetBaseFromFloor(CurrentFloor);

						if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
						{
							NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving4: ActorLocation:%s, CurrentFloor:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *CurrentFloor.HitResult.ImpactPoint.ToString());
#if ENABLE_VISUAL_LOG
							UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving4: ActorLocation:%s, CurrentFloor:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *CurrentFloor.HitResult.ImpactPoint.ToString());
#endif
						}
					}
				}
			}
		}
		else
		{
			// Compute change in position
			Adjusted = Velocity * timeTick;
			
			SafeMoveUpdatedComponent(Adjusted, PawnRotation, true, Hit);
		}
		

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
		{
			NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving5: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#if ENABLE_VISUAL_LOG
			UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving5: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#endif
		}
		

		if (Hit.Time < 1.f)
		{
			HandleImpact(Hit, timeTick, Adjusted);
			SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
		}

		if (!bJustTeleported && !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
		{
			Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / timeTick;
		}
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving6: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("Dive->PhysDiving6: ActorLocation:%s, Velocity:%s"), *UpdatedComponent->GetComponentLocation().ToString(), *Velocity.ToString());
#endif
	}
}

void UNeonCharacterMovementComponentBase::DivingMoveAlongFloor(const FVector& InVelocity, float DeltaSeconds, FStepDownResult* OutStepDownResult)
{
	// Move along the current floor
	const FVector Delta = ProjectToGravityFloor(InVelocity) * DeltaSeconds;
	FHitResult Hit(1.f);
	FVector RampVector = ComputeGroundMovementDelta(Delta, CurrentFloor.HitResult, CurrentFloor.bLineTrace);
	SafeMoveUpdatedComponent(RampVector, UpdatedComponent->GetComponentQuat(), true, Hit);
	float LastMoveTimeSlice = DeltaSeconds;

	if (Hit.bStartPenetrating)
	{
		// Allow this hit to be used as an impact we can deflect off, otherwise we do nothing the rest of the update and appear to hitch.
		HandleImpact(Hit);
		SlideAlongSurface(Delta, 1.f, Hit.Normal, Hit, true);

		if (Hit.bStartPenetrating)
		{
			OnCharacterStuckInGeometry(&Hit);
		}
	}
	else if (Hit.IsValidBlockingHit())
	{
		// We impacted something (most likely another ramp, but possibly a barrier).
		float PercentTimeApplied = Hit.Time;
		if ((Hit.Time > 0.f) && (GetGravitySpaceZ(Hit.Normal) > UE_KINDA_SMALL_NUMBER) && IsWalkable(Hit))
		{
			// Another walkable ramp.
			const float InitialPercentRemaining = 1.f - PercentTimeApplied;
			RampVector = ComputeGroundMovementDelta(Delta * InitialPercentRemaining, Hit, false);
			LastMoveTimeSlice = InitialPercentRemaining * LastMoveTimeSlice;
			SafeMoveUpdatedComponent(RampVector, UpdatedComponent->GetComponentQuat(), true, Hit);

			const float SecondHitPercent = Hit.Time * InitialPercentRemaining;
			PercentTimeApplied = FMath::Clamp(PercentTimeApplied + SecondHitPercent, 0.f, 1.f);
		}

		if (Hit.IsValidBlockingHit())
		{
			if (CanStepUp(Hit) || (CharacterOwner->GetMovementBase() != nullptr && Hit.HitObjectHandle == CharacterOwner->GetMovementBase()->GetOwner()))
			{
				// hit a barrier, try to step up
				const FVector PreStepUpLocation = UpdatedComponent->GetComponentLocation();
				if (!StepUp(GetGravityDirection(), Delta * (1.f - PercentTimeApplied), Hit, OutStepDownResult))
				{
					NEON_UE_LOG(this, LogNeonCMC, Verbose, TEXT("- StepUp (ImpactNormal %s, Normal %s"), *Hit.ImpactNormal.ToString(), *Hit.Normal.ToString());
					HandleImpact(Hit, LastMoveTimeSlice, RampVector);
					SlideAlongSurface(Delta, 1.f - PercentTimeApplied, Hit.Normal, Hit, true);
				}
				else
				{
					NEON_UE_LOG(this, LogNeonCMC, Verbose, TEXT("+ StepUp (ImpactNormal %s, Normal %s"), *Hit.ImpactNormal.ToString(), *Hit.Normal.ToString());
					if (!bMaintainHorizontalGroundVelocity)
					{
						// Don't recalculate velocity based on this height adjustment, if considering vertical adjustments. Only consider horizontal movement.
						bJustTeleported = true;
						const float StepUpTimeSlice = (1.f - PercentTimeApplied) * DeltaSeconds;
						if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity() && StepUpTimeSlice >= UE_KINDA_SMALL_NUMBER)
						{
							Velocity = (UpdatedComponent->GetComponentLocation() - PreStepUpLocation) / StepUpTimeSlice;
							Velocity = ProjectToGravityFloor(Velocity);
						}
					}
				}
			}
			else if (Hit.Component.IsValid() && !Hit.Component.Get()->CanCharacterStepUp(CharacterOwner))
			{
				HandleImpact(Hit, LastMoveTimeSlice, RampVector);
				SlideAlongSurface(Delta, 1.f - PercentTimeApplied, Hit.Normal, Hit, true);
			}
		}
	}
}

#pragma endregion

#pragma region Prone
void UNeonCharacterMovementComponentBase::EnableProneCollisionComponent(bool bEnable)
{
	if (IsValid(ProneCapsuleCollisionComponent))
	{
		if (bEnable)
		{
			ProneCapsuleCollisionComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			ProneCapsuleCollisionComponent->SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
			ProneCapsuleCollisionComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			ProneCapsuleCollisionComponent->Activate();
			// ProneCapsuleCollisionComponent->SetRelativeLocation(FVector(0, 0, 0));
		}
		else
		{
			// ProneCapsuleCollisionComponent->SetRelativeLocation(FVector(0, 0, -ProneHalfHeight));
			ProneCapsuleCollisionComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			ProneCapsuleCollisionComponent->Deactivate();
		}
	}
}

bool UNeonCharacterMovementComponentBase::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep, FHitResult* OutHit, ETeleportType Teleport)
{
	// NEON_UE_LOG(this, LogNeonCMC, Warning, TEXT("%llu, %hs, Speed2D: %f, Velocity: %s, Delta: %s, Mode: %s")
	//	, GFrameCounter, __FUNCTION__, Velocity.Size2D(), *Velocity.ToString()
	//	, *Delta.ToString(), *StaticEnum<EMovementMode>()->GetNameStringByValue((int64)MovementMode));

	if (IsValid(UpdatedComponent) == false)
	{
		return false;
	}

	if (!IsValid(CharacterBase))
	{
		return false;
	}

	if ((CharacterBase->GetNeonCharacterState().bDive || CharacterBase->GetNeonCharacterState().bProne) && IsValid(ProneCapsuleCollisionComponent) && ProneCapsuleCollisionComponent->IsActive())
	{
		bool bResult = false;

		FVector OldLocation = UpdatedComponent->GetComponentLocation();

		FHitResult ProneCollisionResult, LineCollisionResult;
		FRotator ProneRotation = CharacterBase->GetCurrentPlaneRotator();
		FRotator ProneRotationOffset = CharacterBase->GetProneCollisionOffsetRotator(ProneRotation);

		ProneCapsuleCollisionComponent->SetWorldRotation((ProneRotationOffset.Quaternion() * ProneRotation.Quaternion()).Rotator());

		const bool bBlocked = MoveCollisionComponentEx(ProneCapsuleCollisionComponent, Delta, ProneCollisionResult, LineCollisionResult);
		if (bBlocked)
		{
			if (ProneCollisionResult.bStartPenetrating)
			{
				
				FVector CurrentLocation = CharacterBase->GetActorLocation();
				FVector InverseMoveVector = FVector::ZeroVector;
				if (LineCollisionResult.bBlockingHit)
				{
					InverseMoveVector = (CurrentLocation - LineCollisionResult.ImpactPoint).GetSafeNormal2D();
					if (InverseMoveVector.IsNearlyZero(0.00001f) && WallCollisionPenetrate > 0)
					{
						WallCollisionPenetrate = 0;
						InverseMoveVector = (CurrentLocation - ProneCollisionResult.ImpactPoint).GetSafeNormal2D();
					}
					InverseMoveVector *= ProneCollisionResult.PenetrationDepth;
				}
				else
				{
					InverseMoveVector = (CurrentLocation - ProneCollisionResult.ImpactPoint).GetSafeNormal2D();
					InverseMoveVector *= ProneCollisionResult.PenetrationDepth;
				}
				UpdatedComponent->MoveComponent(InverseMoveVector, NewRotation, bSweep, OutHit, MoveComponentFlags, Teleport);
			}
			else
			{
				// Slide
				FVector SlideDelta = ComputeSlideVector(Delta, ProneCollisionResult.Time, ProneCollisionResult.ImpactNormal, ProneCollisionResult);
				if (SlideDelta.SizeSquared2D() > 0.01 && (SlideDelta | Delta) > 0.f)
				{
					bResult = UpdatedComponent->MoveComponent(SlideDelta, NewRotation, bSweep, OutHit, MoveComponentFlags, Teleport);
				}
			}
		}
		else
		{
			bResult = Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);
		}

		return bResult;
	}

	return Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);
}

bool UNeonCharacterMovementComponentBase::MoveCollisionComponentEx(UShapeComponent* ShapeComponent, const FVector& Delta, FHitResult& BoxOutHit, FHitResult& LineOutHit)
{
	bool bBlocked = false;

	if (Delta.X == 0 && Delta.Y == 0 && IsMovingOnGround())
	{
		// Z Move
		return false;
	}

	if (ShapeComponent && ShapeComponent->IsActive())
	{
		FVector TraceStart = ShapeComponent->GetComponentLocation();
		FVector TraceEnd = TraceStart + Delta;
		const FQuat InitialRotationQuat = ShapeComponent->GetComponentTransform().GetRotation();

		FHitResult HitResult;
		bBlocked = SweepCollisionComponentEx(ShapeComponent, TraceStart, TraceEnd, Delta, HitResult);
		BoxOutHit = HitResult;

		bool bCanHaveSecondCheck = false;
		if (bBlocked)
		{
			FRotator ComponentRotation = ShapeComponent->GetComponentRotation();
			if (FMath::Abs(ComponentRotation.Pitch - 90.f) < 1.f && !HitResult.bStartPenetrating)
			{
				FHitResult LineCheckHitResult;
				bool bHit = false;
				TArray<AActor*> ActorsToIgnore;
				ActorsToIgnore.Add(CharacterOwner);
				ECollisionChannel TraceChannel = ECC_Visibility;
				EDrawDebugTrace::Type TraceType = (bDebugProne ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None);
				FVector StartTrace = ShapeComponent->GetComponentLocation();
				StartTrace.Z += 30.f;
				FVector EndTrace = StartTrace + Delta * 180;
				bHit = UKismetSystemLibrary::LineTraceSingle(GetWorld(), StartTrace, EndTrace, UEngineTypes::ConvertToTraceType(TraceChannel), false, ActorsToIgnore,
					TraceType, LineCheckHitResult, true, FLinearColor::Blue, FLinearColor::Black);
				if (bHit && LineCheckHitResult.ImpactNormal.Z > 0.5f)
				{
					bCanHaveSecondCheck = true;
				}
			}
			else
			{
				bCanHaveSecondCheck = true;
			}
		}

		if (bCanHaveSecondCheck)
		{
			FHitResult HitResult2;
			TraceStart.Z += ExtraCollisionComponentStep;
			TraceEnd = TraceStart + Delta;
			bBlocked = SweepCollisionComponentEx(ShapeComponent, TraceStart, TraceEnd, Delta, HitResult2);
			if (bBlocked)
			{
				float TraceDistance = ShapeComponent->GetCollisionShape().GetExtent().GetMax();
				TraceStart = ShapeComponent->GetComponentLocation() - ShapeComponent->GetForwardVector() * TraceDistance;
				TraceEnd = ShapeComponent->GetComponentLocation() + ShapeComponent->GetForwardVector() * TraceDistance;
				ECollisionChannel TraceChannel = ECC_Visibility;
				TArray<AActor*> ActorsToIgnore;
				ActorsToIgnore.Add(CharacterOwner);
				EDrawDebugTrace::Type TraceType = (bDebugProne ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None);
				UKismetSystemLibrary::SphereTraceSingle(GetWorld(), TraceStart, TraceEnd, ProneHalfHeight, UEngineTypes::ConvertToTraceType(TraceChannel), false, ActorsToIgnore, TraceType, LineOutHit, true, FLinearColor::Blue, FLinearColor::Red);
			}
		}
	}

	return bBlocked;
}

bool UNeonCharacterMovementComponentBase::SweepCollisionComponentEx(UShapeComponent* ShapeComponent, FVector TraceStart, FVector TraceEnd, const FVector& Delta, FHitResult& OutHit)
{
	const FQuat InitialRotationQuat = ShapeComponent->GetComponentTransform().GetRotation();
	FVector ShapeExtent = ShapeComponent->GetCollisionShape().GetExtent();
	ECollisionChannel TraceChannel = ECC_Visibility;

	EDrawDebugTrace::Type TraceType = (bDebugProne ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None);
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(CharacterOwner);

	bool const bHadBlockingHit = UKismetSystemLibrary::CapsuleTraceSingleWithRotation(
		GetWorld(), TraceStart, InitialRotationQuat, TraceEnd, ShapeComponent->GetCollisionShape().GetCapsuleRadius(), ShapeComponent->GetCollisionShape().GetCapsuleHalfHeight(), UEngineTypes::ConvertToTraceType(TraceChannel), 
		false,ActorsToIgnore, TraceType, OutHit, true, FLinearColor::Green, FLinearColor::Red);
	return bHadBlockingHit;
}

#pragma endregion

#pragma region [Path Request]

void UNeonCharacterMovementComponentBase::RequestRootMotionMove(const FVector& MoveDirection)
{
	if (bUseVirtualRootMotion && GetOwnerRole() == ROLE_Authority)
	{
		if (!FAISystem::IsValidDirection(MoveDirection))
		{
			StopMovement();
			return;
		}
		
		if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner()))
		{
			if (const AAIController* AIController = Cast<AAIController>(Character->GetController()))
			{
				FVector FocalPoint = AIController->GetFocalPoint();
				bool bHasValidFocalPoint = FAISystem::IsValidLocation(FocalPoint);
				// 有Focus点的时候，且轴向移动时，使用单方向向前移动移动
				if (bHasValidFocalPoint && Character->IsPivotalRotationMode4GameplayTag())
				{
					StartMovement(EInputDirection::Forward);
					return;
				}
			}
		}
		
		const FVector CurrentForward = GetForwardVector().GetSafeNormal2D();
		EInputDirection NewInputDirection = UE::NeonAI::CalculateInputDirection(CurrentForward, MoveDirection);
		StartMovement(NewInputDirection);
	}
}

bool UNeonCharacterMovementComponentBase::IsPathRequestBlocked() const
{
	if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner()))
	{
		if (Character->IsPathRequestBlocked())
		{
			return true;
		}
	}

	return false;
}

#pragma endregion

#pragma region Walking
void UNeonCharacterMovementComponentBase::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	if (MovementMode != MOVE_Jumping)
	{
		ClearJumpState();
	}

	if (MovementMode == MOVE_Falling)
	{
		FallStartHeight = GetOwner()->GetActorLocation().Z;
		bHasBroadcastPredictLanding = false;
	}
	else if (MovementMode == MOVE_Jumping)
	{
		FallStartHeight = GetOwner()->GetActorLocation().Z;
	}
	 else if (MovementMode != MOVE_Walking)
	{
		ClearFootData();
	}

	if (!IsMovingOnGround())
	{
		CurrentSlopeAngle = 0.f;
	}
}

void UNeonCharacterMovementComponentBase::OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity)
{
	if (!bEnableFootEffect)
	{
		return;
	}

	if (GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (nullptr == CharacterOwner || !CharacterOwner->IsA(ALyraCharacter::StaticClass()) || nullptr == CharacterOwner->GetMesh() || nullptr == FootEffect)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = CharacterOwner->GetMesh();
	if (IsMovingOnGround())
	{
		FVector CurrentFootLLocation = MeshComp->GetSocketLocation(FootLName);
		if (FootLUpLocation.Z <= CurrentFootLLocation.Z)
		{
			FootLUpLocation = CurrentFootLLocation;
		}
		else
		{
			if (bDebugFootEffect)
			{
				NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("ZLF->FootLUpLocation.Z:%f,  CurrentFootLLocation.Z:%f, CurrentFloor.HitResult.ImpactPoint.Z:%f, Up2DownZ:%f, Down2Floor:%f"),
					FootLUpLocation.Z, CurrentFootLLocation.Z, CurrentFloor.HitResult.ImpactPoint.Z,
					FootLUpLocation.Z - CurrentFootLLocation.Z, FMath::Abs(CurrentFootLLocation.Z - CurrentFloor.HitResult.ImpactPoint.Z))
			}


			if (FootLUpLocation.Z - CurrentFootLLocation.Z >= Foot2FloorUpZ && FMath::Abs(CurrentFootLLocation.Z - CurrentFloor.HitResult.ImpactPoint.Z) <= Foot2FloorDownZ)
			{
				if (GetWorld()->GetTimeSeconds() - FootLEffectTime >= FootCoolDown)
				{
					FootLEffectTime = GetWorld()->GetTimeSeconds();

					UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
						CharacterOwner,
						FootEffect,
						CurrentFloor.HitResult.ImpactPoint,
						UKismetMathLibrary::MakeRotFromZ(CurrentFloor.HitResult.Normal)
					);
				}
				FootLUpLocation = CurrentFootLLocation;
			}
		}

		FVector CurrentFootRLocation = MeshComp->GetSocketLocation(FootRName);
		if (FootRUpLocation.Z <= CurrentFootRLocation.Z)
		{
			FootRUpLocation = CurrentFootRLocation;
		}
		else
		{
			if (bDebugFootEffect)
			{
				NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("ZLF->FootRUpLocation.Z:%f,  CurrentFootLLocation.Z:%f, CurrentFloor.HitResult.ImpactPoint.Z:%f, Up2DownZ:%f, Down2Floor:%f"),
					FootRUpLocation.Z, CurrentFootLLocation.Z, CurrentFloor.HitResult.ImpactPoint.Z,
					FootRUpLocation.Z - CurrentFootLLocation.Z, FMath::Abs(CurrentFootLLocation.Z - CurrentFloor.HitResult.ImpactPoint.Z))
			}

			if (FootRUpLocation.Z - CurrentFootRLocation.Z >= Foot2FloorUpZ && FMath::Abs(CurrentFootRLocation.Z - CurrentFloor.HitResult.ImpactPoint.Z) <= Foot2FloorDownZ)
			{
				if (GetWorld()->GetTimeSeconds() - FootREffectTime >= FootCoolDown)
				{
					FootREffectTime = GetWorld()->GetTimeSeconds();

					UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
						CharacterOwner,
						FootEffect,
						CurrentFloor.HitResult.ImpactPoint,
						UKismetMathLibrary::MakeRotFromZ(CurrentFloor.HitResult.Normal)
					);
				}
				FootRUpLocation = CurrentFootRLocation;
			}
		}
	}
}

void UNeonCharacterMovementComponentBase::ClearFootData()
{
	FootLUpLocation = FVector::ZeroVector;
	FootLCurrentLocation = FVector::ZeroVector;

	FootRUpLocation = FVector::ZeroVector;
	FootRCurrentLocation = FVector::ZeroVector;
}

void UNeonCharacterMovementComponentBase::PhysWalking(float deltaTime, int32 Iterations)
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysWalking Start: MovementMode:%d, ActorLocation:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString());
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysWalking Start: MovementMode:%d, ActorLocation:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString());
#endif
	}


	Super::PhysWalking(deltaTime, Iterations);

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement())
	{
		NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("PhysWalking End: MovementMode:%d, ActorLocation:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString());
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonCMC, Log, TEXT("PhysWalking End: MovementMode:%d, ActorLocation:%s"), (int32)MovementMode, *UpdatedComponent->GetComponentLocation().ToString());
#endif
	}
	
	// Calculate current slope pitch angle
	const FVector FloorZAxis = CurrentFloor.HitResult.ImpactNormal;
	const FVector FloorXAxis = Velocity.ToOrientationQuat().GetRightVector() ^ FloorZAxis;
	CurrentSlopeAngle = 90.f - FMath::RadiansToDegrees(FMath::Acos(FloorXAxis | -GetGravityDirection()));
	
	if (!CVarVirtualMotionMatching_EnableSlopeSpeed.GetValueOnAnyThread())
	{
		return;
	}
	
	if (const FRichCurve* SpeedCurve = SlopeSpeedScaleCurve.GetRichCurveConst())
	{
		const float NewSpeedRatio = SpeedCurve->Eval(CurrentSlopeAngle);
		if (!FMath::IsNearlyEqual(NewSpeedRatio, TargetSlopeSpeedRatio))
		{
			TargetSlopeSpeedRatio = NewSpeedRatio;
			DistributeSpeedScale(TargetSpeedRatio * TargetSlopeSpeedRatio);
		}
	}
	
#if 0 // 会影响动画倍率 先关闭
	if (const FRichCurve* StrideCurve = SlopeStrideScaleCurve.GetRichCurveConst())
	{
		const float NewSpeedRatio = StrideCurve->Eval(CurrentSlopeAngle);
		if (!FMath::IsNearlyEqual(NewSpeedRatio, StrideScale))
		{
			StrideScale = NewSpeedRatio;
			RateScale = CachedSpeedScaleRatio / StrideScale;
		}
	}
#endif
	
	if (CVarVirtualMotionMatching_DebugSlope.GetValueOnAnyThread())
	{
		FString theDebugString = FString::Printf(TEXT("SlopeAngle: %f, TargetSlopeSpeedRatio: %f"), CurrentSlopeAngle, TargetSlopeSpeedRatio);
		UKismetSystemLibrary::PrintString(this, theDebugString, true, true, FLinearColor::Red, 0.f);
	}
}

void UNeonCharacterMovementComponentBase::PrintSpeedInfo() const
{
	if (!CharacterOwner)
	{
		return;
	}

	// 过滤检查：1=只显示AI，2=只显示玩家，3=全显示
	int32 DebugMode = CVarCMC_DebugSpeedInfo.GetValueOnAnyThread();
	bool bIsAI = CharacterOwner->IsA(ANeonAICharacter::StaticClass());
	bool bIsPlayer = !bIsAI;

	if (DebugMode == 1 && !bIsAI)
	{
		return; // 只显示AI，但当前是玩家
	}
	if (DebugMode == 2 && !bIsPlayer)
	{
		return; // 只显示玩家，但当前是AI
	}

	FString OwnerName = CharacterOwner->GetName();
	float CurrentMaxSpeed = GetMaxSpeed();
	float CurrentVelocity = Velocity.Size2D();

	// 根据角色名称生成颜色（哈希）
	uint32 NameHash = GetTypeHash(OwnerName);
	uint8 R = (NameHash & 0xFF0000) >> 16;
	uint8 G = (NameHash & 0x00FF00) >> 8;
	uint8 B = (NameHash & 0x0000FF);
	// 提高亮度，避免太暗
	R = FMath::Max(R, uint8(100));
	G = FMath::Max(G, uint8(100));
	B = FMath::Max(B, uint8(100));
	FColor DebugColor(R, G, B);

	FString DebugMessage = FString::Printf(
		TEXT("[%s] MaxWalkSpeed:%.2f | SpeedScale:%.3f | StrideScale:%.3f | GetMaxSpeed():%.2f | Velocity:%.2f cm/s"),
		*OwnerName, MaxWalkSpeed, RateScale, StrideScale, CurrentMaxSpeed, CurrentVelocity
	);

	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 0.f, DebugColor, DebugMessage);
}

#pragma endregion


#pragma region Rope
void UNeonCharacterMovementComponentBase::PhysRoping(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(CharacterBase->GetAbilitySystemComponent());
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	const FPredictionMontageInfo& PredictionMontageInfo = LyraAbilitySystemComponent->GetReplicatedPredictionMontageInfo();

	if (PredictionMontageInfo.CurrCharacterRopeStep == 0 || PredictionMontageInfo.CurrCharacterRopeStep == 2)
	{
		// 上绳索或者下绳索
		RestorePreAdditiveRootMotionVelocity();

		if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
		{
			if (bCheatFlying && Acceleration.IsZero())
			{
				Velocity = FVector::ZeroVector;
			}
			const float Friction = 0.5f * GetPhysicsVolume()->FluidFriction;
			// 
			CalcAnimatedMotionVelocity(deltaTime, Friction, true, GetMaxBrakingDeceleration());
			// CalcVelocity(deltaTime, Friction, true, GetMaxBrakingDeceleration());
		}

		ApplyRootMotionToVelocity(deltaTime);

		Iterations++;
		bJustTeleported = false;

		FVector OldLocation = UpdatedComponent->GetComponentLocation();
		const FVector Adjusted = Velocity * deltaTime;
		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(Adjusted, UpdatedComponent->GetComponentQuat(), true, Hit);

		if (Hit.Time < 1.f)
		{
			const FVector VelDir = Velocity.GetSafeNormal();
			const float UpDown = VelDir | GetGravityDirection();

			bool bSteppedUp = false;
			if ((FMath::Abs(GetGravitySpaceZ(Hit.ImpactNormal)) < 0.2f) && (UpDown < 0.5f) && (UpDown > -0.2f) && CanStepUp(Hit))
			{
				const FVector::FReal StepZ = GetGravitySpaceZ(UpdatedComponent->GetComponentLocation());
				bSteppedUp = StepUp(GetGravityDirection(), Adjusted * (1.f - Hit.Time), Hit);
				if (bSteppedUp)
				{
					const FVector::FReal LocationZ = GetGravitySpaceZ(UpdatedComponent->GetComponentLocation()) + (GetGravitySpaceZ(OldLocation) - StepZ);
					SetGravitySpaceZ(OldLocation, LocationZ);
				}
			}

			if (!bSteppedUp)
			{
				//adjust and try again
				HandleImpact(Hit, deltaTime, Adjusted);
				SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
			}
		}

		if (!bJustTeleported && !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
		{
			Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
		}
	}
	else
	{
		double MaxSpeed = GetMaxSpeed();
		FVector ActorLocation = CharacterOwner->GetActorLocation();

		FRotator ActorRotation = (RopeTargetLocation - ActorLocation).Rotation();
		ActorRotation.Pitch = 0.f;
		ActorRotation.Roll = 0.f;
		ActorRotation.Normalize();

		// FVector TargetLocation = ActorLocation + MaxSpeed * deltaTime * ActorRotation.Vector();

		const FVector Adjusted = MaxSpeed * deltaTime * ActorRotation.Vector();
		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(Adjusted, UpdatedComponent->GetComponentQuat(), true, Hit);


		if (Hit.bBlockingHit)
		{
			FNeonGameplayAbilityTargetData_RopeStepEvent* RopeStepEvent = new FNeonGameplayAbilityTargetData_RopeStepEvent();
			RopeStepEvent->HitResult = Hit;
			RopeStepEvent->RopeStepEvent = 1;

			FGameplayEventData NewEventData;
			FGameplayAbilityTargetDataHandle TargetData;;
			TargetData.Add(RopeStepEvent);
			NewEventData.TargetData = TargetData;

			LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagHeroRopeStepEvent(), &NewEventData);
		}
		else
		{
			ActorLocation = CharacterOwner->GetActorLocation();
			if ((ActorLocation - RopeTargetLocation).SizeSquared() <= 100.f)
			{
				FNeonGameplayAbilityTargetData_RopeStepEvent* RopeStepEvent = new FNeonGameplayAbilityTargetData_RopeStepEvent();
				RopeStepEvent->HitResult = Hit;
				RopeStepEvent->RopeStepEvent = 2;

				FGameplayEventData NewEventData;
				FGameplayAbilityTargetDataHandle TargetData;;
				TargetData.Add(RopeStepEvent);
				NewEventData.TargetData = TargetData;

				LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagHeroRopeStepEvent(), &NewEventData);
			}
		}
	}
}
#pragma endregion


// UE_ENABLE_OPTIMIZATION_SHIP
