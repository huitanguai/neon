// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAICharacterMovementComponent.h"

#include "AbilitySystemComponent.h"
#include "Base/Components/NeonJumpDataAsset.h"
#include "AbilitySystemGlobals.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "VisualLogger/VisualLogger.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetMathLibrary.h"
#include "NeonAIPathFollowingComponent.h"
#include "Tools/NeonLogSetting.h"
#include "MotionWarpingComponent.h"
namespace  UE::NeonAI
{
	float DefaultDirChangeFrequencyLimit = 0.5f;
	FAutoConsoleVariableRef CVarDefaultDirChangeFrequencyLimit(TEXT("neon.ai.DefaultDirChangeFrequencyLimit"), DefaultDirChangeFrequencyLimit, TEXT(""), ECVF_Default);

	bool bEnablePendingMovementPattern = false;
	FAutoConsoleVariableRef CVarEnablePendingMovementPattern(TEXT("neon.ai.EnablePendingMovementPattern"), bEnablePendingMovementPattern, TEXT(""), ECVF_Default);

	int32 DebugMovementMoveStairNum = 0;
	FAutoConsoleVariableRef CVarDebugMovementMoveStairNum(TEXT("neon.ai.DebugMovementMoveStairNum"), DebugMovementMoveStairNum, TEXT("1 is up stair 2 is down stair."), ECVF_Default);
}


UNeonAIMovementConfigAsset::UNeonAIMovementConfigAsset()
{
	
}

void UNeonAIMovementConfigAsset::ApplyConfig(AActor* InActor)
{
	if (ACharacter* Character = Cast<ACharacter>(InActor))
	{
		if (UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(Character->GetMovementComponent()))
		{
			MovementComponent->SetMovementConfigAsset(this);
		}
	}
	else if (UNeonAICharacterMovementComponent* MovementComponent = InActor->GetComponentByClass<UNeonAICharacterMovementComponent>())
	{
		MovementComponent->SetMovementConfigAsset(this);
	}
}

#pragma region [Editor Logic]

#if WITH_EDITOR
void UNeonAIMovementConfigAsset::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.MemberProperty->GetName() == GET_MEMBER_NAME_CHECKED(UNeonAIMovementConfigAsset, MovementPatternList))
	{
		for (auto& MovementPatternConfig : MovementPatternList)
		{
			FString PostureTag = MovementPatternConfig.PostureTag.GetTagLeafName().ToString();
			FString GaitTag = MovementPatternConfig.GaitTag.GetTagLeafName().ToString();
			MovementPatternConfig.MovementPatternPresetName = FName(FString::Printf(TEXT("%s.%s"), *PostureTag, *GaitTag));
		}
	}
}
#endif

void UNeonAICharacterMovementComponent::PostLoad()
{
	Super::PostLoad();
	for (auto& MovementPatternConfig : MovementPatternList)
	{
		FString PostureTag = MovementPatternConfig.PostureTag.GetTagLeafName().ToString();
		FString GaitTag = MovementPatternConfig.GaitTag.GetTagLeafName().ToString();
		MovementPatternConfig.MovementPatternPresetName = FName(FString::Printf(TEXT("%s.%s"), *PostureTag, *GaitTag));
	}
}

#if WITH_EDITOR
void UNeonAICharacterMovementComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.MemberProperty->GetName() == GET_MEMBER_NAME_CHECKED(UNeonAICharacterMovementComponent, MovementPatternList))
	{
		for (auto& MovementPatternConfig : MovementPatternList)
		{
			FString PostureTag = MovementPatternConfig.PostureTag.GetTagLeafName().ToString();
			FString GaitTag = MovementPatternConfig.GaitTag.GetTagLeafName().ToString();
			MovementPatternConfig.MovementPatternPresetName = FName(FString::Printf(TEXT("%s.%s"), *PostureTag, *GaitTag));
		}
	}
}
#endif

#pragma endregion [Editor Logic]

UNeonAICharacterMovementComponent::UNeonAICharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UNeonAICharacterMovementComponent::InitializeComponent()
{
	Super::InitializeComponent();
	AIOwner = Cast<ANeonAICharacter>(GetOwner());
}

void UNeonAICharacterMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeMovementPattern();
}

void UNeonAICharacterMovementComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                      FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickPendingMovementPattern();
}

void UNeonAICharacterMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	constexpr bool bUsePushModel = true;
	FDoRepLifetimeParams ReplicatedMovementParams{COND_SimulatedOnly, REPNOTIFY_OnChanged, bUsePushModel};
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAICharacterMovementComponent, CurrentMovementPattern, ReplicatedMovementParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAICharacterMovementComponent, CurrentMovementPatternPresetName, ReplicatedMovementParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAICharacterMovementComponent, JumpTargetLocation, ReplicatedMovementParams);
}

float UNeonAICharacterMovementComponent::GetGravityZ() const
{
	return UCharacterMovementComponent::GetGravityZ();
}

void UNeonAICharacterMovementComponent::StopMovementImmediately()
{
	Super::StopMovementImmediately();
	if (bUseVirtualRootMotion)
	{
		StopMovement();
	}
}

void UNeonAICharacterMovementComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	bHasPendingReplicatedMovementPattern = false;
	PendingMovementPatternPresetName = NAME_None;
	bDisabledControllerRotationUpdateWhenPendingMovementPattern = false;
	InitializeMovementPattern();
	NeonPool_ResetTickFromCDO(this, false);
	SetComponentTickEnabled(true);
	if (bUseRVOAvoidance) SetAvoidanceEnabled(true); // 现在会有Gameplay逻辑影响避障的开启与否，进出池时要还原

	if (PoolingRequestType == ENeonPoolingRequestType::Authority)
	{
		SetDefaultMovementMode();
		const UNeonAICharacterMovementComponent* CDO = GetDefault<UNeonAICharacterMovementComponent>();
		AvoidanceConsiderationRadius = CDO->AvoidanceConsiderationRadius;
		SetAvoidanceEnabled(true);
		SetAvoidanceGroup(CDO->AvoidanceGroup.Packed);
	}
}

