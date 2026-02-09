#include "NeonAIAbilityJumpBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "NavigationSystem.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "RootMotionModifier.h"
#include "MotionWarpingComponent.h"
#include "RootMotion/VMM_Library.h"
#include "AnimNotifyState_MotionWarping.h"
#include "RootMotionModifier_SkewWarp.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonLogSetting.h"

UNeonAIAbilityJumpBase::UNeonAIAbilityJumpBase()
	: UNeonAIAbilityMontageBase()
{
	bCheckTargetActor = false;
	bCheckTargetInteractionComponent = true;
	bEnableJumpDamage = true;
	bPredictTarget = true;
	bFocusTargetInAir = false;
	bDrawDebugInfo = false;
	bRandomChooseMontage = true;
	ObservedEventTypes = static_cast<int32>(ENeonAIAbilityEventType::AttackHit);
	bAutoPlayMontageWhenAbilityActivated = false;
	bServerMeshRefreshBones = true;

	bCachedFocusTargetIsActor = true;
	bReturnTokenImmediatelyWhenActivateFailed = true;
}

bool UNeonAIAbilityJumpBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent())
	{
		if (!NeonCMC->IsMovingOnGround())
		{
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from IsMovingOnGround"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this));
			return false;
		}
	}

	if (bCheckPositionNavigable)
	{

		ANeonAICharacter* AICharacter = ActorInfo ? Cast<ANeonAICharacter>(ActorInfo->AvatarActor) : nullptr;
		if (!AICharacter)
		{
			return false;
		}
		//目标不在导航网格上面也不激活
		const FVector MoveTargetLocation = CalculateJumpTargetLocation();
		FHitResult OutHitRes;
		bool bIsHitLand = GetWorld()->SweepSingleByChannel(OutHitRes,
			MoveTargetLocation, MoveTargetLocation + FVector(0, 0, -CheckPositionNavigable_LandDiff),
			AICharacter->GetActorRotation().Quaternion(),
			AICharacter->GetCapsuleComponent()->GetCollisionObjectType(),
			AICharacter->GetCapsuleComponent()->GetCollisionShape());
		UE_VLOG_CAPSULE(
			AICharacter, LogNeonAI, Verbose, MoveTargetLocation, 
			AICharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),
			AICharacter->GetCapsuleComponent()->GetScaledCapsuleRadius(),
			AICharacter->GetActorRotation().Quaternion(),
			FColor::Orange, TEXT("JumpTargetCapsule"));
		//如果下面什么都没有，反而可以飞过去。
		if (!bIsHitLand)
		{
			return true;
		}
		//有落点，但是没有导航，不可以飞。
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetNeonAIController()))
		{
			FNavLocation NavLocation;
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_BOX(AICharacter, LogNeonAI, Verbose, FBox(OutHitRes.Location - 20.f, OutHitRes.Location + 20.f), FColor::Orange, TEXT("JumpLandLocation"));
#endif
				// 目标点不可到达
				if (!NavSys->ProjectPointToNavigation(OutHitRes.Location, NavLocation, INVALID_NAVEXTENT, &AICharacter->GetNavAgentPropertiesRef()))
				{
					return false;
				}
			}
		}
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonAIAbilityJumpBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	ANeonAICharacter* AICharacter = ActorInfo ? Cast<ANeonAICharacter>(ActorInfo->AvatarActor) : nullptr;
	if (!AICharacter)
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from Cast<ANeonAICharacter>"), __FUNCTION__, *GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr), *GetNameSafe(this));
		MarkActivateFailed();
		K2_EndAbility();
	}

	const UAnimMontage* JumpMontage = LastChosenMontage.Get();
	if (!ensureAlways(JumpMontage))
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from LastChosenMontage.IsValid()"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this));
		MarkActivateFailed();
		K2_EndAbility();
		return;
	}

	JumpTargetLocation = CalculateJumpTargetLocation();
	if (!FAISystem::IsValidLocation(JumpTargetLocation))
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from FAISystem::IsValidLocation(JumpTargetLocation) %s"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this), *JumpTargetLocation.ToCompactString());
		MarkActivateFailed();
		K2_EndAbility();
		return;
	}

	UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent();
	if (!NeonCMC)
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from GetNeonAICharacterMovementComponent()"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this));
		MarkActivateFailed();
		K2_EndAbility();
		return;
	}


	float PlayRate = 1.f;
	//use motion warping need Vitrual Rootmotion
	if (bIsEnableMotionWarping)
	{
		for (int32 i = 0; i < JumpMontage->Notifies.Num(); i++)
		{
			if (UAnimNotifyState_MotionWarping* MotionWarping = Cast<UAnimNotifyState_MotionWarping>(JumpMontage->Notifies[i].NotifyStateClass))
			{
				MotionWarpingTime = JumpMontage->Notifies[i].GetDuration();
				break;
			}
		}

		ObservedEventTags.AddTag(TriggerTrackEventTag);
		ObservedEventTags.AddTag(MotionWarpingNotifytBeginTag);
		ObservedEventTags.AddTag(MotionWarpingNotifytEndTag);
	}
	else
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG_BOX(AICharacter, LogNeonAI, Verbose, FBox(JumpTargetLocation - 20.f, JumpTargetLocation + 20.f), FColor::Orange, TEXT("JumpTargetLocation"));
#endif
		CachedGravityScale = NeonCMC->GravityScale;
		NeonCMC->GravityScale = CustomGravityScale;
		FVector LaunchVelocity = FVector::ZeroVector;
		float JumpTime = CalculateLaunchVelocityAndTime(JumpTargetLocation, LaunchVelocity);
		if (JumpTime <= 0.0f)
		{
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from CalculateLaunchVelocityAndTime(JumpTargetLocation, LaunchVelocity) %f"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this), JumpTime);
			MarkActivateFailed();
			K2_EndAbility();
			return;
		}

		if (bFocusTargetInAir)
		{
			if (ANeonAIController* AIController = GetNeonAIController())
			{
				CachedFocusTarget = AIController->GetFocusActor();
				bCachedFocusTargetIsActor = CachedFocusTarget.IsValid();
				if (!bCachedFocusTargetIsActor) CachedFocusLocation = AIController->GetFocalPoint();
				AActor* TargetActor = const_cast<AActor*>(CachedFocusTarget.Get());
				AIController->SetFocus(TargetActor, EAIFocusPriority::Gameplay);
			}
		}
		AICharacter->LaunchCharacter(LaunchVelocity, true, true);
		PlayRate = FMath::Clamp(JumpMontage->GetPlayLength() / (JumpTime * MontageTimeExtensionFactor), 0.2f, 2.f);
	}
	
	if (!PlayAbilityMontage(JumpMontage, PlayRate))
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from PlayAbilityMontage(JumpMontage, PlayRate) %s"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this), *GetNameSafe(JumpMontage));
		MarkActivateFailed();
		K2_EndAbility();
		return;
	}
}

