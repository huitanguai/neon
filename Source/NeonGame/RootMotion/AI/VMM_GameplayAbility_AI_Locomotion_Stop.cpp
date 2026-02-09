#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Stop.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Base/Character/NeonCharacterBase.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "MotionWarpingComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/SkeletalMeshComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "RootMotion/VMM_Character.h"
#include "AbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RootMotionModifier.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/NeonAnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonLogSetting.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"


UVMM_GameplayAbility_AI_Locomotion_Stop::UVMM_GameplayAbility_AI_Locomotion_Stop(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	LocomotionStatus = ELocomotionStatus::STOP;
	bRetriggerInstancedAbility = true;//防止不触发
}


bool UVMM_GameplayAbility_AI_Locomotion_Stop::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!ULyraGameplayAbility::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// --- migrate full ResponseMovementStart logic from original AILocomotion ---

	// Validate owner / movement / anim instance
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return false;
	}

	UNeonCharacterMovementComponentBase* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		return false;
	}

	// Validate locomotion data through anim instance
	UVMM_AnimInstance* VmmAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!VmmAnimInstance)
	{
		return false;
	}

	const UVMM_LocomotionData* LocomotionData = VmmAnimInstance->GetLocomotionData();
	if (!LocomotionData)
	{
		return false;
	}

	// Check if locomotion data allows start step and chooser is valid
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		return false;
	}

	for (FAnimMontageInstance* theMontageInstance : VmmAnimInstance->MontageInstances)
	{
		// Block if montage instance is invalid (prevent null reference crash)
		// 存在无效蒙太奇实例时直接禁止变更（避免空指针崩溃）
		if (theMontageInstance == nullptr)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：检测到无效的蒙太奇实例"));
			return false;
		}
	}


	// 检查DA配置是否允许停止动作（在DA中配置）
	if (!LocomotionData->CanResponseStopStep())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置不允许停止（CanResponseStopStep返回false）"));
		return false;
	}
	/*if (!CanResponseChangeMoving())
	{
		return false;
	}*/

	return true;
}



void UVMM_GameplayAbility_AI_Locomotion_Stop::ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
	const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
	const FGameplayEventData* InTriggerEventData)
{
	Super::ActivateAbility(InHandle, InActorInfo, InActivationInfo, InTriggerEventData);


	UVMM_AnimInstance* AnimInstance = GetAnimInstanceFromActorInfo_Safe();;
	if (!AnimInstance)
	{
		EndStateAbilityFailed();
		return;
	}


	if (ResponseMovementStop() == false)
	{
		EndStateAbilityFailed();

	}
}



