#include "VMM_GameplayAbility_AITurnInPlace.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "AIController.h"
#include "Kismet/KismetMathLibrary.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "RootMotionModifier.h"
#include "MotionWarpingComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "AI/NeonAIBlueprintLibrary.h"


// Debug
#include "DrawDebugHelpers.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "Engine/Engine.h" // For GEngine->AddOnScreenDebugMessage
#include "VisualLogger/VisualLogger.h"



UVMM_GameplayAbility_AITurnInPlace::UVMM_GameplayAbility_AITurnInPlace()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	// Set default values for properties if not done in the header or if they need logic
	IsTickOnBegin = true;
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	TickRate = 0.2f;
	//IsTickEveryFrame = true;
	bCheckTargetActor = false;
	bPausedMoveToTask = false;

}

UAnimInstance* UVMM_GameplayAbility_AITurnInPlace::GetAnimInstanceFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	// Check the self animation instance is valid, we return the result
	if (CurrentActorInfo->AnimInstance.IsValid())
	{
		return CurrentActorInfo->AnimInstance.Get();
	}

	// Check the ability system component is valid
	UAbilitySystemComponent* theAbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	if (theAbilityComponent == nullptr)
	{
		return nullptr;
	}

	// Return owner cached reference
	return theAbilityComponent->AbilityActorInfo.IsValid() ? theAbilityComponent->AbilityActorInfo->GetAnimInstance() : nullptr;
}

UMovementComponent* UVMM_GameplayAbility_AITurnInPlace::GetMovementComponentFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	return CurrentActorInfo->MovementComponent.Get();
}

UNeonCharacterMovementComponentBase* UVMM_GameplayAbility_AITurnInPlace::GetVirtualCharacterMovementComponentFromActorInfo() const
{
	return Cast<UNeonCharacterMovementComponentBase>(GetMovementComponentFromActorInfo());
}

//FRotator UVMM_GameplayAbility_AITurnInPlace::GetDesiredInputRotation() const
//{
//	// Check the ability system component is valid
//	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
//	if (theAbilityComponent == nullptr)
//	{
//		return FRotator::ZeroRotator;
//	}
//
//	// Check the avatar actor is valid
//	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
//	if (theAvatarCharacter == nullptr)
//	{
//		return FRotator::ZeroRotator;
//	}
//
//	// Get actor view rotation data
//	FVector theEyeLoc; FRotator theEyeRot;
//	theAvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);
//
//	// Get the avatar rotation
//	const FRotator theAvatarRotation = theAvatarCharacter->GetActorRotation();
////	if (AAIController* AIController = Cast<AAIController>(GetControllerFromActorInfo()))
////	{
////		//@FZJ:因为大怪视线不一定在哪，所以这样是比较稳定的。
////		const FVector FocusPoint = AIController->GetFocalPoint();
////		theEyeRot = (AIController->GetFocalPoint() - theAvatarCharacter->GetActorLocation()).Rotation();
////#if ENABLE_VISUAL_LOG
////		UE_VLOG_BOX(theAvatarCharacter, LogVMM_TURNINPLACE, Verbose,
////			FBox(FocusPoint + 10.f, FocusPoint-10.f),FColor::Blue,TEXT("TurnFocialPoint"));
////#endif
////	}
//	// Calculate the local view rotation
//	FRotator theLocalViewRotation = theEyeRot;
//
//	// Get the input rotation
//	FRotator theInputRotation = FRotator::ZeroRotator;
//	if (theAvatarCharacter && theAvatarCharacter->IsPivotalRotationMode4GameplayTag())
//	{
//		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(theAvatarCharacter->GetMovementComponent()))
//		{
//			theInputRotation = theMovementComp->GetAdjustMovementRotation();
//		}
//	}
//	else
//	{
//		theLocalViewRotation = UKismetMathLibrary::NormalizedDeltaRotator(theEyeRot, theAvatarRotation);
//	}
//
//	theLocalViewRotation.Pitch = 0.f;
//	theLocalViewRotation.Roll = 0.f;
//	theLocalViewRotation.Normalize();
//
//	// Calculate the input rotation angle
//	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();
//
//	// Return the result
//	return theDesiredInputRotation;
//}
//
//EAngleDirection UVMM_GameplayAbility_AITurnInPlace::GetDesiredInputDirection(FRotator* OutRotation) const
//{
//	// Define the default foot direction type
//	EAngleDirection theFootDirection = EAngleDirection::MAX;
//
//	// Check the ability system component is valid
//	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
//	if (theAbilityComponent == nullptr)
//	{
//		return theFootDirection;
//	}
//
//	// Check the avatar actor is valid
//	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
//	if (theAvatarCharacter == nullptr)
//	{
//		return theFootDirection;
//	}
//
//	// Get actor view rotation data
//	FVector theEyeLoc; FRotator theEyeRot;
//	theAvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);
//
//	// Get the avatar rotation
//	const FRotator theAvatarRotation = theAvatarCharacter->GetActorRotation();
//
//	// Get the input rotation
//	FRotator theInputRotation = FRotator::ZeroRotator;
//	if (theAvatarCharacter && theAvatarCharacter->IsPivotalRotationMode4GameplayTag())
//	{
//		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(theAvatarCharacter->GetMovementComponent()))
//		{
//			theInputRotation = theMovementComp->GetAdjustMovementRotation();
//		}
//	}
//
//	FRotator theLocalViewRotation = theEyeRot - theAvatarRotation;
//	theLocalViewRotation.Pitch = 0.f;
//	theLocalViewRotation.Roll = 0.f;
//	theLocalViewRotation.Normalize();
//
//	// Calculate the input rotation angle
//	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();
//
//	// Calculate the start direction type
//	theFootDirection = UVMM_Library::GetAngleDirectionType(theDesiredInputRotation.Yaw);
//
//	// Output the rotation value
//	if (OutRotation != nullptr)
//	{
//		*OutRotation = theDesiredInputRotation;
//	}
//
//	// Return the result
//	return theFootDirection;
//}