void UNeonAICharacterMovementComponent::PrepareForPooling(
	const ENeonPoolingRequestType PoolingRequestType)
{
	SetComponentTickEnabled(false);
	if (PoolingRequestType == ENeonPoolingRequestType::Authority)
	{
		DisableMovement();
		ClearPendingMovementPattern();
	}

	// 清理VMM RuntimeData
	bHasPlayerInput = false;
	PhysicsRotationFrame = 0;
	DirectionWeight = FVector(1.f);
	MovementRotation = FRotator::ZeroRotator;
	LastMovementRotation = FRotator::ZeroRotator;
	InputRotation = FRotator::ZeroRotator;
	LastInputRotation = FRotator::ZeroRotator;
	MovementDirection = EAngleDirection::MAX;
	LastMovementDirection = EAngleDirection::MAX;
	MovementCardinalDirection = ECardinalDirection::MAX;
	LastMovementCardinalDirection = ECardinalDirection::MAX;
}

void UNeonAICharacterMovementComponent::SetMovementConfigAsset(UNeonAIMovementConfigAsset* InMovementConfigAsset)
{
	if (InMovementConfigAsset && MovementConfigAsset != InMovementConfigAsset)
	{
		MovementConfigAsset = InMovementConfigAsset;
		
		if (HasBegunPlay())
		{
			InitializeMovementPattern();
		}
	}
}

void UNeonAICharacterMovementComponent::RequestRootMotionMove(const FVector& MoveDirection)
{
	if (bUseVirtualRootMotion && GetOwnerRole() == ROLE_Authority)
	{
		if (FAISystem::IsValidDirection(MoveDirection))
		{
			if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
			{
				if (AAIController* AIController = Cast<AAIController>(AICharacter->GetController()))
				{
					
					FVector FocalPoint = AIController->GetFocalPoint();
					bool bHasValidFocalPoint = FAISystem::IsValidLocation(FocalPoint);
					AIController->UpdateControlRotation(0,false);//@FZJ:rotation有可能未被调用导致时序问题，所以增加一个刷新
					// 有Focus点的时候，且轴向移动时，使用单方向向前移动移动
					if (bHasValidFocalPoint && AICharacter->IsPivotalRotationMode4GameplayTag())
					{
						StartMovement(EInputDirection::Forward);
						CachedMoveDirection = MoveDirection;
						return;
					}

					const double CurrentTimeStamp = GetWorld()->GetTimeSeconds();
					
					if (CachedMoveDirection.Equals(MoveDirection,0.01f))
					{
						//@FZJ:这一段会导致destnation切换的时候 反应不及时
						const float DirChangeFrequencyLimit = FMath::Max(InputDirectionChangeFrequencyLimit, UE::NeonAI::DefaultDirChangeFrequencyLimit);
						if (DirChangeFrequencyLimit > 0.f)
						{
							if (CurrentTimeStamp - LastUpdateInputDirectionTime < DirChangeFrequencyLimit)
							{
								StartMovement(LastMoveInputDirection);
								return;
							}
						}
					}

					const FVector CurrentForward = AIController->GetControlRotation().Vector();//GetForwardVector().GetSafeNormal2D();
					float DeltaAngle = 0;
					EInputDirection NewInputDirection = UE::NeonAI::CalculateInputDirection(CurrentForward, MoveDirection,&DeltaAngle);
					StartMovement(NewInputDirection);
					LastUpdateInputDirectionTime = CurrentTimeStamp;
					LastMoveInputDirection = NewInputDirection;
					CachedMoveDirection = MoveDirection;
#if ENABLE_VISUAL_LOG
					const FString InputDirectionString = StaticEnum<EInputDirection>()->GetNameStringByIndex(static_cast<int32>(NewInputDirection));

					const FString RorationModeString = Cast<ANeonAICharacter>(GetOwner()) ? Cast<ANeonAICharacter>(GetOwner())->GetCurrentRotationModeGameplayTag().ToString() : TEXT("None");
					UE_VLOG_UELOG(GetOwner(), LogNeonAI, Verbose, TEXT("RequestRootMotionMove: %s, %s,Angle:%f"), *InputDirectionString, *RorationModeString, DeltaAngle);
#endif
				}
			}

		}
		else
		{
			LastUpdateInputDirectionTime = -1.f;
			StopMovement();	
		}
	}
}

void UNeonAICharacterMovementComponent::ResponseInputDirection(const EInputDirection InInputDirection, const FRotator InInputRotation)
{
	Super::ResponseInputDirection(InInputDirection, InInputRotation);
}

float UNeonAICharacterMovementComponent::GetAcceptableRadius(bool bMaxDist) const
{
	float AcceptableRadius = -1.f;

	if (MovementAcceptableRadiusDelegate.IsBound())
	{
		AcceptableRadius =  MovementAcceptableRadiusDelegate.Execute(bMaxDist);
	}

	// Simple predict blend out...
	if (AcceptableRadius < 0.f)
	{
		AcceptableRadius = Velocity.Size() * 0.2f;
	}

	return AcceptableRadius;
}


#pragma region [Movement Pattern]