bool UVMM_GameplayAbility_AI_Locomotion_Stop::ResponseMovementStop()
{
	// --------------------------
	// 1. Validate core components
	// --------------------------

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}

	// Get and validate animation instance 
	// 获取并验证动画实例
	UNeonMonster_AnimInstance* AnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("警告：动画实例无效，无法触发停止"));
		return false;
	}

	// Get and validate Neon movement component (provides input/playback state)
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}
	const UVMM_LocomotionData* LocomotionData = AnimInstance->GetLocomotionData();
	// Validate locomotion DA data (core config for stop parameters)
	// 验证运动DA数据
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据（LocomotionData）无效"));
		return false;
	}

	// Check if DA config allows stop step (configurable in DA)
	// 检查DA配置是否允许停止动作（在DA中配置）
	if (!LocomotionData->CanResponseStopStep())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置不允许停止（CanResponseStopStep返回false）"));
		return false;
	}

	// --------------------------
	// 2. Calculate stop-related data
	// --------------------------

	// 2.1 Determine foot index (used for stop animation alignment)
	// 2.1 计算脚部索引（用于停止动画对齐）

	int32 theFootIndex = 1;	// 默认脚部索引（1=右）
	//FVector2f theLastRatePositionData;	// X=播放速率，Y=上一个运动蒙太奇的播放位置
	UAnimMontage* theLastMontage = GetLastLocomotionMontage();	// 获取上一个播放的运动蒙太奇
	// Check if last montage is playing and get its rate/position
	// 检查上一个蒙太奇是否在播放，并获取其速率/位置
	//const bool bHasPlayingLastMontage = UVMM_MontageLibrary::GetMontagePlayRatePosition(AnimInstance, theLastMontage, theLastRatePositionData.X, theLastRatePositionData.Y, false);
	//if (bHasPlayingLastMontage)
	//{
	//	// Search the curve data
	//	bool bHasCurveData = false;
	//	// Get foot position curve value from last montage (to determine current foot)
	//	// 从上个蒙太奇获取脚部位置曲线值（判断当前支撑脚）
	//	const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(theLastMontage, LocomotionData->GetFootPositionCurveName(), theLastRatePositionData.Y, bHasCurveData);

	//	// Convert curve value to foot index if curve data exists
	//	// 若曲线数据存在，将曲线值转换为脚部索引（整数映射）
	//	if (bHasCurveData)
	//	{
	//		theFootIndex = FMath::TruncToInt(theCurveValue);
	//	}
	//}

	//// 2.2 Determine stop section (Normal/Immediate; affects animation playback)
	//// 2.2 确定停止分段（正常/立即；影响动画播放方式）

	//const EInputDirection StopDirection = theMovementComp->LastInputDirection;	// 停止前的输入方向	
	//ELocomotionStopSection StopSection = ELocomotionStopSection::Normal;	// 默认：正常停止

	//// Use Immediate stop if current state is START and montage is in early phase
	//// 若当前状态为起步，且蒙太奇处于早期阶段（权重不足/位置靠前），使用立即停止
	//if (GetOwnerLocomotionStatus() == ELocomotionStatus::START)
	//{
	//	if (FAnimMontageInstance* ActivatedMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLastLocomotionMontage()))
	//	{
	//		// Immediate stop condition: montage weight not full OR position ≤ 0.3s
	//		// 立即停止条件：蒙太奇权重未达满值 或 播放位置≤0.3秒
	//		if (!FAnimWeight::IsFullWeight(ActivatedMontageInstance->GetWeight()) || ActivatedMontageInstance->GetPosition() <= 0.3f)
	//		{
	//			StopSection = ELocomotionStopSection::Immediate;
	//		}
	//	}
	//}

	// --------------------------
	// 3. Get optimal stop parameters
	// --------------------------

	// Base stop parameters (no specific foot selection)
	// 基础停止参数（不指定特定脚部）
	FChooserFilterParameters ChooserFilterParams = GetChooserFilterParameters(FChooserFootPositionSelection());
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams);
	float theSearchPosition = 0.f; // 从姿势对比得到的最优播放位置
		// Create dynamic montage from locomotion parameters (slot animation wrapper)

	// Foot-specific stop parameters (compare left/right to select optimal pose; NEW logic)
	// 脚部特定停止参数（对比左右脚选择最优姿势；新增逻辑）

	// Foot-specific stop parameters (compare left/right to select optimal pose; NEW logic)
	// 脚部特定停止参数（对比左右脚选择最优姿势；新增逻辑）
//#if 1 // NEW @TODO:怪物先不分左右脚停步，本身也没做响应的动画和逻辑
//
//	// Left Foot (LF) stop params: filter for left foot (-1 = left foot flag)
//	// 左脚（LF）停止参数：筛选左脚配置（-1=左脚标记）
//	FChooserFilterParameters ChooserFilterParams_LF = GetChooserFilterParameters(FChooserFootPositionSelection(true, -1));
//	const FLocomotionParams* LF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_LF);
//
//	// Right Foot (RF) stop params: filter for right foot (1 = right foot flag)
//	// 右脚（RF）停止参数：筛选右脚配置（1=右脚标记）
//	FChooserFilterParameters ChooserFilterParams_RF = GetChooserFilterParameters( FChooserFootPositionSelection(true, 1));
//	const FLocomotionParams* RF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_RF);
//
//	// Compare base/LF/RF params and select optimal one (updates theSearchPosition)
//	// 对比基础/左脚/右脚参数，选择最优运动参数（更新theSearchPosition）
//	theLocomotionParams = ComparePose({ theLocomotionParams, LF_PARAMS, RF_PARAMS }, theSearchPosition);
//#endif

	// Validate final stop parameters (must have valid animation asset)
	// 验证最终停止参数（必须包含有效的动画资源）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("警告：停步参数无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "), *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
			*ChooserFilterParams.RotationMode.ToString(),
			*ChooserFilterParams.Stance.ToString(),
			*UEnum::GetDisplayValueAsText(ChooserFilterParams.AngleDirection).ToString(),
			*UEnum::GetDisplayValueAsText(ChooserFilterParams.InputDirection).ToString()
		);

		return false;
	}

	// 根据移动参数创建动态蒙太奇（插槽动画封装）
	UAnimMontage* PlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, theLocomotionParams);
	//
	//
	//
	//	// Get last played locomotion montage for comparison
	//	// 获取上一个播放的移动蒙太奇用于对比
	if (theLastMontage)
	{
		// Reserved for last locomotion parameters (future extension)
		// 预留上一个移动参数（未来扩展用）
		const FLocomotionParams* LastLocomotionParams = nullptr;

		// Match blend remaining time if currently blending out (avoid abrupt transition)
		// 处于混合退出状态时，匹配蒙太奇混合剩余时间（避免突变）
		if (bIsBlendingOut)
		{
			UVMM_MontageLibrary::MatchingMontageBlendRemainingTime(AnimInstance, theLastMontage, PlayMontage);
		}

		// Get exact play position of the last montage
		// 获取上一个蒙太奇的精确播放位置
		const float LastPosition = UVMM_MontageLibrary::GetMontagePlayPosition(GetAnimInstanceFromActorInfo_Safe(), theLastMontage, false);

		// Use time matching if in the same sync group (maintain animation rhythm)
		// 同一同步组时使用时间匹配（保持动画节奏一致）
		/*if (theLocomotionParams->SyncGroup.GroupName != NAME_None && LastLocomotionParams && LastLocomotionParams->SyncGroup.GroupName == theLocomotionParams->SyncGroup.GroupName)
		{
			StartPosition = LastPosition;
		}*/
		// Use pose matching if montage instance exists (optimal start position calculation)
		// 蒙太奇实例存在时，通过姿态匹配计算最优起始位置
		if (FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, theLastMontage))
		{
			// No restricted search time range
			//TArray<FFloatRange> EmptySearchRanges;

			// Compare poses between last and current montage to get start position
			// 对比上一个与当前蒙太奇的姿态，计算起始位置
			theSearchPosition = UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(AnimInstance, LastMontageInstance, PlayMontage, LocomotionData->PoseSearchBones, theLocomotionParams->SearchRanges, LocomotionData->bUseComponentPoseSearchBones);
		}

		// Debug log for pose matching
		// 姿态匹配调试日志