FChooserFilterParameters UVMM_GameplayAbility_AITurnInPlace::GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection)
{
	// Define the default Chooser Filter Parameters
	FChooserFilterParameters OutChooserFilterParameters = FChooserFilterParameters();

	// Check the animation instance is valid
	auto* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		return OutChooserFilterParameters;
	}

	// Check Character Is Valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return OutChooserFilterParameters;
	}

	// Check Movement Component Is Valid
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		return OutChooserFilterParameters;
	}

	// Get current movement data
	ELandingType LandingType = ELandingType::MAX;
	// Get Foot Index
	int32 FootIndex = 0;
	if (InFootPositionSelection.bIsAssignPostion)
	{
		FootIndex = InFootPositionSelection.FootIndex;
	}
	else
	{
		FootIndex = GetFootPosition();
	}

	FGameplayTag CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();

	// Get Angle Direction
	EAngleDirection AngleDirection = UNeonAIBlueprintLibrary::GetAIDesiredInputDirection(this);

	// Get Input Direction
	// @muchen：作为在CHT内的过滤条件，InputDirection和AngleDirection并非互斥关系，所以注释掉下面的几个case
	EInputDirection InputDirection = MovementComp->InputDirection;
	EInputDirection theAdjustInputDirection = EInputDirection::MAX;
	bool bIsAimToRlx = false;
	{
	}

	// Get Stop Section
	ELocomotionStopSection StopSection = ELocomotionStopSection::Normal;
	{
		
	}

	// Get Gait Transition
	// 目标步态转换
	FGameplayTag TargetGaitTransition = AvatarCharacter->GetCurrentGaitGameplayTag();

	// Get Player Input
	bool theHasMovementInput = MovementComp->HasPlayerInput();

	// Get Is Right Foot
	bool IsRightFoot = FootIndex > 0;

	// GetRotation Mode
	const FGameplayTag RotationModeTag = AvatarCharacter->GetCurrentRotationModeGameplayTag();


	// Stance Tag
	// 姿态标签
	const FGameplayTag StanceTag = AvatarCharacter->GetCurrentStanceGameplayTag();

	FGameplayTag PivotSectionTag;


	FGameplayTagContainer InjuredSeveredLimbTags;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AvatarCharacter))
	{
		InjuredSeveredLimbTags = AICharacter->GetInjuredSeveredLimbTags();
	}

	// Custom animated direction
	if (AvatarCharacter->IsPlayerControlled())
	{
		if (AvatarCharacter->GetLastRotationModeGameplayTag() != AvatarCharacter->DefaultPivotalGameplayTag
			|| AvatarCharacter->IsTargetedRotationMode4GameplayTag())
		{
			const uint64 DeltaFrame = GFrameCounter - AvatarCharacter->UpdateCharacterRotationModeFrame;
			if (DeltaFrame <= 2 || AvatarCharacter->IsTargetedRotationMode4GameplayTag())
			{
				AngleDirection = UVMM_Library::ConvertToAngleDirection(InputDirection, MovementComp->GetLastMovementRotation());
				OutChooserFilterParameters.AnimatedDirection = AnimInstance->AnimatedDirection;
			}
		}
	}

	// 计算角色与目标点的角度
	FRotator TargetRotation = AvatarCharacter->GetControlRotation();
	TargetRotation.Roll = 0.f;
	TargetRotation.Pitch = 0.f;
	const FRotator FocalRotation = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, AvatarCharacter->GetActorRotation());
	float FocalAngle = FMath::Abs(FocalRotation.Yaw);

	// Set Input Filter Parameters
	OutChooserFilterParameters.OwnerTags = AvatarCharacter->GetLocomotionTags();
	OutChooserFilterParameters.Gait.AddTag(CurrentGait);
	OutChooserFilterParameters.LocomotionStatus = ELocomotionStatus::TURNINPLACE;
	OutChooserFilterParameters.AngleDirection = AngleDirection;
	OutChooserFilterParameters.InputDirection = InputDirection;
	OutChooserFilterParameters.StopSection = StopSection;
	OutChooserFilterParameters.GaitTransition.AddTag(TargetGaitTransition);
	OutChooserFilterParameters.bHasMovementInput = theHasMovementInput;
	OutChooserFilterParameters.bIsRightFoot = IsRightFoot;
	OutChooserFilterParameters.bIsBreak = false;
	OutChooserFilterParameters.RotationMode.AddTag(RotationModeTag);
	OutChooserFilterParameters.Stance.AddTag(StanceTag);
	OutChooserFilterParameters.PivotSection.AddTag(PivotSectionTag);
	OutChooserFilterParameters.InjuredSeveredLimb = InjuredSeveredLimbTags;
	OutChooserFilterParameters.Owner = AvatarCharacter;
	OutChooserFilterParameters.LandingType = LandingType;
	OutChooserFilterParameters.FocalAngle = FocalAngle;
	// return Result
	return OutChooserFilterParameters;
}