void UNeonAICharacterMovementComponent::InitializeMovementPattern()
{
	CachedMovementPattern.Reset();

	if (MovementConfigAsset)
	{
		MovementPatternList = MovementConfigAsset->MovementPatternList;
		DefaultMovementPatternPresetName = MovementConfigAsset->DefaultMovementPatternPresetName;
		//DefaultMovementPattern = FGameplayTag::RequestGameplayTag(DefaultMovementPatternPresetName, false);
	}

	for (const FAIMovementPattern& MovementPatternConfig : MovementPatternList)
	{
		if (!MovementPatternConfig.MovementPatternPresetName.IsNone())
		{
			CachedMovementPattern.Add(MovementPatternConfig.MovementPatternPresetName, MovementPatternConfig);
		}
	}
	
	FName DefaultPatternName = DefaultMovementPatternPresetName;
	// 更新NeonCharacterBase上的默认姿态、步态信息
	if (CachedMovementPattern.Contains(DefaultPatternName))
	{
		if (AIOwner)
		{
			AIOwner->SetDefaultStanceGameplayTag(CachedMovementPattern[DefaultPatternName].PostureTag);
			AIOwner->SetDefaultGaitGameplayTag(CachedMovementPattern[DefaultPatternName].GaitTag);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIMovement, Error, TEXT("%s Not Found %s In MovementPatternList"), *GetNameSafe(GetOwner()), *DefaultPatternName.ToString());
	}

	FName TargetMovementPattern = NAME_None;
	// 客户端同步的移动模式，对应的移动配置同步较晚，需要在移动配置同步后再进行更新
	if (bHasPendingReplicatedMovementPattern)
	{
		bHasPendingReplicatedMovementPattern = false;
		TargetMovementPattern = CurrentMovementPatternPresetName;
	}
	else if (GetOwnerRole() == ROLE_Authority)
	{
		TargetMovementPattern = DefaultMovementPatternPresetName;
	}
	
	if (TargetMovementPattern != NAME_None)
	{
		bEnableMovementPatternTransitionCheck = false;
		UpdateMovementPattern(TargetMovementPattern);
		bEnableMovementPatternTransitionCheck = true;
	}
}

FVector UNeonAICharacterMovementComponent::GetJumpTargetLocation() const
{
	return JumpTargetLocation;
}

void UNeonAICharacterMovementComponent::OnMovementPatternChanged(const FAIMovementPattern& OldMovementPatternConfig, const FAIMovementPattern& NewMovementPatternConfig)
{
	// 更新相关移动信息
	MaxWalkSpeed = NewMovementPatternConfig.MaxWalkSpeed;
	RotationRate.Yaw = NewMovementPatternConfig.YawRotateRate;
	InputDirectionChangeFrequencyLimit = NewMovementPatternConfig.InputDirectionChangeFrequencyLimit;

	if (GetOwnerRole() == ROLE_Authority)
	{
		// VMM 动画姿态更新
		if (ensureMsgf(AIOwner != nullptr, TEXT("AIOwner Should Valid")))
		{
			AIOwner->SetStance4GameplayTag(NewMovementPatternConfig.PostureTag);
			AIOwner->SetGait4GameplayTag(NewMovementPatternConfig.GaitTag);
			NEON_UE_LOG(this, LogNeonAIMovement, Log, TEXT("%s movement pattern changed. %s, %s"), *GetNameSafe(AIOwner.Get()), *NewMovementPatternConfig.PostureTag.GetTagName().ToString(), *NewMovementPatternConfig.GaitTag.GetTagName().ToString());
		}
	}
	else
	{
		// 移动模式同步不再主动修改姿态相关内容
	}
}

void UNeonAICharacterMovementComponent::MoveAlongFloor(const FVector& InVelocity, float DeltaSeconds, FStepDownResult* OutStepDownResult/* = NULL*/)
{
	if (!CurrentFloor.IsWalkableFloor())
	{
		return;
	}

	// Move along the current floor
	const FVector Delta = ProjectToGravityFloor(InVelocity) * DeltaSeconds;
	FHitResult Hit(1.f);
	FVector RampVector = ComputeGroundMovementDelta(Delta, CurrentFloor.HitResult, CurrentFloor.bLineTrace);

	FVector PerStart = UpdatedComponent->GetComponentLocation();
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
					NEON_UE_LOG(this, LogNeonAIMovement, Log, TEXT("- StepUp (ImpactNormal %s, Normal %s"), *Hit.ImpactNormal.ToString(), *Hit.Normal.ToString());
					HandleImpact(Hit, LastMoveTimeSlice, RampVector);
					SlideAlongSurface(Delta, 1.f - PercentTimeApplied, Hit.Normal, Hit, true);
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAIMovement, Log, TEXT("+ StepUp (ImpactNormal %s, Normal %s"), *Hit.ImpactNormal.ToString(), *Hit.Normal.ToString());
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
	//@FZJ: 预判快速爬楼梯
	bEnableAdjustFloorHeight = true;
	if (bEnableMoveOnStairMovement && IsHorizontalMoving() && Velocity.Size() > MoveStairSpeed)
	{
		FHitResult FirstHit;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MoveAngleFloor_UpStair), false, CharacterOwner);
		FCollisionResponseParams ResponseParam;
		InitCollisionParams(QueryParams, ResponseParam);
		const ECollisionChannel CollisionChannel = UpdatedComponent->GetCollisionObjectType();
		FVector VelocityDir = FVector(Velocity.X, Velocity.Y, 0);
		VelocityDir.Normalize();
		//FCollisionShape CapsuleShape = CharacterOwner->GettCapsuleComponent()->GetCollisionShape(-2.f);
		//主要是方向,跟速度无关,所以要用固定距离
		FVector UpForcastDelta = VelocityDir * MoveUpStairTraceDist;
		FVector Start = PerStart;
		float PawnRadius, PawnHalfHeight;
		CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight); 
		FVector TraceStart = Start - FVector(0, 0, PawnHalfHeight - 2.f);
		FVector TraceEnd = TraceStart + UpForcastDelta;
		bool bBlockingHit = GetWorld()->LineTraceSingleByChannel(FirstHit, TraceStart, TraceEnd,/*FQuat;; Identity, */ CollisionChannel,/*CapsuleShape, */ QueryParams, ResponseParam); 
		if (UE::NeonAI::DebugMovementMoveStairNum)
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_SPHERE(GetOwner(), LogNeonAI, Log, FirstHit.ImpactPoint, 5.F, FColor::Red, TEXT("FirstHitPoint"));
			UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, TraceStart, TraceEnd, FColor::Red, TEXT("FirstTrace"));
