#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "LyraGameplayTags.h"
#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "VMM_Library.h"
#include "VMM_LocomotionData.h"
#include "VMM_MontageLibrary.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "VMM_PoseSearchLibrary.h"
#include "Base/Components/NeonJumpDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

bool UVMM_GameplayAbility_Locomotion::ResponseMovementJump(UNeonCharacterMovementComponentBase* InMovementComp,
                                                           const ELocomotionStatus InStatus)
{
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return false;
	}
	
	if (!ValidateJumpPreconditions(InMovementComp))
	{
		return false;
	}

	// @muchen
	// 这个阶段还是JumpStart，会在进入Pivot判断时跳出，应当放在实际进入MobileJumpLand之后再进行折返检测
	/*if (HandlePivotAnimation(InMovementComp, InStatus))
	{
		return false;
	}*/

	NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("响应移动跳跃"));

	// Get movement parameters
	FGameplayTag CurrentGait;
	EAngleDirection theMoveFootDirection;
	ECardinalDirection theMoveDirection;
	EInputDirection theInputDirection;
	GetMovementParameters(InMovementComp, InStatus, CurrentGait,
	                      theMoveFootDirection, theMoveDirection, theInputDirection);

	// Get jump params
	float StartPosition = 0.f;
	const FLocomotionParams* theJumpParams = GetJumpParams(InStatus, StartPosition);
	
	// Handle special jump status transitions
	if (HandleSpecialJumpTransitions(InMovementComp, InStatus))
	{
		return true;
	}

	// Setup and play montage
	const bool bSuccess = SetupAndPlayJumpMontage(InStatus, theJumpParams, theInputDirection, StartPosition);


	if (bSuccess)
	{
		HandleJumpStatusEffects(InMovementComp, InStatus);

		// @muchen
		// 放到这里
		if (HandlePivotAnimation(InMovementComp, GetLocomotionStatus()))
		{
			return false;
		}
	}
	else
	{
		JumpMontage = nullptr;
	}
	

	return bSuccess;
}

bool UVMM_GameplayAbility_Locomotion::ValidateJumpPreconditions(UNeonCharacterMovementComponentBase* InMovementComp)
{
	check(InMovementComp);

	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return false;
	}

	// Check the locomotion data is valid
	if (LocomotionData == nullptr)
	{
		return false;
	}

	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		return false;
	}

	return true;
}

bool UVMM_GameplayAbility_Locomotion::HandlePivotAnimation(UNeonCharacterMovementComponentBase* InMovementComp,
                                                           const ELocomotionStatus InStatus)
{
	if ((InStatus == ELocomotionStatus::JUMPLAND ||
		 InStatus == ELocomotionStatus::JUMPMOBILELAND) &&
		 InMovementComp && 
		 InMovementComp->HasPlayerInput())
	{
		/*if (UpdateMovementPivot(FLT_MAX))
		{
			return true;
		}*/

		// @muchen新增
		// 将折返累计时间临时设置为已经达到阈值，让本次 UpdateMovementPivot 里面的时间等待校验直接通过
		const float PivotWaitThreshold = LocomotionData->GetResponsePivotIntervalTime();

		// 需要备份旧值，要是这次触发折返失败需要回滚，保证只对本次尝试生效
		const float CacheResponsePivotAccumulateTime = ResponsePivotAccumulateTime;
		ResponsePivotAccumulateTime = PivotWaitThreshold;

		const bool bTriggeredResult = UpdateMovementPivot(FLT_MAX);

		// 失败反应
		if (!bTriggeredResult)
		{
			// 回滚，避免后续误触发
			ResponsePivotAccumulateTime = CacheResponsePivotAccumulateTime;
			if (ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose,
					TEXT("从JumpLand或者MobileJumpLand尝试进入Pivot失败，原本缓存的折返累计时间已回滚(%.2fs)"),ResponsePivotAccumulateTime);
			}
		}

		// 成功反应
		if (ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose,
				TEXT("JumpLand尝试Pivot，已一次性豁免等待(%.2fs)，结果=%s"),PivotWaitThreshold, bTriggeredResult ? TEXT("成功") : TEXT("失败"));
		}
		return bTriggeredResult;
	}
	return false;
}