void UVMM_GameplayAbility_AITurnInPlace::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

int32 UVMM_GameplayAbility_AITurnInPlace::PlaySkillMontage(const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate, float InStartPosition, const UVMM_LocomotionData* FutureData)
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return INDEX_NONE;
	}

	//UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	FLocomotionMontageReplicatedInfo theMontageInfo;
	theMontageInfo.LocalID = theAbilityComponent->LocallyLocomotionMontageInfo.LocalID + 1;
	theMontageInfo.AnimMontage = OutPlayMontage;
	theMontageInfo.ChooserTable = InSkillParamsGroup.ChooserTable;
	theMontageInfo.DataAsset = InSkillParamsGroup.DataAsset;
	theMontageInfo.ParamsIndex = InSkillParamsGroup.ParamsIndex;
	theMontageInfo.bRepPlayRate = !FMath::IsNearlyEqual(InPlayRate, 1.f);
	theMontageInfo.PlayRate = InPlayRate;
	theMontageInfo.bRepPosition = !FMath::IsNearlyEqual(InStartPosition, 0.f);
	theMontageInfo.Position = InStartPosition;
	theMontageInfo.BlendTime = OutPlayMontage ? OutPlayMontage->BlendIn.GetBlendTime() : -1.f;

	{
		theMontageInfo.FutureDataAsset = FutureData;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	check(theAnimInstance);

	// Play the skill params
	UAnimMontage* LocomotionMontage = theAbilityComponent->PlaySkillMontage(theMontageInfo);

	// UE_LOG(LogVMM_CoreLogic, Warning, TEXT("UVMM_GameplayAbility_Locomotion::PlaySkillMontage, Current Montage Is %s"),*GetNameSafe(LocomotionMontage));

	// Define the play condition
	if (LocomotionMontage)
	{
		if (FAnimMontageInstance* ActivateMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, TurnMontage))
		{
			ActivateMontageInstance->SetEnableRootMotionWarp(false);
		}

		//ActivateDataAsset = InSkillParamsGroup.DataAsset;

		// Bind montage blend out event
		MontageBlendOutDelegate.BindUObject(this, &UVMM_GameplayAbility_AITurnInPlace::OnTurnMontageBlendOut);
		theAnimInstance->Montage_SetBlendingOutDelegate(MontageBlendOutDelegate, LocomotionMontage);

		// Bind montage blend ended event
		MontageBlendEndedDelegate.BindUObject(this, &UVMM_GameplayAbility_AITurnInPlace::OnTurnMontageEnded);
		theAnimInstance->Montage_SetEndDelegate(MontageBlendEndedDelegate, LocomotionMontage);

		// Cache the params group data
		//SkillParamsGroup = InSkillParamsGroup;
	}

	if (FAnimMontageInstance* ActivateMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, LocomotionMontage))
	{
		ActivateMontageInstance->SetEnableMotionWeightBlend(false);
	}

	OutPlayMontage = LocomotionMontage;

	// Return the result
	return LocomotionMontage ? theMontageInfo.LocalID : INDEX_NONE;
}