#endif
		}

		if (bBlockingHit)
		{
			float DotValue = CurrentFloor.HitResult.Normal | FirstHit.ImpactNormal;
			if (UE::NeonAI::DebugMovementMoveStairNum)
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("MoveUp Stair DotValue: %f"), DotValue);
#endif
			}
			if (FirstHit.Component.IsValid() && FirstHit.Component->GetCollisionObjectType() == ECC_WorldStatic && (FMath::Abs(DotValue) < 0.9f || CurrentFloor.FloorDist > MAX_FLOOR_DIST))
			{
				//上楼梯
				if (CanStepUp(FirstHit) || (CharacterOwner->GetMovementBase() != NULL && CharacterOwner->GetMovementBase()->GetOwner() == Hit.GetActor()))
				{
					const FVector GravDir(0.f, 0.f, -1.f);
					const float InitialImpactZ = FirstHit.ImpactPoint.Z;
					if (InitialImpactZ > Start.Z + (PawnHalfHeight - PawnRadius))
						return;

					float StepTravelUpHeight = MaxStepHeight;
					float StepTravelDownHeight = MaxStepHeight * 1.2f;
					float PawnInitialFloorBaseZ = Start.Z - PawnHalfHeight;
					float PawnFloorPointZ = PawnInitialFloorBaseZ;

					if (IsMovingOnGround() && CurrentFloor.IsWalkableFloor())
					{
						const float FloorDist = FMath::Max(0.f, CurrentFloor.GetDistanceToFloor());
						PawnInitialFloorBaseZ = FloorDist;
						StepTravelUpHeight = FMath::Max(StepTravelUpHeight - FloorDist, 0.f);
					}

					FVector CheckStartPoint = FirstHit.Location + FVector(0, 0, PawnHalfHeight) - GravDir * StepTravelUpHeight;
					//第二次向前预测
					FVector CheckEndPoint = CheckStartPoint + VelocityDir * PawnRadius;
					float DebugTime = 0.2f;

					if (UE::NeonAI::DebugMovementMoveStairNum)
					{
#if ENABLE_VISUAL_LOG
						UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, CheckStartPoint, CheckEndPoint, FColor::Yellow, TEXT("SecondtTrace"));
#endif
					}


					bBlockingHit = GetWorld()->SweepSingleByChannel(Hit, CheckStartPoint, CheckEndPoint,
						FQuat::Identity, CollisionChannel, FCollisionShape::MakeCapsule(FVector(PawnRadius, PawnRadius, PawnHalfHeight)), QueryParams, ResponseParam);
					if (bBlockingHit)
					{
						//如果能 hit 到,就说明已经检测到了第二个台阶
						if (UE::NeonAI::DebugMovementMoveStairNum)
						{

#if ENABLE_VISUAL_LOG
							UE_VLOG_SPHERE(GetOwner(), LogNeonAI, Log, Hit.ImpactPoint, 5.F, FColor::Green, TEXT("SecondHitPoint"));
							UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, CheckStartPoint, CheckEndPoint, FColor::Green, TEXT("SecondHitArrow1"));
							UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, Start, Hit.ImpactPoint, FColor::Green, TEXT("SecondHitArrow2"));
#endif
							//DrawDebugCapsule(GetWorld(), Hit.Location, PawnHalfHeight, PawnRadius, FQuat::Identity, FColor::Purple, false, 10.f);
							//DrawDebugPoint(GetWorld(), Hit.ImpactPoint, 15.f, FColor::Purple, false, 10.f);
							//DrawDebugDirectionalArrow(GetWorld(), CheckStartPoint, CheckEndPoint, DebugTime, FColor::Purple, false, 10.f);
							//DrawDebugDirectionalArrow(GetWorld(), Start, Hit.ImpactPoint, DebugTime, FColor::Purple, false, 10.f);
						}
					}
					else
					{
						//否则，说明没有连续台阶，可以寻找落点。
						if (UE::NeonAI::DebugMovementMoveStairNum)
						{
#if ENABLE_VISUAL_LOG
							UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, CheckStartPoint, CheckStartPoint +GravDir*StepTravelDownHeight, FColor::Green, TEXT("SecondPlaneArrow"));
#endif
							//DrawDebugDirectionalArrow(GetWorld(), Start, Hit.ImpactPoint, DebugTime, FColor::Purple, false, 10.f);
						}
						bBlockingHit = GetWorld()->SweepSingleByChannel(Hit, CheckStartPoint, CheckStartPoint + GravDir * StepTravelDownHeight,
							FQuat::Identity, CollisionChannel, FCollisionShape::MakeCapsule(FVector(PawnRadius, PawnRadius, PawnHalfHeight)), QueryParams, ResponseParam);
					}

					const float HeightDiff = Hit.ImpactPoint.Z - Start.Z + PawnHalfHeight;