#if ENABLE_VISUAL_LOG
		UE_VLOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%d, %hs, 姿态匹配结果：上一个蒙太奇=%s, 播放位置=%.2f, 当前蒙太奇=%s, 起始位置=%.2f"),
			GFrameCounter, __FUNCTION__,
			*theLastMontage->GetName(),
			LastPosition,
			*PlayMontage->GetName(),
			theSearchPosition);
#endif
	}

	// Create skill parameter group (associate DA data with params index)
	// 创建技能参数组（关联DA数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);

	// Calculate montage start position: max of default start & optimal search position
	// 计算蒙太奇起始位置：取默认起始位置与最优搜索位置的最大值
	float thePlayRate = theLocomotionParams->PlayRate;
	float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition);

	// Adjust start position using meta data (for early stop in START/PIVOT state)
	// 利用元数据调整起始位置（针对起步/折返状态的早期停止）
	//if (bHasPlayingLastMontage)
	//{
	//	switch (GetOwnerLocomotionStatus())
	//	{
	//	case ELocomotionStatus::START:
	//	case ELocomotionStatus::PIVOT:
	//		// Use meta start position if last montage is in early phase (<0.4s)
	//		// 若上个蒙太奇处于早期阶段（<0.4秒），使用元数据起始位置（动态速度适配）
	//		if (theLastRatePositionData.Y < 0.4f) // Should calculate dynamic speed
	//		{
	//			if (theLocomotionParams->MetaStartPosition.Num() > 0)
	//			{
	//				theStartPosition = FMath::Max(theStartPosition, theLocomotionParams->MetaStartPosition[0]);
	//			}
	//		}
	//		break;
	//	}
	//}

	// Clear existing bind events for current locomotion montage (avoid duplicate callbacks)
	// 清理当前运动蒙太奇的绑定事件（防止重复回调）

	// Note: Forced to true (original condition: LocomotionStatus == STOP)
	// 注：当前强制清理（原始条件为“当前运动状态是停止”）

	if (true/*LocomotionStatus == ELocomotionStatus::STOP*/)
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo_Safe(), GetLastLocomotionMontage());
	}

	// --------------------------
	// 5. Play stop montage
	// --------------------------

	// Play the skill params
	// 播放停步蒙太奇
	UAnimMontage* thePlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::STOP, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);

	// If montage play fails, return early
	// 若蒙太奇播放失败，提前返回
	if (MontageLocalID == INDEX_NONE)
	{

		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：播放停止蒙太奇失败，本地ID %d 无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "), MontageLocalID,
			*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
			*ChooserFilterParams.RotationMode.ToString(),
			*ChooserFilterParams.Stance.ToString(),
			*UEnum::GetDisplayValueAsText(ChooserFilterParams.AngleDirection).ToString(),
			*UEnum::GetDisplayValueAsText(ChooserFilterParams.InputDirection).ToString()
		);

		return false;
	}

	//6. stop motion warping
	if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
	{
		WarpingComponent->RemoveWarpTarget(LOCOMOTION_WARPTARGET_NAME);
		if (AAIController* AIController = Cast<AAIController>(AvatarCharacter->GetController()))
		{
			if (UNeonAIPathFollowingComponent* NeonAIPathFollowCompoent = Cast<UNeonAIPathFollowingComponent>(AIController->GetPathFollowingComponent()))
			{
				const FVector CurrentLocation = theMovementComp->GetFeetLocation();
				const FVector CurrentTarget = NeonAIPathFollowCompoent->GetLastPathDestination();
				//给一个最大范围，防止能warping过去
				const float WarpDist = FVector::Dist(CurrentTarget, AvatarCharacter->GetActorLocation());
				const float MinWarpDist = NeonAIPathFollowCompoent->GetCachedBrakingDistance() * 0.5f;
				const float MaxWarpDist = NeonAIPathFollowCompoent->GetCachedBrakingDistance() * 1.5f;
				if (FMath::IsWithin(WarpDist, MinWarpDist, MaxWarpDist))
				{
					FMotionWarpingTarget WarpingTarget;
					WarpingTarget.Name = LOCOMOTION_WARPTARGET_NAME;								// 必须与动画通知中的目标名一致
					WarpingTarget.Location = CurrentTarget;	// warping到目标点的位置
					WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
#if ENABLE_VISUAL_LOG
					UE_VLOG_ARROW(AnimInstance, LogVMM_STOP, Verbose, CurrentLocation, CurrentTarget, FColor::Cyan, TEXT("MovementStop Motion Warping"));
#endif
				}
				else
				{
#if ENABLE_VISUAL_LOG
					UE_VLOG_ARROW(AnimInstance, LogVMM_STOP, Verbose, CurrentLocation, CurrentTarget, FColor::Red, TEXT("MovementStop Fail Motion Warping"));
					UE_VLOG(AnimInstance, LogVMM_STOP, Verbose, TEXT("MovementStop can't go to the destination:Dist:%f,Min:%f,Max%f:the warp change so lot"),
						WarpDist, MinWarpDist, MaxWarpDist);
#endif
				}
			}

		}
	}

	// --------------------------
	// 7. Debug log & state cache
	// --------------------------

	// Cache stop-related data (for subsequent state checks)
	// 缓存停止相关数据（供后续状态检查使用）
	//JumpLandGait = FGameplayTag::EmptyTag;	// 清除跳跃着陆步态标签（避免残留状态影响停止逻辑）
	//StopMontage = thePlayMontage;	// 缓存当前播放的停止蒙太奇
	SetLocomotionMontage( thePlayMontage, MontageLocalID );	// 添加到运动蒙太奇映射表
	SetOwnerLocomotionStatus();	// 更新当前运动状态

	// Bind event to respond to early stop blend-out (supports quick input response)
	// 绑定提前停止淡出事件（支持快速输入响应）
	//ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	//if (theAbilityComponent && EarlyStopBlendOutTags.IsValid())
	//{
	//	// Bind new early blend-out event
	//	// 绑定新的提前淡出事件
	//	EarlyStopBlendOutEventHandle = theAbilityComponent->AddGameplayEventTagContainerDelegate(EarlyStopBlendOutTags, FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UVMM_GameplayAbility_Locomotion::OnEarlyStopBlendOutEvent));
	//}

	// Output debug log with montage playback information