void UVMM_GameplayAbility_Locomotion::GetMovementParameters(UNeonCharacterMovementComponentBase* InMovementComp,
                                                            const ELocomotionStatus InStatus,
                                                            FGameplayTag& OutGait,
                                                            EAngleDirection& OutMoveFootDirection,
                                                            ECardinalDirection& OutMoveDirection,
                                                            EInputDirection& OutInputDirection)
{
	if (!InMovementComp && !InMovementComp->CharacterBase)
	{
		return;
	}

	OutGait = InMovementComp->HasPlayerInput() ? InMovementComp->CharacterBase->GetCurrentGaitGameplayTag() : FGameplayTag::EmptyTag;
	OutMoveFootDirection = GetDesiredInputDirection();
	OutMoveDirection = InMovementComp->GetAdjustMovementCardinalDirection();
	OutInputDirection = InMovementComp->InputDirection;

	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());

	// Handle targeted rotation mode
	// ZLF10001
	// if (AvatarCharacter && AvatarCharacter->IsTargetedRotationMode())
	if (AvatarCharacter && AvatarCharacter->IsTargetedRotationMode4GameplayTag())
	{
		if (InStatus == ELocomotionStatus::JUMPSTART)
		{
			/*OutGaitAxisRange = FIntPoint(0);*/
			OutGait = FGameplayTag::EmptyTag;
			return;
		}

		const bool bIsNotCardinalDirection = OutInputDirection == EInputDirection::ForwardLeft ||
			OutInputDirection == EInputDirection::ForwardRight ||
			OutInputDirection == EInputDirection::BackwardLeft ||
			OutInputDirection == EInputDirection::BackwardRight;

		if (bIsNotCardinalDirection && InStatus == ELocomotionStatus::JUMPMOBILELAND)
		{
			if (ResponseMovementStart(OutGait, OutMoveFootDirection, OutMoveDirection))
			{
				OutGait = FGameplayTag::EmptyTag;
			}
		}
	}
}