void UNeonAIAbilityJumpBase::OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	Super::OnAnimMontageTaskReceivedEvent(EventTag,EventData);
	
	const AActor* TargetActor = GetTargetActor();
	if (!IsValid(TargetActor))
	{
		return;
	}
	
	if (bIsEnableMotionWarping)
	{
		if (EventTag == MotionWarpingNotifytBeginTag)
		{
			ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(CurrentActorInfo->AvatarActor);
			FinalPredictVelocity = TargetActor->GetVelocity();
			FVector DeltaToTarget = TargetActor->GetActorLocation() - AICharacter->GetActorLocation();
			float DistToTarget = DeltaToTarget.Size();
			if (!MotionWarpiongHorizontalSpeedCurve.GetRichCurveConst()->IsEmpty())
			{
				MotionWarpiongHorizontalSpeed = MotionWarpiongHorizontalSpeedCurve.GetRichCurveConst()->Eval(DistToTarget);
			}
			//保证时间统一
			MotionMathingFlyTime = DistToTarget / MotionWarpiongHorizontalSpeed;
			JumpTargetLocation = CalculateJumpTargetLocation();
			DeltaToTarget = JumpTargetLocation - AICharacter->GetActorLocation();
			UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent();
			NeonCMC->SetMovementMode(EMovementMode::MOVE_Flying);
			CachedFlySpeed = NeonCMC->MaxFlySpeed;
			NeonCMC->MaxFlySpeed = 100000.f;
			NeonCMC->SetJumpTargetLocation(JumpTargetLocation);
			AICharacter->GetNeonCharacterState().AddState(ENeonCharacterState::Dive);
			DynamicPlayRate = MotionWarpingTime / MotionMathingFlyTime;
			if (GetActorInfo().IsNetAuthority())
			{
				if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
				{
					FRotator TargetRotation = DeltaToTarget.Rotation();
					FMotionWarpingTarget WarpingTarget;
					WarpingTarget.Name = MotionWarpingTargetName;
					WarpingTarget.Location = JumpTargetLocation;
					WarpingTarget.Rotation = FRotator(AICharacter->GetActorRotation().Pitch, TargetRotation.Yaw, AICharacter->GetActorRotation().Roll);
					WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
					StartTick();
					FollowBeginTime = GetWorld()->GetTimeSeconds();
				}
			}

#if ENABLE_VISUAL_LOG
			UE_VLOG_ARROW(AICharacter, LogNeonAI, Verbose, AICharacter->GetActorLocation(), JumpTargetLocation, FColor::Green, TEXT("JumpTrackDirectionOnBegin:Distan:%f,FlyTime:%f,Speed:%f，DynamicPlayRate:%f"), DistToTarget, MotionMathingFlyTime, MotionWarpiongHorizontalSpeed, DynamicPlayRate);

#endif
			if (UAnimInstance* AnimInst = GetActorInfo().GetAnimInstance())
			{
				AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), DynamicPlayRate);
			}
		}
		else if (EventTag == MotionWarpingNotifytEndTag)
		{
			if (UAnimInstance* AnimInst = GetActorInfo().GetAnimInstance())
			{
				AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), 1.f);
			}

			OnMotionWarpingFlyingEnd(CurrentActorInfo);

		}
		else if (EventTag ==  TriggerTrackEventTag)
		{
			//起跳之后的某个时候如果需要可以，通过增加Notify触发，再搜寻一次最终落点
			ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(CurrentActorInfo->AvatarActor);
			JumpTargetLocation = CalculateJumpTargetLocation();
			TargetActorLocationOnStart = TargetActor->GetActorLocation();
			FVector DeltaToTarget = JumpTargetLocation - AICharacter->GetActorLocation();
			if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
			{
				FRotator TargetRotation = DeltaToTarget.Rotation();
				FMotionWarpingTarget WarpingTarget;
				WarpingTarget.Name = MotionWarpingTargetName;
				WarpingTarget.Location = JumpTargetLocation;
				WarpingTarget.Rotation = FRotator(AICharacter->GetActorRotation().Pitch, TargetRotation.Yaw, AICharacter->GetActorRotation().Roll);
				WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
			}
#if ENABLE_VISUAL_LOG
			UE_VLOG_ARROW(AICharacter, LogNeonAI, Verbose, AICharacter->GetActorLocation(), JumpTargetLocation, FColor::Green, TEXT("JumpTrackDirectionOnTrigger"));
#endif
		}

	}
	
}
//void UNeonAIAbilityJumpBase::OnAnimMontageTaskNotifyBegin(FName NotifyName)
//{
//	//for network dynamic play rate
//	if (NotifyName == MotionWarpingNotifytName)
//	{
//		if (UAnimInstance* AnimInst = GetActorInfo().GetAnimInstance())
//		{
//			AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), DynamicPlayRate);
//		}
//	}
//}
//
//void UNeonAIAbilityJumpBase::OnAnimMontageTaskNotifyEnd(FName NotifyName)
//{
//	if (NotifyName == MotionWarpingNotifytName)
//	{
//		if (UAnimInstance* AnimInst = GetActorInfo().GetAnimInstance())
//		{
//			AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), 1.f);
//		}
//	}
//}