#if ENABLE_VISUAL_LOG
	UE_VLOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,%hs,响应并播放停步动画成功,  [运动状态] %s,  [播放蒙太奇] %s,[起步位置] %f, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "), 
		GFrameCounter,
		__FUNCTION__,
		*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		*GetNameSafe(thePlayMontage),
		theStartPosition,
		*ChooserFilterParams.RotationMode.ToString(),
		*ChooserFilterParams.Stance.ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.AngleDirection).ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.InputDirection).ToString()
	);
#endif
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("停步播放动画成功"));
	return true;
}


//void UVMM_GameplayAbility_AI_Locomotion_Stop::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
void UVMM_GameplayAbility_AI_Locomotion_Stop::OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{
	// 保持与其他实现一致的 blending 标志
	bIsBlendingOut = true;
	ON_SCOPE_EXIT
	{
		bIsBlendingOut = false;
	};

	// 获取核心对象
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		// 无角色则安全结束能力
		EndStateAbilityFailed();
		return;
	}

	UNeonCharacterMovementComponentBase* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		EndStateAbilityFailed();
		return;
	}

	UNeonMonster_AnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!theAnimInstance)
	{
		EndStateAbilityFailed();
		return;
	}

#if ENABLE_VISUAL_LOG
	UE_VLOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%d, %hs, 停步blendout"),
		GFrameCounter, __FUNCTION__);
#endif

	EndStateAbilitySuccessfully();

}
