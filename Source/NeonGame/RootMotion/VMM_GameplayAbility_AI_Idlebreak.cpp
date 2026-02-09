#include "VMM_GameplayAbility_AI_Idlebreak.h"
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



UVMM_GameplayAbility_AI_Idlebreak::UVMM_GameplayAbility_AI_Idlebreak()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	//NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	// Set default values for properties if not done in the header or if they need logic
	//IsTickOnBegin = true;
	//ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	//TickRate = 0.2f;
	//IsTickEveryFrame = true;
}

UAnimInstance* UVMM_GameplayAbility_AI_Idlebreak::GetAnimInstanceFromActorInfo() const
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

UMovementComponent* UVMM_GameplayAbility_AI_Idlebreak::GetMovementComponentFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	return CurrentActorInfo->MovementComponent.Get();
}

UNeonCharacterMovementComponentBase* UVMM_GameplayAbility_AI_Idlebreak::GetVirtualCharacterMovementComponentFromActorInfo() const
{
	return Cast<UNeonCharacterMovementComponentBase>(GetMovementComponentFromActorInfo());
}

//void UVMM_GameplayAbility_AI_Idlebreak::OnRelaxedTimerEvent()
//
//{
//	// --------------------------
//	// 1. Core Component Validation
//	// 1. 核心组件校验
//	// --------------------------
//
//	// Check if movement component's character owner is valid
//	// 验证NEON移动组件（角色移动状态的核心处理器）
//	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
//	if (theMovementComp == nullptr)
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Warning, TEXT("%d, %hs: 运动组件为空，无法继续执行"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// Validate Character Owner (ensure valid reference to Neon character base)
//	// 验证角色所有者（确保有效访问Neon角色基类）
//	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
//	if (AvatarCharacter == nullptr)
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs: 无法获取有效角色所有者"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// Skip if character is not on ground (idle break only plays in ground state)
//	// 角色不在地面时跳过（待机仅在地面状态播放）
//	if (!theMovementComp->IsMovingOnGround())
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs: 角色不在地面移动，跳过处理"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// Validate Animation Instance (required for montage creation/playback)
//	// 验证动画实例（蒙太奇创建/播放的必要依赖）
//	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
//	if (!AnimInstance)
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs: 动画实例为空，无法继续执行"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// --------------------------
//	// 2. Locomotion Data Validation
//	// 2. 移动数据校验
//	// --------------------------
//	LocomotionData = AnimInstance->GetLocomotionData();
//
//	// Validate core locomotion data asset (contains idle break animation parameters)
//	// 验证核心移动数据资源（包含待机动画参数）
//	if (LocomotionData == nullptr)
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs: 运动数据(LocomotionData)为空！"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// Validate AnimationChooser (required when chooser table locomotion mode is enabled)
//	// 启用选择器表格移动模式时，验证动画选择器有效性
//	if (!LocomotionData->CanUseChooserTableLocomotionData())
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 选择表(Chooser)为空！"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// --------------------------
//	// 3. Idle Break Parameters Calculation
//	// 3. 待机参数计算
//	// --------------------------
//
//	// Create filter parameters for IDLEBREAKS status (no foot position restriction by default)
//	// 创建待机状态的选择器过滤参数（默认无脚部位置限制）
//	FChooserFilterParameters ChooserFilterParams_Idle = GetChooserFilterParameters(FChooserFootPositionSelection());
//
//	// Evaluate idle break locomotion parameters (use Chooser or default IdleParams)
//	// 评估待机移动参数（优先使用选择器，否则使用默认待机参数）
//	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Idle);
//
//	/// Validate evaluated locomotion parameters (check curves/settings completeness)
//	// 验证评估后的移动参数（检查曲线/配置完整性）
//	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Warning, TEXT("%d, %hs: 无效的运动参数(LocomotionParams)"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// --------------------------
//	// 4. Montage Preparation
//	// 4. 蒙太奇准备
//	// --------------------------
//
//	// Create virtual skill parameter group (binds locomotion data and parameter index)
//	// 创建虚拟技能参数组（关联移动数据与参数索引）
//	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);
//
//	// Initialize animation play rate and start position from parameters
//	// 从移动参数初始化动画播放速率和起始位置
//	float thePlayRate = theLocomotionParams->PlayRate;
//	float theStartPosition = theLocomotionParams->StartPosition;
//
//	// Clear existing idle montage bind events to avoid duplicate triggers
//	// 清除已有的待机蒙太奇绑定事件（避免重复触发，原注释条件预留扩展）
//	if (true/*LocomotionStatus == ELocomotionStatus::START*/)
//	{
//		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), LastMontage);
//	}
//
//	// --------------------------
//	// 5. Montage Playback & Validation
//	// 5. 蒙太奇播放与校验
//	// --------------------------
//
//	// Play idle break montage (PlaySkillMontage assigns value to PlayMontage)
//	// 播放待机蒙太奇（PlaySkillMontage会为PlayMontage赋值）
//	UAnimMontage* thePlayMontage = nullptr;
//	const int32 MontageLocalID = PlaySkillMontage(theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);
//
//	// Exit if montage playback fails (returned INDEX_NONE)
//	// 蒙太奇播放失败时退出（返回INDEX_NONE）
//	if (MontageLocalID == INDEX_NONE)
//	{
//		UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs: 播放蒙太奇失败，返回INDEX_NONE"),
//			GFrameCounter, __FUNCTION__);
//		return;
//	}
//
//	// --------------------------
//	// 6. State Caching & Log Output
//	// 6. 状态缓存与日志输出
//	// --------------------------
//
//	// Output debug log with montage playback information
//#if ENABLE_VISUAL_LOG
//	UE_VLOG_UELOG(AvatarCharacter, LogVMM_IDLEBREAKS, Verbose, TEXT("%llu,  %hs, 响应并播放待机动画成功, [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),
//		GFrameCounter,
//		__FUNCTION__,
//		*GetNameSafe(thePlayMontage),
//		MontageLocalID,
//		*ChooserFilterParams_Idle.RotationMode.ToString(),
//		*ChooserFilterParams_Idle.Stance.ToString(),
//		*UEnum::GetDisplayValueAsText(ChooserFilterParams_Idle.AngleDirection).ToString(),
//		*UEnum::GetDisplayValueAsText(ChooserFilterParams_Idle.InputDirection).ToString()
//	);
//#endif
//
//	// Cache current idle montage and ID for subsequent state management
//	// 缓存当前待机蒙太奇及ID，用于后续状态管理
//	LastMontage = thePlayMontage;
//}
//
FChooserFilterParameters UVMM_GameplayAbility_AI_Idlebreak::GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection)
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
	OutChooserFilterParameters.LocomotionStatus = ELocomotionStatus::IDLEBREAKS;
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