bool UNeonAIAbilityJumpBase::OnTick(float DeltaTime)
{
	if (!Super::OnTick(DeltaTime))
	{
		return false;
	}

	if (bIsEnableMotionWarping)
	{
		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			if (const AActor* TargetActor = GetTargetActor())
			{
				if (UAnimInstance* AnimInst = GetActorInfo().GetAnimInstance())
				{
					/*if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
					{
						const TArray<URootMotionModifier*>& Modifiers = WarpingComponent->GetModifiers();
						bool bHasRootModifier_SkewWarp = false;
						for (URootMotionModifier* Modifier : Modifiers)
						{
							if (Modifier && Modifier->GetState() == ERootMotionModifierState::Active && Modifier->IsA<URootMotionModifier_SkewWarp>())
							{
								bHasRootModifier_SkewWarp = true;
							}
						}
						AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), bHasRootModifier_SkewWarp ? DynamicPlayRate :1.f);
					}*/

					/*if (AnimInst->WasAnimNotifyStateActiveInAnyState(UAnimNotifyState_MotionWarping::StaticClass()))
					{
						AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(),DynamicPlayRate);
					}
					else
					{
						AnimInst->Montage_SetPlayRate(LastChosenMontage.Get(), 1.f);
					}*/
				}
				bool bIsCalcDirection = (GetWorld()->GetTimeSeconds() - FollowBeginTime) < JumpCalcDirTimeAfterJump;

				if (bIsCalcDirection)
				{
					//每帧平均
					FinalPredictVelocity += TargetActor->GetVelocity();
					FinalPredictVelocity/=2.f;
					JumpTargetLocation = CalculateJumpTargetLocation(true);
#if ENABLE_VISUAL_LOG
					UE_VLOG_ARROW(AICharacter, LogNeonAI, Verbose, AICharacter->GetActorLocation(), JumpTargetLocation, FColor::Orange, TEXT("FinalPredictVelocity:%s"), *FinalPredictVelocity.ToString());
#endif
				}else//结束预测之后再判断要不要锁定
				//if (bIsFlyingTime)
				{
					const FVector TargetLocation = UVMM_Library::GetActorFeetLocation(TargetActor);
					const float DistanceToLocation = FVector::Dist(JumpTargetLocation, TargetLocation);//这个得是3d范围，否则在空中会无限高度追击
					//float DotValue = TargetActor->GetVelocity().GetSafeNormal2D() | FinalFollowDirection;
					bool bIsInRange = DistanceToLocation < JumpLandFollowRange;
					{
						FVector DestLocation;
						if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
						{
							if (bIsInRange)
							{
								//还不走就别走了
								DestLocation = CalculateJumpTargetLocation(false);
							}
							else
							{
								DestLocation = JumpTargetLocation;
							}
							UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent();
							//这个判断是防止很近的时候转向玩家，很突兀
							if ((DestLocation - UVMM_Library::GetActorFeetLocation(AICharacter)).SizeSquared() > 10000.f)
							{
								NeonCMC->SetJumpTargetLocation(DestLocation);
								FMotionWarpingTarget WarpingTarget;
								WarpingTarget.Name = MotionWarpingTargetName;
								WarpingTarget.Location = DestLocation;
								FRotator TargetRotation = (DestLocation - AICharacter->GetActorLocation()).Rotation();
								WarpingTarget.Rotation = FRotator(0.f, TargetRotation.Yaw, 0.f);
								WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);

#if ENABLE_VISUAL_LOG
								UE_VLOG_ARROW(AICharacter, LogNeonAI, Verbose, AICharacter->GetActorLocation(), DestLocation, FColor::Orange, TEXT("JumpTrack:dist:%f"), DistanceToLocation/*, DotValue*/);
#endif
							}

						}
					}
				}
				/*else
				{
					EndTick();
					return false;
				}*/
			}
		}
	}
	return true;
}

