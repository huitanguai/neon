#include "NeonGameplayAbility_ObstacleCrossing.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_ObstacleCrossing.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "GameplayTagContainer.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "MotionWarpingComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/HitResult.h"
#include "CollisionShape.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_ObstacleCrossing)

// UE_DISABLE_OPTIMIZATION_SHIP

namespace LyraCharacter
{
	static bool bDrawObstacleCrossing = false;
	FAutoConsoleVariableRef CVar_DrawObstacleCrossing(TEXT("LyraCharacter.DrawObstacleCrossing"), bDrawObstacleCrossing, TEXT("draw the character's obstacle crossing info"), ECVF_Cheat);
};

UNeonGameplayAbility_ObstacleCrossing::UNeonGameplayAbility_ObstacleCrossing(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UNeonGameplayAbility_ObstacleCrossing::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	if (LyraCharacter->GetNeonCharacterState().bHoldGun)
	{
		return false;
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

bool UNeonGameplayAbility_ObstacleCrossing::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	if (nullptr == TriggerEventData)
	{
		return false;
	}

	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return false;
	}

	const FNeonGameplayAbilityTargetData_ObstacleCrossing* ObstacleCrossing = static_cast<const FNeonGameplayAbilityTargetData_ObstacleCrossing*>(TriggerEventData->TargetData.Get(0));
	if (ObstacleCrossingAnimations.Num() <= 0)
	{
		return false;
	}

	bool bSuperResult = Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);

	bool bResult = false;
	for (int i = 0; i < ObstacleCrossingAnimations.Num(); ++i)
	{
		if (ObstacleCrossingAnimations[i].StartHeight <= ObstacleCrossing->ObstacleHeight && ObstacleCrossing->ObstacleHeight <= ObstacleCrossingAnimations[i].EndHeight)
		{
			if (ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Run || ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Walk)
			{
				if (ObstacleCrossing->FootType == 0)
				{
					if (nullptr != ObstacleCrossingAnimations[i].RunLeftAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
				else
				{
					if (nullptr != ObstacleCrossingAnimations[i].RunRightAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
			}
			else if (ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Sprint)
			{
				if (ObstacleCrossing->FootType == 0)
				{
					if (nullptr != ObstacleCrossingAnimations[i].SprintLeftAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
				else
				{
					if (nullptr != ObstacleCrossingAnimations[i].SprintRightAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
			}
			else
			{
				if (ObstacleCrossing->FootType == 0)
				{
					if (nullptr != ObstacleCrossingAnimations[i].IdleLeftAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
				else
				{
					if (nullptr != ObstacleCrossingAnimations[i].IdleRightAnimMontage)
					{
						bResult |= true;
						break;
					}
				}
			}
			break;
		}
	}
	return bSuperResult && bResult;
}

void UNeonGameplayAbility_ObstacleCrossing::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	do
	{
		if (bShowLogInfo)
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_ObstacleCrossing::ActivateAbility %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
		}

		if (!ActorInfo->AvatarActor.IsValid())
		{
			break;
		}

		if (nullptr == TriggerEventData)
		{
			break;
		}

		if (!TriggerEventData->TargetData.IsValid(0))
		{
			break;
		}

		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
		if (nullptr == LyraCharacter)
		{
			break;
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr == LyraCharacterMovementComponent)
		{
			break;
		}

		const FNeonGameplayAbilityTargetData_ObstacleCrossing* ObstacleCrossing = static_cast<const FNeonGameplayAbilityTargetData_ObstacleCrossing*>(TriggerEventData->TargetData.Get(0));
		if (nullptr == LyraCharacter->GetCapsuleComponent())
		{
			break;
		}

		// ObstacleCrossing
		FGameplayTagContainer EventTags;
		UAnimMontage* AnimMontage = nullptr;

		if (FootIndex == 1)
		{
			FNeonGameplayAbilityTargetData_ObstacleCrossing* TmpObstacleCrossing = const_cast<FNeonGameplayAbilityTargetData_ObstacleCrossing*>(ObstacleCrossing);
			TmpObstacleCrossing->FootType = 0;
		}
		else if (FootIndex == 2)
		{
			FNeonGameplayAbilityTargetData_ObstacleCrossing* TmpObstacleCrossing = const_cast<FNeonGameplayAbilityTargetData_ObstacleCrossing*>(ObstacleCrossing);
			TmpObstacleCrossing->FootType = 1;
		}

		for (int i = 0; i < ObstacleCrossingAnimations.Num(); ++i)
		{
			if (ObstacleCrossingAnimations[i].StartHeight <= ObstacleCrossing->ObstacleHeight && ObstacleCrossing->ObstacleHeight <= ObstacleCrossingAnimations[i].EndHeight)
			{
				if (ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Run || ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Run)
				{
					if (ObstacleCrossing->FootType == 0)
					{
						AnimMontage = ObstacleCrossingAnimations[i].RunLeftAnimMontage;
					}
					else
					{
						AnimMontage = ObstacleCrossingAnimations[i].RunRightAnimMontage;
					}
				}
				else if (ObstacleCrossing->NeonCharacterState == ENeonCharacterState::Sprint)
				{
					if (ObstacleCrossing->FootType == 0)
					{
						AnimMontage = ObstacleCrossingAnimations[i].SprintLeftAnimMontage;
					}
					else
					{
						AnimMontage = ObstacleCrossingAnimations[i].SprintRightAnimMontage;
					}
				}
				else
				{
					if (ObstacleCrossing->FootType == 0)
					{
						AnimMontage = ObstacleCrossingAnimations[i].IdleLeftAnimMontage;
					}
					else
					{
						AnimMontage = ObstacleCrossingAnimations[i].IdleRightAnimMontage;
					}
				}
				break;
			}
		}
		if (nullptr == AnimMontage)
		{
			break;
		}

		
		bActorWeapon = false;
		// LyraCharacter->StopAllMontage(0.f);
		LyraCharacter->CharacterLocomotionStateUpdateDelegate.Broadcast(LyraCharacter);
		// 越障
		LyraCharacter->MovementModeChangedDelegate.AddUniqueDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMovementModeChanged);
		// LyraCharacter->SetActorLocation(ObstacleCrossing->ActorLocation);
		LyraCharacterMovementComponent->SetMovementMode(MOVE_Climbing);
		// LyraCharacterMovementComponent->Acceleration = LyraCharacterMovementComponent->ScaleInputAcceleration(FVector(0, 0, 1.f));

		// Add motion warping target
		if (UMotionWarpingComponent* WarpingComponent = LyraCharacter->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = "FrontLedge";
			WarpingTarget.Location = ObstacleCrossing->ObstacleTargetUp;
			// WarpingTarget.Rotation = LyraCharacter->GetActorRotation();
			WarpingTarget.Rotation = ObstacleCrossing->ObstacleRotation;
			WarpingTarget.Rotation.Pitch = 0.f;
			WarpingTarget.Rotation.Roll = 0.f;


			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
			ObstacleComponent = ObstacleCrossing->ObstacleComponent;
			if (bIgnoreComponentWhenObstacleCrossing)
			{
				LyraCharacter->GetCapsuleComponent()->IgnoreComponentWhenMoving(ObstacleCrossing->ObstacleComponent, true);
			}
		}

		if (ObstacleCrossing->ObstacleHeight > HideActiveWeaponOverHeight && LyraCharacter->GetActiveWeaponShowSkeletalMesh())
		{
			bActorWeapon = true;
			LyraCharacter->GetActiveWeaponShowSkeletalMesh()->SetHiddenInGame(true);
		}

		UNeonAbilityTask_PlayMontageWaitForEvent* AbilityTask_PlayMontageAndWait = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterObstacleCrossing")), AnimMontage, EventTags);
		TaskObject1 = AbilityTask_PlayMontageAndWait;
		AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->Activate();

		if (nullptr != LyraCharacter->GetMesh())
		{
			if (UAnimInstance* AnimInstance = LyraCharacter->GetMesh()->GetAnimInstance())
			{
				FAnimMontageInstance* AnimMontageInstance = AnimInstance->GetActiveInstanceForMontage(AnimMontage);
				for (FAnimMontageInstance* MontageInstance : AnimInstance->MontageInstances)
				{
					if (MontageInstance && MontageInstance != AnimMontageInstance)
					{
						MontageInstance->SetEnableVirtualRootMotion(false);
					}
				}
			}
		}

		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
		return;
	} while (0);


	ObstacleCrossingEndAbility();
}

void UNeonGameplayAbility_ObstacleCrossing::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ObstacleCrossingEndAbility();
}

bool UNeonGameplayAbility_ObstacleCrossing::OnTick(float DeltaTime)
{
	return true;
}

void UNeonGameplayAbility_ObstacleCrossing::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	MontageStop();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (bShowLogInfo)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_ObstacleCrossing::EndAbility %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
	}

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter)
	{
		if (bActorWeapon && LyraCharacter->GetActiveWeaponShowSkeletalMesh())
		{
			LyraCharacter->GetActiveWeaponShowSkeletalMesh()->SetHiddenInGame(false);
		}

		LyraCharacter->MovementModeChangedDelegate.RemoveDynamic(this, &UNeonGameplayAbility_ObstacleCrossing::OnMovementModeChanged);
		if (UMotionWarpingComponent* WarpingComponent = LyraCharacter->MotionWarpingComponent)
		{
			WarpingComponent->RemoveWarpTarget(FName(TEXT("FrontLedge")));
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr != LyraCharacterMovementComponent)
		{
			if (!(LyraCharacterMovementComponent->MovementMode == MOVE_Falling))
			{
				LyraCharacterMovementComponent->SetMovementMode(MOVE_Walking);
				LyraCharacterMovementComponent->ResponseMovementDirectionChanged();
			}
		}

		if (bIgnoreComponentWhenObstacleCrossing)
		{
			if (nullptr != LyraCharacter->GetCapsuleComponent())
			{
				LyraCharacter->GetCapsuleComponent()->IgnoreComponentWhenMoving(ObstacleComponent, false);
			}
		}
	}
	
}

void UNeonGameplayAbility_ObstacleCrossing::OnMovementModeChanged(ACharacter* Character, EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	if (nullptr != Character)
	{
		if (auto LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(Character->GetMovementComponent()))
		{
			if (LyraCharacterMovementComponent->MovementMode != EMovementMode::MOVE_Climbing)
			{
				ObstacleCrossingEndAbility();
			}
		}
	}
}

void UNeonGameplayAbility_ObstacleCrossing::ObstacleCrossingEndAbility()
{
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		K2_EndAbilityLocally();
	}
	else
	{
		K2_EndAbility();
	}
}

bool UNeonGameplayAbility_ObstacleCrossing::CheckObstacleCrossing(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_ObstacleCrossingFullInfo& ObstacleCrossingFullInfo)
{
	ObstacleCrossingFullInfo.bResult = false;
	if (nullptr == LyraCharacter || nullptr == LyraCharacter->GetCapsuleComponent())
	{
		return ObstacleCrossingFullInfo.bResult;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetMovementComponent());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return ObstacleCrossingFullInfo.bResult;
	}

	UCapsuleComponent* CapsuleComponent = LyraCharacter->GetCapsuleComponent();
	if (nullptr == CapsuleComponent)
	{
		return ObstacleCrossingFullInfo.bResult;
	}
	
	UWorld* ActorWorld = LyraCharacter->GetWorld();
	if (nullptr == ActorWorld)
	{
		return ObstacleCrossingFullInfo.bResult;
	}

	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr == NeonGameplayGlobalGameSetting)
	{
		return ObstacleCrossingFullInfo.bResult;
	}

	ObstacleCrossingFullInfo.CurrentRotation = LyraCharacter->GetActorQuat().GetNormalized();
	ObstacleCrossingFullInfo.MaxVaultDepth = IdleMaxVaultDepth;
	ObstacleCrossingFullInfo.CheckDistance = IdleCheckDistance;
	ObstacleCrossingFullInfo.NeonCharacterState = ENeonCharacterState::Walk;
	ObstacleCrossingFullInfo.Velocity = LyraCharacterMovementComponent->Velocity;
	if (ObstacleCrossingFullInfo.Velocity.Size2D() > 0.f)
	{
		if (LyraCharacter->GetNeonCharacterState().bSprint)
		{
			ObstacleCrossingFullInfo.MaxVaultDepth = SprintMaxVaultDepth;
			ObstacleCrossingFullInfo.CheckDistance = SprintCheckDistance;
			ObstacleCrossingFullInfo.NeonCharacterState = ENeonCharacterState::Sprint;
		}
		else
		{
			ObstacleCrossingFullInfo.MaxVaultDepth = RunMaxVaultDepth;
			ObstacleCrossingFullInfo.CheckDistance = RunCheckDistance;
			ObstacleCrossingFullInfo.NeonCharacterState = ENeonCharacterState::Run;
		}
	}
	ObstacleCrossingFullInfo.ActorStandRadius = ActorStandRadius;
	ObstacleCrossingFullInfo.CapsuleHalfHeight = CapsuleComponent->GetScaledCapsuleHalfHeight();
	ObstacleCrossingFullInfo.CapsuleRadius = CapsuleComponent->GetUnscaledCapsuleRadius();
	ObstacleCrossingFullInfo.ActorLocation = LyraCharacter->GetActorLocation();
	ObstacleCrossingFullInfo.ActorRotation = ObstacleCrossingFullInfo.CurrentRotation;
	ObstacleCrossingFullInfo.MinClimbHeight = MinClimbHeight;
	ObstacleCrossingFullInfo.MaxClimbHeight = MaxClimbHeight;
	ObstacleCrossingFullInfo.Actor2ObstracleLimitYawAngle = Actor2ObstracleLimitYawAngle;
	ObstacleCrossingFullInfo.AttachOffset = AttachOffset;
	FVector RotationUpVector = ObstacleCrossingFullInfo.CurrentRotation.GetUpVector();

	ObstacleCrossingFullInfo.CharGroundPos = LyraCharacter->GetActorLocation() - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.CapsuleHalfHeight - FVector(0, 0, CapsuleToFloorZOffset);
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(LyraCharacter);
	FHitResult HitResult(1.f);
	FCollisionShape CapsuleShape = CapsuleComponent->GetCollisionShape();
	FCollisionQueryParams CapsuleParams(SCENE_QUERY_STAT(CheckLedgeDirection), false, LyraCharacter);
	ObstacleCrossingFullInfo.MinClimbCheckStartPos = CapsuleComponent->GetComponentLocation() + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.MinClimbHeight;
	ObstacleCrossingFullInfo.MinClimbCheckTargetPos = ObstacleCrossingFullInfo.MinClimbCheckStartPos + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * ObstacleCrossingFullInfo.CheckDistance;

	TEnumAsByte<EDrawDebugTrace::Type> TraceType = DrawDebugTrace;
	if (LyraCharacter::bDrawObstacleCrossing)
	{
		TraceType = EDrawDebugTrace::Type::Persistent;
	}
	// Step1：由最小攀爬高度往前方向打射线，检测可供攀爬的障碍物
	ObstacleCrossingFullInfo.CurStep = 1;
	ObstacleCrossingFullInfo.bResult = false;
	do
	{
		if (UKismetSystemLibrary::CapsuleTraceSingle(ActorWorld, ObstacleCrossingFullInfo.MinClimbCheckStartPos, ObstacleCrossingFullInfo.MinClimbCheckTargetPos, CapsuleShape.GetCapsuleRadius(), CapsuleShape.GetCapsuleHalfHeight(), UEngineTypes::ConvertToTraceType(ECC_Visibility),
			false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Green, Step1DebugTime))
		{
			// 如果存在障碍物
			ObstacleCrossingFullInfo.ObstacleActor = HitResult.GetActor();
			ObstacleCrossingFullInfo.ObstacleComponent = HitResult.GetComponent();

			// 屏蔽一些不能攀爬的物件
			if (HitResult.GetActor() && HitResult.GetActor()->Tags.Contains(NeonGameplayGlobalGameSetting->BlockObstacleCrossingTag))
			{
				break;
			}
			else if (HitResult.GetComponent() && HitResult.GetComponent()->ComponentTags.Contains(NeonGameplayGlobalGameSetting->BlockObstacleCrossingTag))
			{
				break;
			}
			
			float ObstacleAngle1 = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector)));

			ObstacleCrossingFullInfo.Step1VerticalSidePitch = HitResult.ImpactNormal.Rotation().Pitch;
			ObstacleCrossingFullInfo.VerticalLimitPitchAngle = VerticalLimitPitchAngle;

			if (ObstacleCrossingFullInfo.Step1VerticalSidePitch > VerticalLimitPitchAngle)
			{
				// Step1.1:
				// 最小障碍物倾斜度较大时
				// 保底检测操作，处理最小高度下存在竖直平面可供攀爬斜面检测的情况存在
				// 此时从角色位置开始检测
				ObstacleCrossingFullInfo.CurStep = 1001;
				ObstacleCrossingFullInfo.Step1_1MinClimbCheckStartPos = ObstacleCrossingFullInfo.MinClimbCheckStartPos;
				ObstacleCrossingFullInfo.Step1_1MinClimbCheckTargetPos = ObstacleCrossingFullInfo.MinClimbCheckTargetPos;

				ObstacleCrossingFullInfo.Step1_1MinClimbCheckStartPos -= ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * TraceVerticalOffset + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.MinClimbHeight;
				ObstacleCrossingFullInfo.Step1_1MinClimbCheckTargetPos -= ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * TraceVerticalOffset + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.MinClimbHeight;
				if (UKismetSystemLibrary::CapsuleTraceSingle(ActorWorld, ObstacleCrossingFullInfo.Step1_1MinClimbCheckStartPos, ObstacleCrossingFullInfo.Step1_1MinClimbCheckTargetPos, CapsuleShape.GetCapsuleRadius(), CapsuleShape.GetCapsuleHalfHeight(), UEngineTypes::ConvertToTraceType(ECC_Visibility),
					false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Green, Step1DebugTime))
				{
					ObstacleCrossingFullInfo.Step1_1VerticalSidePitch = HitResult.ImpactNormal.Rotation().Pitch;

					float ObstacleAngle2 = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector)));

					// 如果倾斜角度还是比较大, 那么不可攀爬
					if (ObstacleCrossingFullInfo.Step1_1VerticalSidePitch > VerticalLimitPitchAngle)
					{
						NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleCrossingCheck->Step1.1 Failure, VerticalPitchAngle：%f, ObstacleAngle: %f, ObstacleAngle2:%f"), HitResult.ImpactNormal.Rotation().Pitch, ObstacleAngle1, ObstacleAngle2);
						break;
					}
				}
			}

			ObstacleCrossingFullInfo.ObstacleActor = HitResult.GetHitObjectHandle().GetCachedActor();

			ObstacleCrossingFullInfo.Dist2DToObstacle = FVector::Dist2D(HitResult.ImpactPoint, ObstacleCrossingFullInfo.CharGroundPos) - ObstacleCrossingFullInfo.CapsuleRadius;
			ObstacleCrossingFullInfo.ActorLocation2DToObstacle = ObstacleCrossingFullInfo.Dist2DToObstacle + ObstacleCrossingFullInfo.CapsuleRadius;
			ObstacleCrossingFullInfo.ObstacleRotation = FRotator(0.f, HitResult.ImpactNormal.Rotation().Yaw - 180.f, 0.f);

			// Step2: 用射线检测在次确定一下墙面真正的Normal
			ObstacleCrossingFullInfo.CurStep = 2;
			// 碰撞点相对玩家胶囊体的地面坐标, 实际不一定是地面, 玩家可能是在空中的

			FVector ObstacleRotationVector = ObstacleCrossingFullInfo.ObstacleRotation.Quaternion().GetForwardVector();
			ObstacleCrossingFullInfo.WallContactGroundLocation = FVector(HitResult.ImpactPoint.X, HitResult.ImpactPoint.Y, ObstacleCrossingFullInfo.CharGroundPos.Z);

			ObstacleCrossingFullInfo.WallNormalCheckStart = HitResult.ImpactPoint - ObstacleCrossingFullInfo.ActorRotation.GetForwardVector() * TraceObstacleNormalOffset + FVector(0, 0, TraceVerticalOffset * 5.f);
			// ObstacleCrossingFullInfo.WallNormalCheckStart.Z = HitResult.ImpactPoint.Z;

			FVector FloorCheckStart = ObstacleCrossingFullInfo.ActorLocation;
			FVector FloorCheckEnd = ObstacleCrossingFullInfo.ActorLocation + FVector(0, 0, -1000000.f);
			if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, FloorCheckStart, FloorCheckEnd, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Green, Step2DebugTime))
			{
				if (HitResult.ImpactPoint.Z <= ObstacleCrossingFullInfo.CharGroundPos.Z)
				{
					ObstacleCrossingFullInfo.WallNormalCheckStart.Z = ObstacleCrossingFullInfo.CharGroundPos.Z + 2.f;
				}
				else
				{
					ObstacleCrossingFullInfo.WallNormalCheckStart.Z = HitResult.ImpactPoint.Z + 2.f;
				}
			}
			else
			{
				ObstacleCrossingFullInfo.WallNormalCheckStart.Z = ObstacleCrossingFullInfo.CharGroundPos.Z + MinClimbHeight;
			}

			ObstacleCrossingFullInfo.WallNormalCheckTarget = ObstacleCrossingFullInfo.WallNormalCheckStart + ObstacleCrossingFullInfo.ActorRotation.GetForwardVector() * 2 * TraceObstacleNormalOffset;
			if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStart, ObstacleCrossingFullInfo.WallNormalCheckTarget, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Green, Step2DebugTime))
			// if (UKismetSystemLibrary::SphereTraceSingle(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStart, ObstacleCrossingFullInfo.WallNormalCheckTarget, TraceObstacleHeightSphereRadius, UEngineTypes::ConvertToTraceType(ECC_Visibility),
			// false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Green, Step2DebugTime))
			{
				FVector CheckDir = ObstacleCrossingFullInfo.WallNormalCheckTarget - ObstacleCrossingFullInfo.WallNormalCheckStart;
				float NowAngle = FMath::Acos(-HitResult.Normal.GetSafeNormal2D() | CheckDir.GetSafeNormal2D()) * 180 / 3.14159;
				// float NowAngle2 = FMath::Acos(-HitResult.ImpactNormal.GetSafeNormal2D() | CheckDir.GetSafeNormal2D()) * 180 / 3.14159;
				if (NowAngle > 90.f)
				{
					FVector CheckDirNormal = CheckDir.GetSafeNormal();
					HitResult.ImpactNormal = (HitResult.ImpactNormal - (2 * CheckDirNormal * (CheckDirNormal | HitResult.ImpactNormal))).GetSafeNormal();
					HitResult.Normal = (HitResult.Normal - (2 * CheckDirNormal * (CheckDirNormal | HitResult.Normal))).GetSafeNormal();
				}

				ObstacleCrossingFullInfo.ObstacleRotation = FRotator(0.f, HitResult.ImpactNormal.Rotation().Yaw - 180.f, 0.f);
				ObstacleCrossingFullInfo.WallContactGroundLocation = FVector(HitResult.ImpactPoint.X, HitResult.ImpactPoint.Y, ObstacleCrossingFullInfo.CharGroundPos.Z);
			}

			// 找到墙体方向后，设置CurrentRotation为墙体方向
			ObstacleCrossingFullInfo.CurrentRotation = ObstacleCrossingFullInfo.ObstacleRotation.Quaternion();
			// Step3: 检测玩家朝向/速度朝向/输入朝向和墙面朝向的限制条件
			ObstacleCrossingFullInfo.CurStep = 3;

			FRotator HitRotator = HitResult.ImpactNormal.Rotation();
			FRotator PlayerRotator = ObstacleCrossingFullInfo.ActorRotation.Rotator();
			ObstacleCrossingFullInfo.Actor2ObstracleYawAngle = FMath::Abs(ObstacleCrossingFullInfo.CurrentRotation.Rotator().Yaw - ObstacleCrossingFullInfo.ActorRotation.Rotator().Yaw);
			if (ObstacleCrossingFullInfo.Actor2ObstracleYawAngle > ObstacleCrossingFullInfo.Actor2ObstracleLimitYawAngle && (360.f - ObstacleCrossingFullInfo.Actor2ObstracleYawAngle) > ObstacleCrossingFullInfo.Actor2ObstracleLimitYawAngle)
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleCrossingCheck->Step3 Failure, ActorRotation:%s, ObstacleRotation:%s, Yaw:%f, PlayerRotator:%s, HitRotator:%s"),
						*ObstacleCrossingFullInfo.ActorRotation.Rotator().ToString(), *ObstacleCrossingFullInfo.CurrentRotation.Rotator().ToString(), ObstacleCrossingFullInfo.CurrentRotation.Rotator().Yaw - ObstacleCrossingFullInfo.ActorRotation.Rotator().Yaw, *PlayerRotator.ToString(), *HitRotator.ToString());
				
				break;
			}

			// Step4: 根据Step1的检测点2维坐标加上最大攀爬高度，向前最大Vault深度打射线，区分能否攀爬
			ObstacleCrossingFullInfo.CurStep = 4;
			bool IsWindowObstacle = false;
			FVector CurrentRotationForwardVector = ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector();
			ObstacleCrossingFullInfo.MaxClimbCheckStartPos = ObstacleCrossingFullInfo.WallContactGroundLocation + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * (ObstacleCrossingFullInfo.MaxClimbHeight + TraceVerticalOffset);
			ObstacleCrossingFullInfo.MaxClimbCheckTargetPos = ObstacleCrossingFullInfo.MaxClimbCheckStartPos + CurrentRotationForwardVector * ObstacleCrossingFullInfo.MaxVaultDepth;
			if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.MaxClimbCheckStartPos, ObstacleCrossingFullInfo.MaxClimbCheckTargetPos, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Blue, FLinearColor::Green, Step4DebugTime))
			{
				ObstacleCrossingFullInfo.DepthCheckDist4_1 = FVector::Dist2D(HitResult.ImpactPoint, ObstacleCrossingFullInfo.WallContactGroundLocation);
				// 4.1.如果检测到的位置小于角色CapsuleRadius，判定为不可站立，禁止攀爬
				if (ObstacleCrossingFullInfo.DepthCheckDist4_1 < ObstacleCrossingFullInfo.ActorStandRadius)
				{
					// 4.2 检测失败，尝试检测是否有可跨越的窗户
					// 根据1的检测点2维坐标加上最大攀爬高度减去胶囊体半高，向前最大Vault深度打射线
					ObstacleCrossingFullInfo.MaxClimbCheckStartPos4_2 = ObstacleCrossingFullInfo.WallContactGroundLocation + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * (ObstacleCrossingFullInfo.MaxClimbHeight + TraceVerticalOffset - ObstacleCrossingFullInfo.CapsuleHalfHeight);
					ObstacleCrossingFullInfo.MaxClimbCheckTargetPos4_2 = ObstacleCrossingFullInfo.MaxClimbCheckStartPos + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * ObstacleCrossingFullInfo.MaxVaultDepth;
					if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.MaxClimbCheckStartPos, ObstacleCrossingFullInfo.MaxClimbCheckTargetPos, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Blue, FLinearColor::Green, Step4DebugTime))
					{
						ObstacleCrossingFullInfo.DepthCheckDist4_2 = FVector::Dist2D(HitResult.ImpactPoint, ObstacleCrossingFullInfo.WallContactGroundLocation);
						//如果检测到的位置小于角色CapsuleRadius，判定为不可站立，禁止攀爬
						if (ObstacleCrossingFullInfo.DepthCheckDist4_2 < ObstacleCrossingFullInfo.ActorStandRadius)
						{
							NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleCrossingCheck->Step4 Failed, DepthCheckDist: %f"), ObstacleCrossingFullInfo.DepthCheckDist4_2);
							break;
						}
					}
					else
					{
						// 可能是窗户类型的障碍物
						IsWindowObstacle = true;
					}
				}
			}

			ObstacleCrossingFullInfo.CurStep = 5;
			bool bValidObstacleHeightFound = false;
			// 设置两倍胶囊体或者一个最大检测距离
			float MaxTraceOutReachDistance = FMath::Min(2 * CapsuleShape.GetCapsuleRadius(), ObstacleCrossingFullInfo.CheckDistance);
			float TraceOutReachInterval = 0.33 * CapsuleShape.GetCapsuleRadius();
			float CurrentTraceOutReach = TraceVerticalOffset;
			float WallHeightTraceStartVerticalOffset = IsWindowObstacle ? (ObstacleCrossingFullInfo.MaxClimbHeight - ObstacleCrossingFullInfo.CapsuleHalfHeight) : (ObstacleCrossingFullInfo.MaxClimbHeight + TraceVerticalOffset);
			FHitResult WallHeightHitResult(1.f);

			// Step5: 循环迭代检测找到一个真正的障碍物高度
			for (; CurrentTraceOutReach < MaxTraceOutReachDistance; CurrentTraceOutReach += TraceOutReachInterval)
			{
				ObstacleCrossingFullInfo.OnTheWallCheckStartPos = ObstacleCrossingFullInfo.WallContactGroundLocation + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * CurrentTraceOutReach + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * WallHeightTraceStartVerticalOffset;
				ObstacleCrossingFullInfo.OnTheWallCheckTargetPos = ObstacleCrossingFullInfo.OnTheWallCheckStartPos - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * (ObstacleCrossingFullInfo.MaxClimbHeight + TraceVerticalOffset);
				// 根据1的检测点向前CurrentTraceOutReach距离，由最大攀爬高度向下打射线，检测攀爬墙体的高度
				if (UKismetSystemLibrary::SphereTraceSingle(ActorWorld, ObstacleCrossingFullInfo.OnTheWallCheckStartPos, ObstacleCrossingFullInfo.OnTheWallCheckTargetPos, TraceObstacleHeightSphereRadius, UEngineTypes::ConvertToTraceType(ECC_Visibility),
					false, { LyraCharacter }, TraceType, WallHeightHitResult, true, FLinearColor::Black, FLinearColor::Gray, Step5DebugTime))
				{
					ObstacleCrossingFullInfo.ObstacleHeight = WallHeightHitResult.ImpactPoint.Z - ObstacleCrossingFullInfo.CharGroundPos.Z;
					if (ObstacleCrossingFullInfo.ObstacleHeight > ObstacleCrossingFullInfo.MaxClimbHeight)
					{
						continue;
					}

					ObstacleCrossingFullInfo.HorizontalTopPitchAngle = WallHeightHitResult.ImpactNormal.Rotation().Pitch;


					float ObstacleAngle3 = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(WallHeightHitResult.ImpactNormal, FVector::UpVector)));

					// 当站立范围很小|| 或者墙高大于垂直限制高度
					// 要检测墙的角度
					if (CurrentTraceOutReach <= 0.5 * CapsuleShape.GetCapsuleRadius() /* || ObstacleCrossingFullInfo.ObstacleHeight > HorizontalLimitPitchHeight)*/ &&
						ObstacleCrossingFullInfo.HorizontalTopPitchAngle < HorizontalLimitPitchAngle)
					{

						NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleAngle3:%f"), ObstacleAngle3);

						continue;
					}
					bValidObstacleHeightFound = true;
					break;
				}
			}

			if (!bValidObstacleHeightFound)
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("ObstacleCrossingCheck->Step5 Failure, PitchAngle: %f"), WallHeightHitResult.ImpactNormal.Rotation().Pitch);
				break;
			}

			// 障碍物高度没达到最小攀爬高度的要求
			if ((ObstacleCrossingFullInfo.ObstacleHeight < ObstacleCrossingFullInfo.MinClimbHeight)
			/* || ((LyraCharacterMovementComponent->IsMovingOnGround() && ObstacleCrossingFullInfo.ObstacleHeight < LyraCharacterMovementComponent->MaxJumpZ))*/)
			{
				break;
			}


			ObstacleCrossingFullInfo.ObstacleActor = WallHeightHitResult.GetActor();
			ObstacleCrossingFullInfo.ObstacleComponent = WallHeightHitResult.GetComponent();
			ObstacleCrossingFullInfo.ObstacleTargetUp = WallHeightHitResult.ImpactPoint;
			ObstacleCrossingFullInfo.ArmSupportTarget = ObstacleCrossingFullInfo.ObstacleTargetUp - ObstacleCrossingFullInfo.ObstacleRotation.Quaternion().GetForwardVector() * ObstacleCrossingFullInfo.CapsuleRadius - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.ObstacleHeight;
			ObstacleCrossingFullInfo.ObstacleTargetDown = ObstacleCrossingFullInfo.ObstacleTargetUp;
			ObstacleCrossingFullInfo.ObstacleTargetUpOffset = ObstacleCrossingFullInfo.ObstacleTargetUp + ObstacleCrossingFullInfo.ObstacleRotation.Vector() * ObstacleCrossingFullInfo.AttachOffset;

			// Step6：检测墙约束，左右
			{
				ObstacleCrossingFullInfo.CurStep = 6;
				ObstacleCrossingFullInfo.WallNormalCheckStartL = ObstacleCrossingFullInfo.WallNormalCheckStart - ObstacleCrossingFullInfo.ObstacleRotation.Quaternion().GetRightVector() * ObstacleCrossingFullInfo.CapsuleRadius - FVector(0, 0, TraceVerticalOffset);
				ObstacleCrossingFullInfo.WallNormalCheckTargetL = ObstacleCrossingFullInfo.WallNormalCheckStartL + LyraCharacter->GetActorRotation().Vector().GetSafeNormal() * TraceHorizontalOffset;
				ObstacleCrossingFullInfo.WallNormalCheckStartR = ObstacleCrossingFullInfo.WallNormalCheckStart + ObstacleCrossingFullInfo.ObstacleRotation.Quaternion().GetRightVector() * ObstacleCrossingFullInfo.CapsuleRadius - FVector(0, 0, TraceVerticalOffset);
				ObstacleCrossingFullInfo.WallNormalCheckTargetR = ObstacleCrossingFullInfo.WallNormalCheckStartR + LyraCharacter->GetActorRotation().Vector().GetSafeNormal() * TraceHorizontalOffset;
				FHitResult HitResultWallL(1.f);
				FHitResult HitResultWallR(1.f);

				const bool bLeftCheck = UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStartL, ObstacleCrossingFullInfo.WallNormalCheckTargetL, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResultWallL, true, FLinearColor::Red, FLinearColor::Green, Step6DebugTime);
				const bool bRightCheck = UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStartR, ObstacleCrossingFullInfo.WallNormalCheckTargetR, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResultWallR, true, FLinearColor::Red, FLinearColor::Green, Step6DebugTime);
				if (!(bLeftCheck && bRightCheck))
				{
					if (bLeftCheck)
					{
						if (ObstacleCrossingFullInfo.ObstacleActor != HitResultWallL.GetHitObjectHandle().GetCachedActor())
						{
							break;
						}

						ObstacleCrossingFullInfo.WallContactGroundLocation = FVector(HitResultWallL.ImpactPoint.X, HitResultWallL.ImpactPoint.Y, ObstacleCrossingFullInfo.CharGroundPos.Z);
					}
					else if (bRightCheck)
					{
						if (ObstacleCrossingFullInfo.ObstacleActor != HitResultWallL.GetHitObjectHandle().GetCachedActor())
						{
							break;
						}

						ObstacleCrossingFullInfo.WallContactGroundLocation = FVector(HitResultWallR.ImpactPoint.X, HitResultWallR.ImpactPoint.Y, ObstacleCrossingFullInfo.CharGroundPos.Z);
					}
					else
					{
						NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleCrossingCheck->Step6, Check for Correct Wall Contact Failed, Width not enough"));	
						break;
					}
				}
			}

			// 再次进行有效的障碍物高度检测
			// Step7: 根据Step5的检测结果，向上偏移胶囊体半高，然后向前最大vault深度打射线，检测可供站立的攀爬点;
			// 高度稍微在偏移一个小高度, 否则贴地了
			ObstacleCrossingFullInfo.CurStep = 7;
			ObstacleCrossingFullInfo.CanStandCheckStartPos = WallHeightHitResult.ImpactPoint + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * (ObstacleCrossingFullInfo.CapsuleHalfHeight + TraceVerticalOffset);
			ObstacleCrossingFullInfo.CanStandCheckTargetPos = ObstacleCrossingFullInfo.CanStandCheckStartPos + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * (ObstacleCrossingFullInfo.MaxVaultDepth + TraceVerticalOffset);
			if (UKismetSystemLibrary::CapsuleTraceSingle(ActorWorld, ObstacleCrossingFullInfo.CanStandCheckStartPos, ObstacleCrossingFullInfo.CanStandCheckTargetPos, CapsuleShape.GetCapsuleRadius(), CapsuleShape.GetCapsuleHalfHeight(), UEngineTypes::ConvertToTraceType(ECC_Visibility),
				false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Yellow, Step7DebugTime))
			{
				// 检测深度碰撞点距离
				ObstacleCrossingFullInfo.DepthCheckDist7 = FVector::Dist2D(HitResult.ImpactPoint, ObstacleCrossingFullInfo.CanStandCheckStartPos);
				// 如果检测到的位置小于角色CapsuleRadius的一半且检测高度大于最大可攀爬高度，判定为不可站立，禁止攀爬，否则判定为climb
				if (ObstacleCrossingFullInfo.DepthCheckDist7 < ObstacleCrossingFullInfo.ActorStandRadius && HitResult.ImpactPoint.Z - ObstacleCrossingFullInfo.CharGroundPos.Z > ObstacleCrossingFullInfo.MaxClimbHeight)
				{
					NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ObstacleCrossingCheck->Step7 Failed, DepthCheckDist:%f,  Height:%f"), ObstacleCrossingFullInfo.DepthCheckDist7, HitResult.ImpactPoint.Z - ObstacleCrossingFullInfo.CharGroundPos.Z);	
					return false;
				}
				ObstacleCrossingFullInfo.ObstacleCrossingType = 1;
				ObstacleCrossingFullInfo.bResult = true;
				break;
			}

			// 检测是否可以直接是跨越
			// 最大跨越深度向下打射线检测。
			ObstacleCrossingFullInfo.CheckVaultCheckStartPos = ObstacleCrossingFullInfo.CanStandCheckTargetPos;
			ObstacleCrossingFullInfo.CheckVaultCheckTargetPos = ObstacleCrossingFullInfo.CanStandCheckTargetPos - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * (ObstacleCrossingFullInfo.CapsuleHalfHeight + TraceVerticalOffset + ObstacleCrossingFullInfo.MinClimbHeight);
			// Step8.根据Step7的检测终点，向下胶囊体半高及最小攀爬距离，检测目标点是否能够直接站立，判定Climb和Vault类型
			ObstacleCrossingFullInfo.CurStep = 8;
			if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.CheckVaultCheckStartPos, ObstacleCrossingFullInfo.CheckVaultCheckTargetPos, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Blue, FLinearColor::Green, Step8DebugTime))
			{
				// 如果命中, 还是攀爬
				ObstacleCrossingFullInfo.ObstacleCrossingType = 1;
				ObstacleCrossingFullInfo.bResult = true;
				break;
			}

			// 障碍物高度
			const FVector WallContactHeightLocation = ObstacleCrossingFullInfo.WallContactGroundLocation + ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * ObstacleCrossingFullInfo.ObstacleHeight;
			// 检测攀爬墙体深度
			ObstacleCrossingFullInfo.VaultDepthCheckStartPos = WallContactHeightLocation + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * (ObstacleCrossingFullInfo.MaxVaultDepth + TraceVerticalOffset) - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * TraceVerticalOffset;
			ObstacleCrossingFullInfo.VaultDepthCheckTargetPos = ObstacleCrossingFullInfo.VaultDepthCheckStartPos - ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * (ObstacleCrossingFullInfo.MaxVaultDepth + TraceVerticalOffset);
			// Step9.根据Step7的检测终点，向后最大攀爬深度检测，发现攀爬墙体深度
			ObstacleCrossingFullInfo.CurStep = 9;
			if (UKismetSystemLibrary::SphereTraceSingle(ActorWorld, ObstacleCrossingFullInfo.VaultDepthCheckStartPos, ObstacleCrossingFullInfo.VaultDepthCheckTargetPos, 5.f, UEngineTypes::ConvertToTraceType(ECC_Visibility),
				false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Blue, FLinearColor::Green, Step9DebugTime))
			{
				// 障碍物深度
				ObstacleCrossingFullInfo.ObstacleDepth = FVector::Dist2D(ObstacleCrossingFullInfo.WallContactGroundLocation, HitResult.ImpactPoint);
				// 障碍物下落点
				ObstacleCrossingFullInfo.ObstacleTargetDown = ObstacleCrossingFullInfo.ObstacleTargetUp + ObstacleCrossingFullInfo.ObstacleRotation.Vector() * (ObstacleCrossingFullInfo.ObstacleDepth + ObstacleCrossingFullInfo.CapsuleRadius);
				ObstacleCrossingFullInfo.ObstacleCrossingType = 2;

				// 最后的障碍物位置，偏移移动方向，找到land点
				ObstacleCrossingFullInfo.LandHeightCheckStartPos = HitResult.ImpactPoint + ObstacleCrossingFullInfo.CurrentRotation.GetForwardVector() * (ObstacleCrossingFullInfo.CapsuleRadius + TraceVerticalOffset);
				ObstacleCrossingFullInfo.LandHeightCheckTargetPos = ObstacleCrossingFullInfo.LandHeightCheckStartPos - ObstacleCrossingFullInfo.CurrentRotation.GetUpVector() * MaxLandGroundHeight;
				// Step10：根据Step9的检测终点，向前胶囊体半径，然后向下打射线，检测Vault后Land的高度
				ObstacleCrossingFullInfo.CurStep = 10;
				if (UKismetSystemLibrary::LineTraceSingle(ActorWorld, ObstacleCrossingFullInfo.LandHeightCheckStartPos, ObstacleCrossingFullInfo.LandHeightCheckTargetPos, UEngineTypes::ConvertToTraceType(ECC_Visibility),
					false, { LyraCharacter }, TraceType, HitResult, true, FLinearColor::Red, FLinearColor::Yellow, Step10DebugTime))
				{
					if (ObstacleCrossingFullInfo.ObstacleHeight + ObstacleCrossingFullInfo.CharGroundPos.Z - HitResult.ImpactPoint.Z < AllowToWarpLandHeight)
					{
						// 目标地面位置
						ObstacleCrossingFullInfo.ObstacleTargetGround = HitResult.ImpactPoint;
						ObstacleCrossingFullInfo.bAllowGroundTarget = true;
					}
				}
				ObstacleCrossingFullInfo.bResult = true;
				break;
			}

		}
	} while (0);

	if (ObstacleCrossingFullInfo.bResult)
	{ 
		FVector CrossProductV = ObstacleCrossingFullInfo.ActorRotation.Rotator().GetNormalized().Vector() ^ ObstacleCrossingFullInfo.CurrentRotation.GetNormalized().Vector();
		if (CrossProductV.Z >= 0)
		{
			ObstacleCrossingFullInfo.FootType = 0;
		}
		else
		{
			ObstacleCrossingFullInfo.FootType = 1;
		}

		ObstacleCrossingFullInfo.ObstacleTargetUpOffset.Z += AdjustClimbHeightZ;
	}


	if (bShowLogInfo || LyraCharacter::bDrawObstacleCrossing)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("%s"), *ObstacleCrossingFullInfo.ToString());
	}