#if ENABLE_VISUAL_LOG
					UE_VLOG(GetOwner(), LogNeonAI, Log, TEXT("FinalMove HightDiff:%f"), HeightDiff);
#endif
					//必须得有高度差才行
					if (Hit.IsValidBlockingHit() && IsWalkable(Hit) && HeightDiff > StepUpMinHeightDiff)
					{
						FVector FinalMove = (Hit.Location - Start).GetSafeNormal() * Delta.Size() - RampVector;
						if (UE::NeonAI::DebugMovementMoveStairNum == 1)
						{
#if ENABLE_VISUAL_LOG
							UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, Hit.Location, Start, FColor::Blue, TEXT("FinalArrow"));
							UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, Start, Start + FinalMove, FColor::Orange, TEXT("FinalMove"));
#endif
							//DrawDebugDirectionalArrow(GetWorld(), Hit.Location, Start, DebugTime, FColor::Blue, false, 10.f);
							//DrawDebugDirectionalArrow(GetWorld(),
								/*Start,
								Start + FinalMove, DebugTime, FColor::Blue, false, 10.f);*/
						}
					SafeMoveUpdatedComponent(FinalMove, UpdatedComponent->GetComponentQuat(), true, Hit);
					bEnableAdjustFloorHeight = false;
					return;
					}
				}
			}
			else
			{

			}
		}
		else//只有前面没东西才是下楼梯
		{
			const FVector GravDir(0.f, 0.f, -1.f);
			/*float PawnRadius, PawnHalfHeight;
			CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);*/
			float StepTravelDownHeight = (MaxStepHeight + MAX_FLOOR_DIST) * 2.f; // MoveSpeed* DeltaSeconds* StepDownStairSpeedPercent; // (MaxStepHeight + MAX_FLOOR_DIST) * 2.f;
			//float PawnInitialFloorBaseZ = Start.Z - PawnHalfHeight;
			FVector PerforecastDelta = VelocityDir * MoveDownStairTraceDist;
			FVector CheckStart1Point = PerStart + PerforecastDelta;
			FVector CheckEnd1Point = CheckStart1Point + StepTravelDownHeight * GravDir;
			//if (EnableDebugMovement)
			//{
			//	//DrawDebugLine(GetWorld(), CheckStart1Point, CheckEnd1Point, FColor::Purple, false, 10.f);
			//
			//	//DrawDebugDirectionalArrow(GetWorld(), CheckStart1Point, CheckEnd1Point, 1.f, FColor::Yellow, false, 10.f);
			//bBlockingHit = GetWorld->LineTraceSingleByChannel(Hit, CheckStart1Point, CheckEnd1Point, CollisionChannel, QueryParams, ResponseParam);
			bBlockingHit = GetWorld()->SweepSingleByChannel(Hit, CheckStart1Point, CheckEnd1Point, FQuat::Identity, CollisionChannel,
				FCollisionShape::MakeCapsule(PawnRadius, PawnHalfHeight), QueryParams, ResponseParam);
			const float HeightDiff = (Hit.Location.Z - PerStart.Z);
			float DotValue = CurrentFloor.HitResult.Normal | Hit.ImpactNormal;
			if (UE::NeonAI::DebugMovementMoveStairNum)
			{
	#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("MoveDown Stair DotValue: %f"), DotValue);
				UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, CheckStart1Point, CheckEnd1Point, FColor::Green, TEXT("MoveDown Stair Trace Arrow1"));
	#endif
				//UE_LOG(LogDekuCharacterMovement, Log, TEXT("Down Stair DotValue:%f"), HeightDiff);
			}
			if (Hit.IsValidBlockingHit() && (HeightDiff < StepDownMinHeightDiff || CurrentFloor.FloorDist > MAX_FLOOR_DIST) /*&& (FMath::Abs(DotValue) < 0.9f || CurrentFloor.FloorDist > MAX_FLOOR_DIST) */)
			{
				/*FVector CheckStart2Point = PerStart + PerforecastDelta;
				FVector CheckEnd2Point = CheckStart2Point + StepTravelDownHeight*2.f * GravDir;
				FVector HitLocation = CheckEnd2Point;
				bBlockingHit = GetWorld->SweepSingleByChannel(Hit, CheckStart2Point, CheckEnd2Point, FQuat::Identity, CollisionChannel, FCollisionShape::MakeCapsule(10.f, PawnHalfHeight), QueryParams, ResponseParam);
				if (bBlockingHit)
				{
					HitLocation = Hit.Location;
				}
				*/
				const FVector MoveDelta = (Hit.Location - PerStart).GetSafeNormal() * Delta.Size() - RampVector /*+ GravDir * FMath::Max((Hit.Distance - MaxStepHeight), 0.f)*/;
				if (UE::NeonAI::DebugMovementMoveStairNum == 2)
				{
	#if ENABLE_VISUAL_LOG
					UE_VLOG_CAPSULE(GetOwner(), LogNeonAI, Log, Hit.Location, PawnHalfHeight, PawnRadius, FQuat::Identity,FColor::Green, TEXT("MoveDown Capsule"));
					UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, PerStart, PerStart + MoveDelta, FColor::Green, TEXT("MoveDown Stair FinalMove"));
	#endif
					//DrawDebugCapsule(GetWorld(), Hit.Location, PawnHalfHeight, 10.f, FQuat::Identity, FColor::Green, false, 10.f);
					//DrawDebugDirectionalArrow(GetWorld(), PerStart, PerStart + MoveDelta, 2.5f, FColor::Green, false, 10.f);
				}
				SafeMoveUpdatedComponent(MoveDelta, UpdatedComponent->GetComponentQuat(), true, Hit);
				bEnableAdjustFloorHeight = false;
				return;
			}
			else
			{
				if (UE::NeonAI::DebugMovementMoveStairNum == 2)
				{
	#if ENABLE_VISUAL_LOG
					UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, PerStart, CheckEnd1Point, FColor::Red, TEXT("MoveDown Stair Trace Arrow"));
	#endif
					//DrawDebugDirectionalArrow(GetWorld(), PerStart, CheckEnd1Point, 2.5f, FColor::Yellow, false, 10.f);
					//DrawDebugCapsule(GetWorld(), CheckEnd1Point, PawnHalfHeight, 10.f, FQuat::Identity, FColor::Yellow, false, 10.f);
				}
				return;
			}
		}


	}
}