const FLocomotionParams* UVMM_GameplayAbility_Locomotion::GetJumpParams(const ELocomotionStatus InStatus, float& InStartPosition)
{
	// 获取ANeonCharacterBase
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：角色转换为ANeonCharacterBase失败"));
		return nullptr;
	}

	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：动画实例无效"));
		return nullptr;
	}

	// 检查LocomotionData
	if (!LocomotionData)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：LocomotionData 为 nullptr"));
		return nullptr;
	}
	
	const FLocomotionParams* theJumpParams = nullptr;

	if (LocomotionData->CanUseChooserTableLocomotionData())
	{
		// 最优姿势匹配的播放位置,仅限于用自身Asset时使用（由ComparePose输出）
		float theSearchPosition = 0.f;
		
		FChooserFilterParameters ChooserFilterParams_JumpParams1 = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection(true, 0));
		FChooserFilterParameters ChooserFilterParams_JumpParams2 = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection(true, 1));

		const FLocomotionParams* JumpParams1 = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_JumpParams1);
		const FLocomotionParams* JumpParams2 = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_JumpParams2);

		if (JumpParams1 && JumpParams1->Asset)
		{
			FAnimMontageInstance* ActiveMontageInstance1 = UVMM_MontageLibrary::GetMontageInstance(
				AnimInstance,
				JumpParams1->Asset,
				true
			);
			if (ActiveMontageInstance1 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
			{
				return nullptr;
			}
		}

		if (JumpParams2 && JumpParams2->Asset)
		{
			FAnimMontageInstance* ActiveMontageInstance2 = UVMM_MontageLibrary::GetMontageInstance(
				AnimInstance,
				JumpParams2->Asset,
				true
			);
			if (ActiveMontageInstance2 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
			{
				return nullptr;
			}
		}

		// 同时存在两个候选时，尝试用姿势比较选择最佳参数
		if (JumpParams1 && JumpParams2)
		{
			// 先检查 ComparePose 返回值是否非空，避免空指针解引用
			if (auto ComparedParams = ComparePose({JumpParams1, JumpParams2}, theSearchPosition))
			{
				theJumpParams = ComparedParams;
				// 检查一下如果是使用借助的SearchAsset，那么不用使用他查询的BestPose作为StartPosition
				InStartPosition = (theJumpParams && theJumpParams->GetSearchAsset() == theJumpParams->SearchAsset)
								? theJumpParams->StartPosition
								: theSearchPosition;
			}
			else
			{
				// 严格判空后访问 Asset，优先级不变（有 Asset 优先，均有选1）
				theJumpParams = (JumpParams1 && JumpParams1->Asset) ? JumpParams1
							  : (JumpParams2 && JumpParams2->Asset) ? JumpParams2
							  : nullptr;
				
				// 最终赋值前再判空，避免解引用空指针
				if (theJumpParams)
				{
					InStartPosition = theJumpParams->StartPosition;
				}
			}
		}
		else
		{
			// 只有一个候选或都为 nullptr，统一处理
			theJumpParams = JumpParams1 ? JumpParams1 : JumpParams2;
			if (theJumpParams)
			{
				InStartPosition = theJumpParams->StartPosition;
			}
		}

		if (theJumpParams)
		{
			FChooserFilterParameters DebugFilterParameters = theJumpParams == JumpParams1 ? ChooserFilterParams_JumpParams1 : ChooserFilterParams_JumpParams2;
			FString DebugJumpStatusString = *UEnum::GetDisplayValueAsText(InStatus).ToString();
			FString DebugJumpFootString = DebugFilterParameters.bIsRightFoot ? TEXT("右脚") : TEXT("左脚");
			
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("获取 [%s] 的筛选参数,  [脚步为] %s,  [角度方向] %s,  [输入方向] %s, [落地类型] %s "),
			   *DebugJumpStatusString,
			   *DebugJumpFootString,
			   *UEnum::GetDisplayValueAsText(DebugFilterParameters.AngleDirection).ToString(),
			   *UEnum::GetDisplayValueAsText(DebugFilterParameters.InputDirection).ToString(),
			   *UEnum::GetDisplayValueAsText(DebugFilterParameters.LandingType).ToString()
			   );

			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("获取 [%s] 的结果参数,  [索引] %d,  [资产] %s,  [开始位置] %f,  [运动状态] %s "),
			   *DebugJumpStatusString,
			   theJumpParams->Index,
			   *theJumpParams->Asset.GetName(),
			   theJumpParams->StartPosition,
			   *UEnum::GetDisplayValueAsText(theJumpParams->LocomotionStatus).ToString()
			   );
		}
	}

	return theJumpParams;
}

bool UVMM_GameplayAbility_Locomotion::HandleSpecialJumpTransitions(UNeonCharacterMovementComponentBase* InMovementComp,
                                                                   const ELocomotionStatus InStatus)
{
	// if ((LocomotionStatus == ELocomotionStatus::JUMPSTART) && (InStatus == ELocomotionStatus::JUMPMOBILELAND) && JumpStartGait != UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle())
	// {
	// 	// 平地跳，接平地落地，不切动画
	// 	SetLocomotionStatus(InStatus);
	// 	return true;
	// }

	if ((LocomotionStatus == ELocomotionStatus::JUMPSTART) && (InStatus == ELocomotionStatus::JUMPLAND) && JumpStartGait == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle())
	{
		// 原地起跳
		SetLocomotionStatus(InStatus);
		return true;
	}

	return false;
}