#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
	if (bObstacleCrossingDebug || LyraCharacter::bDrawObstacleCrossing)
	{
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.MinClimbCheckStartPos, ObstacleCrossingFullInfo.MinClimbCheckTargetPos, 5, FColor::Red, false, Step1DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.Step1_1MinClimbCheckStartPos, ObstacleCrossingFullInfo.Step1_1MinClimbCheckTargetPos, 5, FColor::Red, false, Step1DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStart, ObstacleCrossingFullInfo.WallNormalCheckTarget, 5, FColor::Red, false, Step2DebugTime);
		FVector ActorArrowStart = ObstacleCrossingFullInfo.ActorLocation + FVector(0, 0, ObstacleCrossingFullInfo.MaxClimbHeight - ObstacleCrossingFullInfo.CapsuleHalfHeight + 2.f);
		FVector ActorArrowEnd = ActorArrowStart + ObstacleCrossingFullInfo.ActorRotation.Rotator().GetNormalized().Vector() * 300;
		FVector ObstacleArrowStart = ActorArrowStart;
		FVector ObstacleArrowEnd = ObstacleArrowStart + ObstacleCrossingFullInfo.CurrentRotation.GetNormalized().Vector() * 300;
		DrawDebugDirectionalArrow(ActorWorld, ActorArrowStart, ActorArrowEnd, 5, FColor::Blue, false, Step4DebugTime, 0, 3);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleArrowStart, ObstacleArrowEnd, 5, FColor::Green, false, Step4DebugTime, 0, 3);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.MaxClimbCheckStartPos, ObstacleCrossingFullInfo.MaxClimbCheckTargetPos, 5, FColor::Blue, false, Step4DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.MaxClimbCheckStartPos4_2, ObstacleCrossingFullInfo.MaxClimbCheckTargetPos4_2, 5, FColor::Yellow, false, Step4DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.OnTheWallCheckStartPos, ObstacleCrossingFullInfo.OnTheWallCheckTargetPos, 5, FColor::Black, false, Step5DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStartL, ObstacleCrossingFullInfo.WallNormalCheckTargetL, 5, FColor::Blue, false, Step6DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.WallNormalCheckStartR, ObstacleCrossingFullInfo.WallNormalCheckTargetR, 5, FColor::Blue, false, Step6DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.CanStandCheckStartPos, ObstacleCrossingFullInfo.CanStandCheckTargetPos, 5, FColor::Red, false, Step7DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.CanStandCheckTargetPos, ObstacleCrossingFullInfo.CheckVaultCheckTargetPos, 5, FColor::Blue, false, Step8DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.VaultDepthCheckStartPos, ObstacleCrossingFullInfo.VaultDepthCheckTargetPos, 5, FColor::Blue, false, Step9DebugTime);
		DrawDebugDirectionalArrow(ActorWorld, ObstacleCrossingFullInfo.LandHeightCheckStartPos, ObstacleCrossingFullInfo.LandHeightCheckTargetPos, 5, FColor::Red, false, Step10DebugTime);

		do
		{
			if (!(ActorWorld->GetNetMode() == NM_Client || ActorWorld->GetNetMode() == NM_Standalone) || nullptr == GEngine)
			{
				break;
			}

			int32 MessageID = 3;
			FString Message = ObstacleCrossingFullInfo.ToString();
			GEngine->AddOnScreenDebugMessage(MessageID, 10.f, FColor::Yellow, Message);
		} while (0);
	}
#endif
#endif
	return ObstacleCrossingFullInfo.bResult;
}

// UE_ENABLE_OPTIMIZATION_SHIP