void UVMM_GameplayAbility_AI_Idlebreak::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(MovementComp->GetCharacterOwner());
	const UAnimMontage* Montage = LastChosenMontage.Get();
	if (Montage == nullptr)
	{
		TObjectPtr<const UVMM_LocomotionData> LocomotionData = AnimInstance->GetLocomotionData();
		// Build filter parameters for turn - in - place montage selection，Get locomotion params via chooser table
		// 构建原地转身的动画选择表筛选参数(指定运动状态与足部位置)，并且通过选择器表获取运动参数
		FChooserFilterParameters ChooserFilterParames_IdleBreak = GetChooserFilterParameters(FChooserFootPositionSelection());
		const FLocomotionParams* LocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParames_IdleBreak);

		// Check validity of obtained locomotion params (Params/config must exist)
		// 检查获取的运动参数有效性(需包含有效运动参数与配置)
		if (LocomotionParams == nullptr || !LocomotionParams->IsValid())
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_IDLEBREAKS, Verbose, TEXT("%llu,  %hs: , 退出原因：CHT选择不到合适的动画"),
				GFrameCounter,
				__FUNCTION__
			);
#endif
			MarkActivateFailed();
			K2_EndAbility();
			return;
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
		/*if (PlayMontage == nullptr)
		{
			MarkActivateFailed();
			K2_EndAbility();
			return;
		}*/
		// Cache last locomotion montage instance
		TArray<FAnimMontageInstance*> theLastMotionMontageInstances;

		const int32 MontageLocalID = PlaySkillMontage(theSkillParamsGroup, PlayMontage, thePlayRate, theStartPosition);
		if (MontageLocalID == INDEX_NONE)
		{
			MarkActivateFailed();
			K2_EndAbility();
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_IDLEBREAKS, Verbose, TEXT("%llu,  %hs: , 退出原因：播放蒙太奇失败，蒙太奇名：%s"),
				GFrameCounter,
				__FUNCTION__,
				*GetNameSafe(PlayMontage)
			);
#endif
			return;
		}
	}
	/*else
	{
		if (!PlayAbilityMontage(JumpMontage))
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_IDLEBREAKS, Verbose, TEXT("%llu,  %hs: , 退出原因：播放蒙太奇失败，蒙太奇名：%s"),
				GFrameCounter,
				__FUNCTION__,
				*GetNameSafe(JumpMontage)
			);
#endif
			MarkActivateFailed();
			K2_EndAbility();
			return;
		}
	}*/
	
}