void UVMM_GameplayAbility_Locomotion::WarpJumping(const ELocomotionStatus InStatus, const FLocomotionParams* JumpParams, UAnimInstance* theAnimInstance)
{
	if (InStatus == ELocomotionStatus::JUMPSTART && JumpMontage && JumpStartGait != UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle())
	{
		if (const FLocomotionJumpParam* JumpParam = JumpParams->GetCustomParam<FLocomotionJumpParam>())
		{
			FAnimExtractContext Context;
			FTransform RootMotion = JumpMontage->ExtractRootMotionFromTrackRange(JumpParam->JumpAnalysis.PreLaunchEndTime, JumpParam->JumpAnalysis.FallingEndTime, Context);

			ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
			if (AvatarCharacter && AvatarCharacter->IsPlayerControlled())
			{
				UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(AvatarCharacter->GetCharacterMovement());

				UWorld* World = AvatarCharacter->GetWorld();
				if (MovementComp && World && AvatarCharacter->GetCapsuleComponent() && MovementComp->JumpDataAsset && MovementComp->JumpDataAsset->bEnableWarpJumping)
				{
					FVector CurrentLocation = AvatarCharacter->GetActorLocation() - FVector(0, 0, AvatarCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
					FRotator DesiredRotation = GetDesiredInputRotation();
					FVector JumpDirection = FRotationMatrix(FRotator(0, DesiredRotation.Yaw, 0)).GetScaledAxis(EAxis::X);
					FVector RootMotionTranslation = RootMotion.GetTranslation();
					float HorizontalDistance = FVector::VectorPlaneProject(RootMotionTranslation, FVector::UpVector).Size();
					float VelocityDistance = (MovementComp->Velocity * .2f).Size2D();
					FVector AnimExpectedLandingLocation = CurrentLocation + JumpDirection * (HorizontalDistance + VelocityDistance) + FVector(0, 0, RootMotionTranslation.Z);
					FHitResult HitResult;
					FVector Start = AnimExpectedLandingLocation + FVector(0, 0, 100);
					FVector End = AnimExpectedLandingLocation - FVector(0, 0, 100);
					FCollisionQueryParams QueryParams;
					QueryParams.AddIgnoredActor(AvatarCharacter);

					FVector ActualLandingLocation = AnimExpectedLandingLocation;
					if (World->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams))
					{
						ActualLandingLocation = HitResult.Location;
					}

					float HeightDifference = ActualLandingLocation.Z - CurrentLocation.Z;
					float SlopeAngle = FMath::Atan2(HeightDifference, HorizontalDistance);
					float SlopeDegrees = FMath::RadiansToDegrees(SlopeAngle);
					if (theAnimInstance && MovementComp->JumpDataAsset->SlopeMappingCurve)
					{
						float ScaleFactor = MovementComp->JumpDataAsset->SlopeMappingCurve->GetFloatValue(SlopeDegrees);
						UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, JumpMontage)->SetRootMotionTranslationScale(ScaleFactor);
					}

					// DrawDebugSphere(World, AnimExpectedLandingLocation, 10.0f, 12, FColor::Blue, false, 5.0f);
					// DrawDebugSphere(World, ActualLandingLocation, 10.0f, 12, FColor::Red, false, 5.0f);
					// DrawDebugLine(World, CurrentLocation, AnimExpectedLandingLocation, FColor::Blue, false, 5.0f);
					// DrawDebugLine(World, CurrentLocation, ActualLandingLocation, FColor::Red, false, 5.0f);
					// GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, FString::Printf(TEXT("Slope: %.2f degrees"), SlopeDegrees));
				}
			}
		}
	}
}