void UNeonAIAbilityJumpBase::OnMotionWarpingFlyingEnd(const FGameplayAbilityActorInfo* ActorInfo)
{
	ANeonAICharacter* AICharacter = ActorInfo ? Cast<ANeonAICharacter>(ActorInfo->AvatarActor) : nullptr;
	if (UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent())
	{
		FFindFloorResult FindFloorRes;
		NeonCMC->FindFloor(AICharacter->GetActorLocation(), FindFloorRes, false);
		if (FindFloorRes.IsWalkableFloor())
		{
			NeonCMC->SetMovementMode(EMovementMode::MOVE_Walking);
		}
		else
		{
			NeonCMC->SetMovementMode(EMovementMode::MOVE_Falling);
		}
		NeonCMC->ClearJumpTargetLocation();
	}
	AICharacter->GetCharacterMovement()->MaxFlySpeed = CachedFlySpeed;
	AICharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::Dive);

	if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
	{
		WarpingComponent->RemoveWarpTarget(MotionWarpingTargetName);
	}
	EndTick();
}

void UNeonAIAbilityJumpBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

#if ENABLE_VISUAL_LOG
	UE_VLOG_BOX(ActorInfo->AvatarActor.Get(), LogNeonAI, Verbose, FBox(JumpTargetLocation - 20.f, JumpTargetLocation + 20.f), FColor::Orange, TEXT("JumpTargetLocation"));