void UNeonAICharacterMovementComponent::AdjustFloorHeight()
{
	if (bEnableAdjustFloorHeight)
	{
		Super::AdjustFloorHeight();
	}
}



void UNeonAICharacterMovementComponent::TickPendingMovementPattern()
{
	if (UE::NeonAI::bEnablePendingMovementPattern && GetOwnerRole() == ROLE_Authority && PendingMovementPatternPresetName != NAME_None)
	{
		UpdateMovementPatternPreset_Internal(PendingMovementPatternPresetName);
		ClearPendingMovementPattern();
	}
}

void UNeonAICharacterMovementComponent::SetPendingMovementPattern(FName NewMovementPatternPresetName)
{
	PendingMovementPatternPresetName = NewMovementPatternPresetName;
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		// 禁用AI控制器的朝向更新，避免朝向更新时移动
		if (bUseVirtualRootMotion && AIController->bSetControlRotationFromPawnOrientation)
		{
			AIController->bSetControlRotationFromPawnOrientation = false;
			bDisabledControllerRotationUpdateWhenPendingMovementPattern = true;
		}
	}
}

void UNeonAICharacterMovementComponent::ClearPendingMovementPattern()
{
	PendingMovementPatternPresetName = NAME_None;
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (bUseVirtualRootMotion && bDisabledControllerRotationUpdateWhenPendingMovementPattern)
		{
			AIController->bSetControlRotationFromPawnOrientation = true;
			bDisabledControllerRotationUpdateWhenPendingMovementPattern = false;
		}
	}
}

void UNeonAICharacterMovementComponent::UpdateMovementPatternPreset_Internal(const FName NewMovementPatternPresetName)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		if (NewMovementPatternPresetName != NAME_None &&
			NewMovementPatternPresetName != CurrentMovementPatternPresetName &&
			CachedMovementPattern.Contains(NewMovementPatternPresetName))
		{
			// TODO: 压缩同步数据至16位
			const FName LastMovementPatternPreset = CurrentMovementPatternPresetName;
			CurrentMovementPatternPresetName = NewMovementPatternPresetName;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentMovementPatternPresetName, this);
		
			const FAIMovementPattern& OldPattern = CachedMovementPattern.Contains(LastMovementPatternPreset) ? CachedMovementPattern[LastMovementPatternPreset] : FAIMovementPattern();
			const FAIMovementPattern& NewPattern = CachedMovementPattern[CurrentMovementPatternPresetName];
			OnMovementPatternChanged(OldPattern, NewPattern);
			K2_OnMovementPatternChanged.Broadcast(OldPattern, NewPattern);

#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("%s UpdateMovementPatternPreset_Internal %s"), *GetNameSafe(GetOwner()), *NewMovementPatternPresetName.ToString())
#endif
		}
		else
		{
			UE_VLOG_UELOG(GetOwner(), LogNeonAI, Verbose, TEXT("%s UpdateMovementPatternPreset_Internal %s failed current movement pattern is %s"), *GetNameSafe(GetOwner()), *NewMovementPatternPresetName.ToString(), *CurrentMovementPatternPresetName.ToString())
		}
	}
}

void UNeonAICharacterMovementComponent::OnRep_CurrentMovementPattern(FGameplayTag LastMovementPattern)
{
	FAIMovementPattern OldPattern = CachedMovementPattern.Contains(LastMovementPattern.GetTagName()) ? CachedMovementPattern[LastMovementPattern.GetTagName()] : FAIMovementPattern();
	if (CachedMovementPattern.Contains(CurrentMovementPattern.GetTagName()))
	{
		check(CachedMovementPattern.Contains(CurrentMovementPattern.GetTagName()));
		FAIMovementPattern NewPattern = CachedMovementPattern[CurrentMovementPattern.GetTagName()];
		
		OnMovementPatternChanged(OldPattern, NewPattern);
		K2_OnMovementPatternChanged.Broadcast(OldPattern, NewPattern);
	}
	else
	{
		bHasPendingReplicatedMovementPattern = true;
	}
}

void UNeonAICharacterMovementComponent::UpdateMovementPattern(FGameplayTag NewMovementPattern)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		if (CurrentMovementPattern != NewMovementPattern)
		{
			if (CachedMovementPattern.Contains(NewMovementPattern.GetTagName()))
			{
				FGameplayTag LastMovementPattern = CurrentMovementPattern;
				
				CurrentMovementPattern = NewMovementPattern;
				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentMovementPattern, this);
				
				FAIMovementPattern OldPattern = CachedMovementPattern.Contains(LastMovementPattern.GetTagName()) ? CachedMovementPattern[LastMovementPattern.GetTagName()] : FAIMovementPattern();
				FAIMovementPattern NewPattern = CachedMovementPattern[NewMovementPattern.GetTagName()];
				OnMovementPatternChanged(OldPattern, NewPattern);
				K2_OnMovementPatternChanged.Broadcast(OldPattern, NewPattern);
			}
		}
	}
}