bool UVMM_GameplayAbility_AITurnInPlace::CanActivateAbility_Passive()
{
	if (Super::CanActivateAbility_Passive())
	{
		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			// Get and check UVMM_AnimInstance validity
			// 获取并检查UVMM动画实例有效性
			UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
			if (AnimInstance == nullptr)
			{
				UE_LOG(LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：UVMM动画实例无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			// Do not trigger if animation layer weight is updating (avoid layer conflict)
			// 动画层权重处于更新中时不触发(避免层冲突)
			if (AnimInstance->bUpdateLayerWeight > 0)
			{
				UE_LOG(LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：UpdateLayerWeight 动画层权重正在更新"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			// Get and check character movement component validity
			// 获取并检查角色运动组件有效性
			UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
			if (MovementComp == nullptr)
			{
				UE_LOG(LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：角色运动组件无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}



			LocomotionData = AnimInstance->GetLocomotionData();
			// Check locomotion DA data validity (core config for turn-in-place)
			// 检查运动DA数据有效性(原地转身核心配置)
			if (LocomotionData == nullptr)
			{
				UE_LOG(LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：运动DA数据无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			const float CurrentSpeed2D = MovementComp->Velocity.Size2D();												// 当前2D移动速度（用于原地转身判断）
			if (!MovementComp->IsMovingOnGround() || CurrentSpeed2D > LocomotionData->ResponseTurnInPlaceSpeedFromStop )
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AICharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：角色在空中，或者在移动，或者在move中，不允许转身,地面：%i,速度：%f > %f，HasInput:%d"),
					GFrameCounter, __FUNCTION__, MovementComp->IsMovingOnGround(), 
					CurrentSpeed2D, LocomotionData->ResponseTurnInPlaceSpeedFromStop, MovementComp->HasValidPlayerInput());
#endif
				return false;
			}

			//如果想要移动
			if (MovementComp->HasValidPlayerInput())
			{
				//允许移动前转身
				if ((!LocomotionData->bResponseTurnBeforeMoveStart && CurrentSpeed2D > 1.f) || AnimInstance->GetLocomotionStatus() == ELocomotionStatus::START)
				{
#if ENABLE_VISUAL_LOG
						UE_VLOG_UELOG(AICharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：已经起步不允许转身,允许起步前转身：%d,LocomotionStaus:%s"),
							GFrameCounter, __FUNCTION__, 
							LocomotionData->bResponseTurnBeforeMoveStart,
							*UEnum::GetDisplayValueAsText(AnimInstance->GetLocomotionStatus()).ToString()
						);
#endif
						return false;
				}
			}

			// Check animation chooser validity if chooser table is enabled
			// 若启用动画选择器表，则检查选择器配置有效性
			if (LocomotionData->CanUseChooserTableLocomotionData() && LocomotionData->AnimationChooser == nullptr)
			{
				UE_LOG(LogVMM_TURNINPLACE, Verbose, TEXT("%d, %hs, 退出原因：运动DA启用选择器表，但选择器配置无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			// Check if DA config allows turn-in-place response
			// 检查DA配置是否允许响应原地转身
			if (!LocomotionData->CanResponseTurnInPlace())
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AICharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 退出原因：DA配置不允许响应原地转身，bResponseTurnInPlace为false"),
					GFrameCounter,
					__FUNCTION__
				);
#endif
				return false;
			}


			// Current gait tag.
// 当前步态标签
			const FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
			// Desired input direction.
			// 输入期望方向
			
			FRotator theDesiredRotation;
			const EAngleDirection theMoveFootDirection = UNeonAIBlueprintLibrary::GetAIDesiredInputDirection(this,&theDesiredRotation);

			// Check if desired rotation angle is within non-response range (trigger turn only when out of range)
			// 检查期望旋转角度是否在不响应范围内(仅超出范围时才触发转身)
			const FVector2D& theResponseAngleRange = LocomotionData->GetResponseTurnInPlaceAngleRange();
			if (FMath::IsWithinInclusive(theDesiredRotation.Yaw, theResponseAngleRange.X, theResponseAngleRange.Y))
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AICharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 退出原因：需要满足的旋转角度范围(%f,%f),当前期望旋转角度是%f"),
					GFrameCounter,
					__FUNCTION__,
					theResponseAngleRange.X,
					theResponseAngleRange.Y,
					theDesiredRotation.Yaw
				);
#endif
				return false;
			}
			FirstTargetRotation = (FQuat(theDesiredRotation) * FQuat(AICharacter->GetActorRotation())).Rotator();


			return true;
		}
	}
	return false;
}

bool UVMM_GameplayAbility_AITurnInPlace::ActivateAbility_Passive()
{
	//if ()
	{
		UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
		UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
		ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(MovementComp->GetCharacterOwner());
		// Build filter parameters for turn - in - place montage selection，Get locomotion params via chooser table
		// 构建原地转身的动画选择表筛选参数(指定运动状态与足部位置)，并且通过选择器表获取运动参数
		FChooserFilterParameters ChooserFilterParames_TurnInPlace = GetChooserFilterParameters(FChooserFootPositionSelection());
		ChooserFilterParames_TurnInPlace.bHasMovementInput = false;//转身不考虑是否有输入
		const FLocomotionParams* LocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParames_TurnInPlace);

		// Check validity of obtained locomotion params (Params/config must exist)
		// 检查获取的运动参数有效性(需包含有效运动参数与配置)
		if (LocomotionParams == nullptr || !LocomotionParams->IsValid())
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 退出原因：CHT选择不到合适的动画"),
				GFrameCounter,
				__FUNCTION__
			);
#endif
			return false;
		}

		// Check if turn switch condition is satisfied
		// 检查转身切换条件是否满足
		if (!CanChangeTurn(LocomotionData, LocomotionParams))
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 退出原因：不满足转身切换条件，可能是不含转身曲线或者还没达到转身曲线阈值"),
				GFrameCounter,
				__FUNCTION__
			);
#endif
			return false;
		}

		// Create skill parameter group (associate DA data with montage index)
		// 创建技能参数组(关联运动DA数据与蒙太奇索引)
		const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, LocomotionParams->Index);

		// Get montage playback config (use params from CHT)
		// 获取蒙太奇播放配置(使用运动参数中配置的的速率与起始位置)
		float thePlayRate = LocomotionParams->PlayRate;
		float theStartPosition = LocomotionParams->StartPosition;

		// Create dynamic montage for turn-in-place
		// 创建原地转身动态蒙太奇
		UAnimMontage* PlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, LocomotionParams);
		if (PlayMontage == nullptr)
		{
			return false;
		}
		// Cache last locomotion montage instance
		TArray<FAnimMontageInstance*> theLastMotionMontageInstances;