#endif

	if (bIsEnableMotionWarping)
	{
		OnMotionWarpingFlyingEnd(ActorInfo);

	}
	else
	{
		if (UNeonAICharacterMovementComponent* NeonCMC = GetNeonAICharacterMovementComponent())
		{
			if (CachedGravityScale > 0.f)
				NeonCMC->GravityScale = CachedGravityScale;
			CachedGravityScale = -1.f;
		}
	}


	if (bFocusTargetInAir)
	{
		if (ANeonAIController* AIController = GetNeonAIController())
		{
			if (bCachedFocusTargetIsActor)
			{
				if (CachedFocusTarget.IsValid())
				{
					AIController->SetFocus(CachedFocusTarget.Get(), EAIFocusPriority::Gameplay);
				}
			}
			else
			{
				if (FAISystem::IsValidLocation(CachedFocusLocation))
				{
					AIController->SetFocalPoint(CachedFocusLocation, EAIFocusPriority::Gameplay);
				}
			}
		}
		CachedFocusLocation = FAISystem::InvalidLocation;
		CachedFocusTarget.Reset();
	}
}

FVector UNeonAIAbilityJumpBase::CalculateJumpTargetLocation(bool IsNeedPreDict/* = true*/) const
{
	if (ANeonAICharacter* MyCharacter = GetNeonAICharacter())
	{
		if (const AActor* TargetActor = GetTargetActor())
		{
			FVector TargetLocation = UVMM_Library::GetActorFeetLocation(TargetActor);
			const FVector MyLocation = MyCharacter->GetActorLocation();
			const FVector DirToMyLoc = (MyLocation - TargetLocation).GetSafeNormal2D();
			float CachedZ = TargetLocation.Z;
			
			if (IsNeedPreDict && bPredictTarget)
			{
				const float Speed = bIsEnableMotionWarping ? MotionWarpiongHorizontalSpeed : JumpHorizontalSpeed;
				const float PredictTime = FMath::Clamp((TargetLocation - MyLocation).Size() / Speed, 0.f, 5.f);
				TargetLocation = FinalPredictVelocity * PredictTime + TargetLocation;
				//TargetLocation = UNeonAIBlueprintLibrary::PredictActorLocation(TargetActor, PredictTime);
			}
			TargetLocation.Z = CachedZ;

			if (const ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor))
			{
				const float CapsuleRadius = TargetCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
				TargetLocation = TargetLocation + DirToMyLoc * (CapsuleRadius);
			}
			TargetLocation = TargetLocation + DirToMyLoc * (MyCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius());
			TargetLocation = TargetLocation + DirToMyLoc * JumpLandRange ;

			TargetLocation = MyLocation + (TargetLocation - MyLocation).GetClampedToMaxSize2D(MaxHorizontalJumpDistance);

			if (bCheckJumpTargetOnNavMesh)
			{
				if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld()))
				{
					const FNavAgentProperties NavProps = MyCharacter->GetNavAgentPropertiesRef();
					if (const ANavigationData* NavigationData = NavSys->GetNavDataForProps(NavProps))
					{
						FNavLocation NavLocation;
						if (!NavigationData->ProjectPoint(TargetLocation, NavLocation, NavigationData->GetDefaultQueryExtent()))
						{
							NEON_UE_LOG(this, LogNeonAI, Log, TEXT("UNeonAIAbilityJumpBase::CalculateLaunchVelocityAndTime, check jump target on nav mesh failed, location: %s"), *TargetLocation.ToCompactString());
							return FAISystem::InvalidLocation;
						}
						else
						{
							TargetLocation = NavLocation.Location;
						}
					}
				}
			}

			return TargetLocation;
		}
	}
	return FAISystem::InvalidLocation;
}