bool UVMM_GameplayAbility_AI_Idlebreak::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const

{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			// Get and check UVMM_AnimInstance validity
			// 获取并检查UVMM动画实例有效性
			UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
			if (AnimInstance == nullptr)
			{
				UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 退出原因：UVMM动画实例无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			// Do not trigger if animation layer weight is updating (avoid layer conflict)
			// 动画层权重处于更新中时不触发(避免层冲突)
			if (AnimInstance->bUpdateLayerWeight > 0)
			{
				UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 退出原因：UpdateLayerWeight 动画层权重正在更新"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			// Get and check character movement component validity
			// 获取并检查角色运动组件有效性
			UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
			if (MovementComp == nullptr)
			{
				UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 退出原因：角色运动组件无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			TObjectPtr<const UVMM_LocomotionData> LocomotionData = AnimInstance->GetLocomotionData();
			// Check locomotion DA data validity (core config for turn-in-place)
			// 检查运动DA数据有效性(原地转身核心配置)
			if (LocomotionData == nullptr)
			{
				UE_LOG(LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 退出原因：运动DA数据无效"),
					GFrameCounter, __FUNCTION__);
				return false;
			}

			if (!MovementComp->IsMovingOnGround())
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AICharacter, LogVMM_IDLEBREAKS, Verbose, TEXT("%d, %hs, 退出原因：角色在空中,地面：%i"),
					GFrameCounter, __FUNCTION__, MovementComp->IsMovingOnGround());
#endif
				return false;
			}

			return true;
		}
	return false;
}

bool UVMM_GameplayAbility_AI_Idlebreak::ChooseMontageToPlay(const FNeonAIAbilityMontageChooseInputParams& InputParams, FNeonAIAbilityMontageChooseOutputParams& OutputParams) const
{
	const bool bSuccess = ChooseMontageToPlayInternal(InputParams, OutputParams);
	if (bSuccess)
	{
		LastChosenMontage = OutputParams.ChosenMontage;
		LastChosenMontageIndex = OutputParams.ChosenMontageIndex;
		LastChosenMontageSource = OutputParams.ChosenMontageSource;
	}
	else
	{
		LastChosenMontageIndex = INDEX_NONE;
		LastChosenMontage.Reset();
		LastChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::None;
	}
	return true;
}

int32 UVMM_GameplayAbility_AI_Idlebreak::GetFootPosition()
{
	// Calculate the foot index
	int32 theFootIndex = 1;

	// Check the animation instance is valid
	UVMM_AnimInstance* theAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (theAnimInstance == nullptr)
	{
		return theFootIndex;
	}
	TObjectPtr<const UVMM_LocomotionData> LocomotionData = theAnimInstance->GetLocomotionData();

	// Calculate the active locomotion montage foot position curve value
	FVector2f theLastRatePositionData;

	UAnimMontage* theLastMontage = LastMontage;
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

//EAngleDirection UVMM_GameplayAbility_AI_Idlebreak::GetDesiredInputDirection(FRotator* OutRotation) const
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
//

int32 UVMM_GameplayAbility_AI_Idlebreak::PlaySkillMontage(const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate, float InStartPosition, const UVMM_LocomotionData* FutureData)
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
		if (FAnimMontageInstance* ActivateMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, LastMontage))
		{
			ActivateMontageInstance->SetEnableRootMotionWarp(false);
		}

		//ActivateDataAsset = InSkillParamsGroup.DataAsset;

		// Bind montage blend out event
		MontageBlendOutDelegate.BindUObject(this, &UVMM_GameplayAbility_AI_Idlebreak::OnMontageBlendOut);
		theAnimInstance->Montage_SetBlendingOutDelegate(MontageBlendOutDelegate, LocomotionMontage);

		// Bind montage blend ended event
		MontageBlendEndedDelegate.BindUObject(this, &UVMM_GameplayAbility_AI_Idlebreak::OnMontageEnded);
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

//bool UVMM_GameplayAbility_AI_Idlebreak::ActivateAbility_Passive()
//{
//	//if ()
//	{
//
//
//		//return Super::ActivateAbility_Passive();
//	}
//	//return false;
//}

const UBTTask_MoveTo* UVMM_GameplayAbility_AI_Idlebreak::GetActiveMoveToTaskNode() const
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

void UVMM_GameplayAbility_AI_Idlebreak::OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{

}

void UVMM_GameplayAbility_AI_Idlebreak::OnMontageEnded(UAnimMontage* InMontage, bool bInterrupted)
{
	OnAnimMontageFinishedNormally();
}