void UNeonAICharacterMovementComponent::PhysicsLocallyRotation(float DeltaTime, float InIncrementalAngle)
{
	//自定义怪物的无RootMotion 旋转时候的选择。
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
	//移动的时候朝向目标移动的位置
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		const FVector MoveFocus = AIController->GetFocalPointForPriority(EAIFocusPriority::Move);
		theDesiredRotation.Yaw = (MoveFocus - CharacterOwner->GetActorLocation()).Rotation().Yaw;
		/*if (UNeonAIPathFollowingComponent* PathFollowingComponent = Cast<UNeonAIPathFollowingComponent>(AIController->GetPathFollowingComponent()))
		{
			if (PathFollowingComponent->IsAIUseSplineMoveTo())
			{
				InIncrementalAngle = 100.f;
			}
		}*/
	}

	CalculateDesiredRotation(theDesiredRotation);



	// Set desired rotation
	PhysicsDesiredRotation(DeltaTime, theDesiredRotation, InIncrementalAngle >= 0.f ? &InIncrementalAngle : nullptr);


}

void UNeonAICharacterMovementComponent::CalculateDesiredRotation(FRotator& OutRotation)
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
			
		}
	}
	else if (CharacterBase->IsTargetedRotationMode4GameplayTag() && !Velocity.IsNearlyZero())
	{
		//为靶向进行旋转纠正，使其移动能够朝向目标点。轴向不需要
	//if (ANeonAICharacter* NeonCharacter = Cast<ANeonAICharacter>(GetCharacterOwner()))
		if (AAIController* AIController = Cast<AAIController>(GetController()))
		{
			if (IsMovingOnGround())
			{
				/*const FVector CurrentForward = OutRotation.Vector();
				EInputDirection NewInputDirection = UE::NeonAI::CalculateInputDirection(CurrentForward, CachedMoveDirection);*/
				if (MovementRotation.Yaw != 0.f)
				{
					float RotateYaw = -MovementRotation.Yaw;
					FVector DestDirection = UKismetMathLibrary::RotateAngleAxis(CachedMoveDirection, RotateYaw, FVector::UpVector).GetSafeNormal2D();
					OutRotation = FMath::RInterpTo(CharacterBase->GetActorRotation(), DestDirection.Rotation(),GetWorld()->DeltaTimeSeconds, RotateDirectionAnlgeSpeed);
#if ENABLE_VISUAL_LOG
					UE_VLOG_ARROW(CharacterBase, LogNeonAI, Verbose, CharacterBase->GetActorLocation(),
						CharacterBase->GetActorLocation() + DestDirection * 400.f, FColor::Yellow, TEXT("Dest Face Rotation Target : RotateYaw:%f"), RotateYaw);
#endif
				}
				else if (UNeonAIPathFollowingComponent* PathFollowingComponent = Cast<UNeonAIPathFollowingComponent>(AIController->GetPathFollowingComponent()))
				{
					if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Moving)
					{
						const FVector CurrentTargetLocation = PathFollowingComponent->GetCurrentTargetLocation();
						FVector DestDirection = (CurrentTargetLocation - CharacterBase->GetActorLocation()).GetSafeNormal2D();
						OutRotation = DestDirection.Rotation();
#if ENABLE_VISUAL_LOG
						UE_VLOG_ARROW(CharacterBase, LogNeonAI, Verbose, CharacterBase->GetActorLocation(),
							CurrentTargetLocation, FColor::Yellow, TEXT("Current Face Rotation Foward: RotateYaw:%f,TargetLocation:%s"),
							OutRotation.Yaw, *CurrentTargetLocation.ToString());
#endif
					}

				}
				OutRotation.Pitch = OutRotation.Roll = 0.f;

			}
		}
		
	}
}

void UNeonAICharacterMovementComponent::PhysicsDesiredRotation(const float InDeltaSeconds, const FRotator& InDesiredRotation, const float* InIncrementalAngle /*= nullptr*/, FQuat* OutRotation /*= nullptr*/)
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
		//根据距离，计算旋转的乘数，一般来说是越近越快
		float RaotateMuliplier = 1.f;
		if (AAIController* AIController = Cast<AAIController>(GetController()))
		{
			if (UNeonAIPathFollowingComponent* PathFollowingComponent = Cast<UNeonAIPathFollowingComponent>(AIController->GetPathFollowingComponent()))
			{
				if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Moving)
				{
					const FVector CurrentTargetLocation = PathFollowingComponent->GetCurrentTargetLocation();
					float Dist2D = (CurrentTargetLocation - CharacterBase->GetActorLocation()).Size2D();
					const FRichCurve* RichCruve = UNeonAISettings::GetPtr()->RotateRateMultiplier_DistanceMapping.GetRichCurveConst();
					if (RichCruve && RichCruve->GetNumKeys() > 0)
					{
						RaotateMuliplier = RichCruve->Eval(Dist2D);
					}
				}
			}
		}
		// Get the circle angle additive value
		const float theAnimIncrementalAngle = (InIncrementalAngle != nullptr ? *InIncrementalAngle : RotationRate.Yaw)* RaotateMuliplier;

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

		UE_VLOG(this, LogNeonAIMovement, Log, TEXT("%llu, %hs, Rot: %s, Targetd: %d,RotateRate: %.2f,RotateMultiplier:%.2f ")
			, GFrameCounter, __FUNCTION__, *theNewRotation.Rotator().ToString()
			, static_cast<int32>(CharacterBase->IsTargetedRotationMode4GameplayTag())
			, theMaxIncrementalAngle
			, RaotateMuliplier);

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