#if 0 // @TODO
		// Each every montage instance
		for (FAnimMontageInstance* theMontageInstance : theAnimInstance->MontageInstances)
		{
			// Check the montage instance is valid
			if (theMontageInstance == nullptr)
			{
				continue;
			}

			// Check is equal desired montage
			if (theMontageInstance->Montage == StartMontage || theMontageInstance->Montage == TurnMontage)
			{
				theLastMotionMontageInstances.Add(theMontageInstance);
			}

			// Always set the turn blend in time
			if (thePlayMontage->BlendIn.GetBlendTime() != 0.4f)
			{
				thePlayMontage->BlendIn.SetBlendTime(0.4f);
				thePlayMontage->BlendIn.SetBlendOption(EAlphaBlendOption::HermiteCubic);
				thePlayMontage->BlendIn.Reset();
			}
		}
#endif

		// Play turn-in-place montage and get local ID (for subsequent management)
		// 播放原地转身蒙太奇并获取本地ID(用于后续状态管理)
		const int32 MontageLocalID = PlaySkillMontage(theSkillParamsGroup, PlayMontage, thePlayRate, theStartPosition);
		if (MontageLocalID == INDEX_NONE)
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 退出原因：播放蒙太奇失败，蒙太奇名：%s"),
				GFrameCounter,
				__FUNCTION__,
				*GetNameSafe(PlayMontage)
			);