bool UVMM_GameplayAbility_Locomotion::SetupAndPlayJumpMontage(const ELocomotionStatus InStatus,
                                                              const FLocomotionParams* JumpParams,
                                                              const EInputDirection& InputDirection, const float& InStartPosition)
{
	if (!JumpParams)
	{
		return false;
	}
	// Define the skill params group data
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, JumpParams->Index);

	// Calculate the start position
	float thePlayRate = JumpParams->PlayRate;
	float theStartPosition = FMath::IsNearlyZero(InStartPosition) ? JumpParams->StartPosition : InStartPosition;

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (!theAnimInstance)
	{
		return false;
	}

	UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	// Make a dynamic montage
	UAnimMontage* thePlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(theAnimInstance, JumpParams);

	if (InStatus == ELocomotionStatus::JUMPSTART)
	{
		if (FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, GetLocomotionMontage()))
		{
			theStartPosition = UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(theAnimInstance, LastMontageInstance, thePlayMontage,
			                                                                         LocomotionData->PoseSearchBones, JumpParams->SearchRanges);
		}
	}

	if (InStatus == ELocomotionStatus::JUMPLAND || InStatus == ELocomotionStatus::JUMPMOBILELAND)
	{
		// Cache Jump Land Gait For Stop
		JumpLandGait = JumpStartGait;
		JumpStartGait = FGameplayTag::EmptyTag;
	}

	// Play the skill params
	const int32 MontageLocalID = PlaySkillMontage(InStatus, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);

	if (MontageLocalID == INDEX_NONE)
	{
		return false;
	}

	// Cache montage data
	JumpMontage = thePlayMontage;
	LocomotionMontages.Add(JumpParams->LocomotionStatus, {thePlayMontage, MontageLocalID});
	SetLocomotionStatus(JumpParams->LocomotionStatus);


	// const UEnum* EnumPtr = StaticEnum<ELocomotionStatus>();
	// if (EnumPtr)
	// {
	// 	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("SetupAndPlayJumpMontage: %s"), 
	// 		*EnumPtr->GetDisplayNameTextByValue((int64)JumpParams->LocomotionStatus).ToString());
	// }
	ActivatedInputDirection = InputDirection;
	WarpJumping(InStatus, JumpParams, theAnimInstance);
	
	return true;
}

void UVMM_GameplayAbility_Locomotion::HandleJumpStatusEffects(UNeonCharacterMovementComponentBase* InMovementComp,
                                                              const ELocomotionStatus InStatus)
{
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	switch (LocomotionStatus)
	{
	case ELocomotionStatus::JUMPSTART:
		if (AvatarCharacter && AvatarCharacter->IsPlayerControlled())
		{
			InMovementComp->SetMovementMode(MOVE_Jumping);
			if (InMovementComp->HasPlayerInput())
			{
				FRotator TargetRotation = FRotator::ZeroRotator;
				TargetRotation.Yaw = GetDesiredInputRotation().Yaw;
				InMovementComp->SetJumpStartTargetRotation(TargetRotation);
				// InMovementComp->PhysicsDesiredRotation(FLT_MAX, TargetRotation);
				// NEON_UE_LOG(this, LogNeonVMM,Warning,TEXT("TargetRotation:%s"),*TargetRotation.ToString());
			}
		}
		break;
	default: break;
	}
}


void UVMM_GameplayAbility_Locomotion::HandleJumpLandEvent(const FGameplayEventData* Payload)
{
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (MovementComp)
	{
		ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(MovementComp->GetCharacterOwner());
		if (Character && Character->IsLocallyControlled())
		{
			if (!MovementComp->HasValidPlayerInput())
			{
				ResponseMovementDirection(MovementComp);
			}
		}
	}
}

UAnimNotifyState_JumpLand::UAnimNotifyState_JumpLand()
	: bHasExecutedStop(false)
{
}

void UAnimNotifyState_JumpLand::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	bHasExecutedStop = false;
}

void UAnimNotifyState_JumpLand::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!bHasExecutedStop)
	{
		if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(MeshComp->GetOwner()))
		{
			UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(Character->GetCharacterMovement());
			if (MovementComp && !MovementComp->HasValidPlayerInput() && MovementComp->IsMovingOnGround())
			{
				if (UAbilitySystemComponent* AbilitySystem = Character->GetAbilitySystemComponent())
				{
					FGameplayEventData EventData;
					EventData.Instigator = Character;
					EventData.Target = Character;
					AbilitySystem->HandleGameplayEvent(LyraGameplayTags::Neon_Event_JumpLand, &EventData);
					bHasExecutedStop = true;
				}
			}
		}
	}
}

void UAnimNotifyState_JumpLand::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	bHasExecutedStop = false;
	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