void UNeonAICharacterMovementComponent::UpdateMovementPattern(const FName NewMovementPattern)
{
	if (bUseVirtualRootMotion)
	{
		UpdateMovementPatternPreset(NewMovementPattern);
	}
	else
	{
		UpdateMovementPattern(FGameplayTag::RequestGameplayTag(NewMovementPattern, false));
	}
}

void UNeonAICharacterMovementComponent::OnRep_MovementPatternPresetName(const FName LastMovementPatternPresetName)
{
	if (CachedMovementPattern.Contains(CurrentMovementPatternPresetName))
	{
		const FAIMovementPattern& OldPattern = CachedMovementPattern.Contains(LastMovementPatternPresetName) ? CachedMovementPattern[LastMovementPatternPresetName] : FAIMovementPattern();
		const FAIMovementPattern& NewPattern = CachedMovementPattern[CurrentMovementPatternPresetName];
		
		OnMovementPatternChanged(OldPattern, NewPattern);
		K2_OnMovementPatternChanged.Broadcast(OldPattern, NewPattern);
	}
	else
	{
		bHasPendingReplicatedMovementPattern = true;
	}
}

void UNeonAICharacterMovementComponent::OnRep_JumpTargetLocation(FVector LastJumpTargetLocation)
{
	if (!LastJumpTargetLocation.IsNearlyZero() && AIOwner)
	{
		if (UMotionWarpingComponent* WarpingComponent = AIOwner->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = JUMPTARGET_WARPTARGET_NAME;
			WarpingTarget.Location = LastJumpTargetLocation;
			FRotator TargetRotation = (LastJumpTargetLocation - AIOwner->GetActorLocation()).Rotation();
			WarpingTarget.Rotation = FRotator(0.f, TargetRotation.Yaw, 0.f);
			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
#if ENABLE_VISUAL_LOG
			UE_VLOG_ARROW(AIOwner, LogNeonAI, Verbose, AIOwner->GetActorLocation(), LastJumpTargetLocation, FColor::Orange, TEXT("JumpTarget"));
#endif
		}
	}
}

void UNeonAICharacterMovementComponent::SetJumpTargetLocation(const FVector LastJumpTargetLocation)
{
	JumpTargetLocation = LastJumpTargetLocation;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, JumpTargetLocation, this);

}

void UNeonAICharacterMovementComponent::ClearJumpTargetLocation()
{
	SetJumpTargetLocation(FVector::ZeroVector);
}

void UNeonAICharacterMovementComponent::UpdateMovementPatternPreset(FName NewMovementPatternPresetName)
{
	if (GetOwnerRole() == ROLE_Authority && NewMovementPatternPresetName != NAME_None)
	{
		if (!IsMovementPatternPresetValid(NewMovementPatternPresetName))
		{
#if WITH_EDITOR
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("%s, MovementPatternPresetName %s not found in the movement configuration, please check the monster movement config or modify the function calling config"), *GetNameSafe(AIOwner), *NewMovementPatternPresetName.ToString()));
#endif
			NEON_UE_LOG(this, LogNeonAIMovement, Error, TEXT("%hs, %s, MovementPatternPresetName %s not found in the movement configuration"), __FUNCTION__, *GetNameSafe(AIOwner), *NewMovementPatternPresetName.ToString());
 			return;
		}
		
		// TODO:添加动画Tag状态机控制
		if (bEnableMovementPatternTransitionCheck)
		{
			const bool bCurrentMovementPresetIsInjured = (AIOwner && AIOwner->GetCurrentStanceGameplayTag().ToString().Contains(TEXT("Injured"))) ||
				(PendingMovementPatternPresetName != NAME_None && PendingMovementPatternPresetName.ToString().Contains(TEXT("Injured")));
			const bool bNewMovementPresetIsInjured = NewMovementPatternPresetName.ToString().Contains(TEXT("Injured"));
			if (bCurrentMovementPresetIsInjured && !bNewMovementPresetIsInjured)
			{
				NEON_UE_LOG(this, LogNeonAIMovement, Log, TEXT("UpdateMovementPatternPreset_Internal: CurrentMovementPatternPresetName is Injured, %s is not Injured, can not switch to normal move pattern"), *NewMovementPatternPresetName.ToString());
				return;
			}
		}

		NEON_UE_LOG(this, LogNeonAIMovement, Verbose, TEXT("%hs, %s current preset(%s), new preset(%s)"), __FUNCTION__, *GetNameSafe(AIOwner), *CurrentMovementPatternPresetName.ToString(), *NewMovementPatternPresetName.ToString());

		if (UE::NeonAI::bEnablePendingMovementPattern)
		{
			if (NewMovementPatternPresetName != PendingMovementPatternPresetName && CachedMovementPattern.Contains(NewMovementPatternPresetName))
			{
				if (NewMovementPatternPresetName == CurrentMovementPatternPresetName)
				{
					ClearPendingMovementPattern();
				}
				else
				{
					SetPendingMovementPattern(NewMovementPatternPresetName);
				}
			}
		}
		else
		{
			UpdateMovementPatternPreset_Internal(NewMovementPatternPresetName);
		}
	}
}

bool UNeonAICharacterMovementComponent::IsMovementPatternPresetValid(FName MovementPatternPresetName) const
{
	return CachedMovementPattern.Contains(MovementPatternPresetName);
}

#pragma endregion [Movement Pattern]