#endif
			return false;
		}
		//TrackedTargetActor = GetTargetActor();
		// Add motion warping target (ensure character rotates to desired direction)
		// 添加运动扭曲目标(确保角色旋转至期望方向)
		if (ANeonCharacterBase* GAAvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
		{
			if (ANeonAICharacter* AIChar = GetNeonAICharacter())
			{
				AIChar->SetLookAtTagEnable(false); // look at
			}
			if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
			{
				FMotionWarpingTarget WarpingTarget;
				WarpingTarget.Name = "Locomotion"; // 与动画通知中扭曲目标名保持一致
				WarpingTarget.Location = GAAvatarCharacter->GetActorLocation();

				// Determine target rotation (use control rotation if targeted mode is enabled)
				// 确定目标旋转(若启用靶向模式则使用控制旋转，否则使用输入期望旋转,但是怪物并没有输入旋转，所以怪物默认只使用Controller rotation)
				//FirstTargetRotation = /*GAAvatarCharacter->IsTargetedRotationMode4GameplayTag() ?*/ GAAvatarCharacter->GetControlRotation(); /*: GetDesiredInputRotation();*/
				FirstTargetRotation.Roll = 0.f;
				FirstTargetRotation.Pitch = 0.f;
				WarpingTarget.Rotation = FirstTargetRotation;
				//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
#if ENABLE_VISUAL_LOG
				UE_VLOG_ARROW(AvatarCharacter, LogVMM_TURNINPLACE, 
					Verbose, 
					GAAvatarCharacter->GetActorLocation(),
					GAAvatarCharacter->GetActorLocation() + FirstTargetRotation.Vector() * 1000.f,
					FColor::Yellow,TEXT("TurnTargetDirection"));
				UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 转身成功,TargetRotation：%s"),
					GFrameCounter,
					__FUNCTION__,
					*FirstTargetRotation.ToString()/*,
					*GetTargetActor()->GetName()*/
				);
#endif
				// Update warping target (create if not exist, update if exist)
				// 更新扭曲目标(不存在则创建，存在则覆盖)
				WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
			}
		}