float UNeonAIAbilityJumpBase::CalculateLaunchVelocityAndTime(const FVector& TargetLocation, FVector& OutVelocity) const
{
	OutVelocity = FVector::ZeroVector;
	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		const FVector StartLocation = AICharacter->GetActorLocation();
		const FVector Delta = TargetLocation - StartLocation;
		FVector ToTargetDir = Delta.GetSafeNormal2D();

		if (JumpDirectionRandomDeviationAngle > 0.f)
		{
			float RandomDeviationAngle = FMath::RandRange(-JumpDirectionRandomDeviationAngle, JumpDirectionRandomDeviationAngle);
			FQuat RightQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(RandomDeviationAngle));
			ToTargetDir = RightQuat.RotateVector(ToTargetDir).GetSafeNormal2D();
		}

		const float ToTargetDistance = Delta.Size2D();
		float RandomDeviationDistance = FMath::RandRange(JumpAcceptRadius - JumpAcceptRadiusDeviation, JumpAcceptRadius + JumpAcceptRadiusDeviation);
		const float ModifiedDistance = FMath::Max(ToTargetDistance - RandomDeviationDistance, 0.f);

		FVector ModifiedTargetLocation = StartLocation + ToTargetDir * ModifiedDistance;
		ModifiedTargetLocation.Z = TargetLocation.Z;

		if (bCheckJumpTargetOnNavMesh)
		{
			if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld()))
			{
				const FNavAgentProperties NavProps = AICharacter->GetNavAgentPropertiesRef();
				if (const ANavigationData* NavigationData = NavSys->GetNavDataForProps(NavProps))
				{
					FNavLocation NavLocation;
					if (!NavigationData->ProjectPoint(ModifiedTargetLocation, NavLocation, NavigationData->GetDefaultQueryExtent()))
					{
						NEON_UE_LOG(this, LogNeonAI, Log, TEXT("UNeonAIAbilityJumpBase::CalculateLaunchVelocityAndTime, check jump target on nav mesh failed, location: %s"), *ModifiedTargetLocation.ToCompactString());
						return 0.f;
					}
				}
			}
		}

		float EstimateJumpTime = UNeonAIBlueprintLibrary::CalcLaunchVelocity(AICharacter, ModifiedTargetLocation, OutVelocity, JumpHorizontalSpeed,
			100.f, MaxJumpHeight, true, 0.5, 1.5, true, JumpTraceChannel, false, bDrawDebugInfo);
		return EstimateJumpTime;
	}
	return 0.f;
}

void UNeonAIAbilityJumpBase::OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	Super::OnReceivedAttackHitEvent(EventTag, EventData);
	if (bEnableCommonDamageInfo)
	{
		FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(EventData.TargetData, 0);
		FGameplayEffectContextHandle MeleeEffectContextHandle = GetLyraAbilitySystemComponentFromActorInfo()->MakeEffectContext();
		UAbilitySystemBlueprintLibrary::EffectContextAddHitResult(MeleeEffectContextHandle, HitResult, true);
		AActor* TargetActor = const_cast<AActor*>(EventData.Target.Get());
		if (GetDamageConfig().DamageTypeTag.IsValid() && TargetActor != nullptr)
		{
			FNeonDamageResult DamageResult = ApplyPointDamageToTarget(TargetActor, GetDamageConfig(), HitResult);
		}
		//GetLyraAbilitySystemComponentFromActorInfo()->ApplyGameplayEffectToTarget(GameplayEffectClass.GetDefaultObject(), UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor), 0, MeleeEffectContextHandle);
	}
}