#if 0 // @TODO
		// Pause every locomotion montage instance
		for (FAnimMontageInstance* theMontageInstance : theLastMotionMontageInstances)
		{
			// Check the montage instance is valid
			if (theMontageInstance == nullptr)
			{
				continue;
			}

			// Pause
			theMontageInstance->Pause();
		}
#endif

		// Cache turn-in-place state (for subsequent logic judgment)
		// 缓存原地转身状态(用于后续逻辑判断)
		TurnMontage = PlayMontage;
		TurnAngle = LocomotionParams->AnimatedRotation.Yaw;
		return Super::ActivateAbility_Passive();
	}
	//return false;
}

bool UVMM_GameplayAbility_AITurnInPlace::EndAbility_Passive()
{
	if (ANeonAICharacter* AIChar = GetNeonAICharacter())
	{
		AIChar->SetLookAtTagEnable(true); // look at
	}
	return Super::EndAbility_Passive();
}

bool UVMM_GameplayAbility_AITurnInPlace::OnTick_Passive(float DeltaTime)
{
	//if (!TrackedTargetActor.IsValid())
	//{
	//	return false; // Not in a state to check alignment
	//}

	// 如果目标Actor切换
	//if (TrackedTargetActor != GetTargetActor())
	//{
	//	return false;
	//}

	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{

		FRotator CurrentRotation = AICharacter->GetControlRotation();
		CurrentRotation.Pitch = CurrentRotation.Roll = 0.f;
		const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(CurrentRotation, FirstTargetRotation);
		if (FMath::IsWithin(Delta.Yaw, FollowAngleRange.X, FollowAngleRange.Y))
		{
			if (UMotionWarpingComponent* WarpingComponent = AICharacter->MotionWarpingComponent)
			{
				FMotionWarpingTarget WarpingTarget;
				WarpingTarget.Name = "Locomotion"; // 与动画通知中扭曲目标名保持一致
				WarpingTarget.Location = AICharacter->GetActorLocation();
				WarpingTarget.Rotation = CurrentRotation;
				WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
				//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
#if ENABLE_VISUAL_LOG
				UE_VLOG_ARROW(AICharacter, LogVMM_TURNINPLACE,
					Verbose,
					AICharacter->GetActorLocation(),
					AICharacter->GetActorLocation() + CurrentRotation.Vector() * 1000.f,
					FColor::Green, TEXT("TurnTargetDirection"));
				UE_VLOG_UELOG(AICharacter, LogVMM_TURNINPLACE, Verbose,
					TEXT("%llu,  %hs: , 转身矫正中：CurrentRotation:%s,delta:%s"),
					GFrameCounter,
					__FUNCTION__,
					*CurrentRotation.ToString(),
					*Delta.ToString()
				);
#endif
			}
		}
		return true;
	}

	return false;
}

const UBTTask_MoveTo* UVMM_GameplayAbility_AITurnInPlace::GetActiveMoveToTaskNode() const
{
	if (AAIController* AIController = Cast<AAIController>(GetControllerFromActorInfo()))
	{
		if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(AIController->GetBrainComponent()))
		{
			if (const UBTTask_MoveTo* MoveToTask = Cast<UBTTask_MoveTo>(BehaviorTreeComponent->GetActiveNode()))
			{
				return MoveToTask;
			}
		}
	}
	return nullptr;
}

void UVMM_GameplayAbility_AITurnInPlace::OnTurnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();

#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(GetNeonAICharacter(), LogVMM_TURNINPLACE, Verbose,
			TEXT("%llu,  %hs: , Montage:%s,打断：%d"),
			GFrameCounter,
			__FUNCTION__,
			*GetNameSafe(InMontage),
			bInterrupted
		);
#endif
	}
}

void UVMM_GameplayAbility_AITurnInPlace::OnTurnMontageEnded(UAnimMontage* InMontage, bool bInterrupted)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();

#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(GetNeonAICharacter(), LogVMM_TURNINPLACE, Verbose,
			TEXT("%llu,  %hs: , Montage:%s,打断：%d"),
			GFrameCounter,
			__FUNCTION__,
			*GetNameSafe(InMontage),
			bInterrupted
		);
#endif
	}
}

int32 UVMM_GameplayAbility_AITurnInPlace::GetFootPosition()
{
	// Calculate the foot index
	int32 theFootIndex = 1;

	// Check the animation instance is valid
	UVMM_AnimInstance* theAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (theAnimInstance == nullptr)
	{
		return theFootIndex;
	}

	// Calculate the active locomotion montage foot position curve value
	FVector2f theLastRatePositionData;

	UAnimMontage* theLastMontage = TurnMontage;
	const bool bHasPlayingLastMontage = UVMM_MontageLibrary::GetMontagePlayRatePosition(theAnimInstance, theLastMontage, theLastRatePositionData.X, theLastRatePositionData.Y, false);
	if (bHasPlayingLastMontage)
	{
		// Search the curve data
		bool bHasCurveData = false;
		const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(theLastMontage, LocomotionData->GetFootPositionCurveName(), theLastRatePositionData.Y, bHasCurveData);

		// If has the curve data, we should convert to foot position
		if (bHasCurveData)
		{
			theFootIndex = FMath::TruncToInt(theCurveValue);
		}
	}

	// Return the result
	return theFootIndex;
}

bool UVMM_GameplayAbility_AITurnInPlace::CanChangeTurn(const UVMM_LocomotionData* InData, const FLocomotionParams* InParams, bool* OutResult, float* OutBlendTime)
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return false;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		return false;
	}

	// Check last montage instance isvalid
	FAnimMontageInstance* theLastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, TurnMontage);
	if (theLastMontageInstance == nullptr)
	{
		return true;
	}

	// Calculate the montage play state
	if (!theLastMontageInstance->IsPlaying())
	{
		return true;
	}

#if 0
	// Check the global setting is valid
	UVMM_Settings* theGlobalSettings = GetMutableDefault<UVMM_Settings>();
	if (theGlobalSettings == nullptr)
	{
		return false;
	}

	// Check the rotation curve name is valid
	const FName* theRotationCurveName = theGlobalSettings->GetMotionCurveName(EMotionCurveType::YawRotationAlpha);
	if (theRotationCurveName == nullptr)
	{
		return false;
	}

	// Search the curve data
	bool bHasCurveData = false;
	const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(TurnMontage, *theRotationCurveName, theLastMontageInstance->GetPosition(), bHasCurveData);

	// Check the curve data is valid
	if (bHasCurveData == false)
	{
		return false;
	}

	// Check the rotation alpha is full weight
	if (theCurveValue > 0.975f)
	{
		return true;
	}
#endif

#if 0
	// Check the params data is valid
	if (SkillParamsGroup.DataAsset == InData && SkillParamsGroup.ParamsIndex == InParams->Index)
	{
		return false;
	}

	// Check the cached turn angle is valid
	if (TurnAngle != 0.f)
	{
		// Get the desired turn angle
		const float theDesiredAngle = InParams->AnimatedRotation.Yaw;
		if (theDesiredAngle != 0.f)
		{
			// Check the fast path rotate axis is valid
			const float theLastAxis = TurnAngle / FMath::Abs(TurnAngle);
			const float theDeisredAxis = theDesiredAngle / FMath::Abs(theDesiredAngle);
			if (theLastAxis == theDeisredAxis)
			{
				return false;
			}
		}
	}
#endif

	// Search the curve data
	bool bHasCurveData = false;
	const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(TurnMontage, "YawRotationAlpha", theLastMontageInstance->GetPosition(), bHasCurveData);

	// Check the curve data is valid
	if (bHasCurveData == false)
	{
		return false;
	}

	// Check the rotation alpha is full weight
	if (theCurveValue > 0.975f)
	{
		return true;
	}

	// Return the result
	return false;
}


