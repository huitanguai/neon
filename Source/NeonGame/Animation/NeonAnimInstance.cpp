// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAnimInstance.h"

#include "AbilitySystemComponent.h"
#include "RootMotion/VMM_Library.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Character/LyraCharacter.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "Animation/AnimSequence.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Tools/NeonLogSetting.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "VisualLogger/VisualLogger.h"
#include "DrawDebugLibrary.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"

static TAutoConsoleVariable<bool> CVarVMM_EnableAOOriginSmoothing(TEXT("a.AnimInstance.AO.OriginSmoothing"), true, TEXT("Enable AO origin smoothing to avoid jitter (default: true)"));

static TAutoConsoleVariable<bool> CVarVMM_DebugLookAt(TEXT("a.AnimInstance.Debug.LookAt"), false, TEXT("Enable LookAt trace and AO calculation debug draw"));

static TAutoConsoleVariable<bool> CVarVMM_DebugAimOffset(TEXT("a.AnimInstance.Debug.AimOffset"), false, TEXT("Enable AO debug info display on screen"));



static TAutoConsoleVariable<bool> CVarVirtualMotionMatching_DrawMovementDataShapeDebug(TEXT("a.VMM.DrawMovementDataShapeDebug"), false, TEXT("Draw Movement Data Shape Debug"));
static TAutoConsoleVariable<int> CVarVirtualMotionMatching_DrawMovementHistoryShapeDebug(TEXT("a.VMM.DrawMovementHistoryShapeDebug"), 0,
TEXT("Turn on history visualization debugging 0 = Disabled, >1 = Enabled"));
static TAutoConsoleVariable<bool> CVarVirtualMotionMatching_DrawLocomotionStatesGraphDebug(TEXT("a.VMM.DrawLocomotionStatesGraphDebug"), false, TEXT("Draw Locomotion States Graph Debug"));
static TAutoConsoleVariable<bool> CVarVirtualMotionMatching_DrawLocomotionCurvesGraphsDebug(TEXT("a.VMM.DrawLocomotionCurvesGraphsDebug"), false, TEXT("Draw Locomotion Curves Graphs Debug"));
static TAutoConsoleVariable<int32> CVarVirtualMotionMatching_DrawJumpShapeDebug(TEXT("a.VMM.DrawJumpShapeDebug"), 0, TEXT("Draw Jump Shape Debug"));


UNeonAnimInstance::UNeonAnimInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, LookAtPoint(FVector::ZeroVector)
	, LookAtPointFixedByMuzzle(FVector::ZeroVector)
	, LookAtTargetRotateFixed(FQuat::Identity)
	, CharacterAddtiveRotation(FQuat::Identity)
	, DelayedLookAtPoint(FVector::ZeroVector)
	, bEnableLookAt(false)
	, bPreviousEnableLookAt(false)
	, GunHoldAlpha(0.f)
	, GunHoldAlphaTarget(0.f)
{
	// 构造函数体
}

void UNeonAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwnerPawn = Cast<ALyraCharacter>(TryGetPawnOwner());
	if (OwnerPawn == nullptr)
	{
		return;
	}
	if (CharacterOwner)
	{
		HitComponent = CharacterOwner->FindComponentByClass<UNeonHeroHitComponent>();
	}
#if WITH_EDITOR
	if (!GetWorld()->IsGameWorld() && !IsValid(OwnerPawn))
	{
		// Use default objects for editor preview.

		OwnerPawn = GetMutableDefault<ALyraCharacter>();
	}
#endif
}

void UNeonAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	bUseMontageStateMachine = CVarVMM_EnableRootMotion.GetValueOnAnyThread() || CVar_EnableMontageStateMachine.GetValueOnAnyThread();

	if (CVarVMM_EnableRootMotion.GetValueOnAnyThread())
	{
		RootMotionMode = ERootMotionMode::RootMotionFromMontagesOnly;
	}
	else if (CVar_EnableMontageStateMachine.GetValueOnAnyThread())
	{
		RootMotionMode = ERootMotionMode::IgnoreRootMotion;
	}

	if (!IsValid(OwnerPawn))
	{
		return;
	}

	GunHoldAlphaTick(DeltaSeconds);
	
	LookAtTrace(DeltaSeconds);

	if (!CharacterOwner || !HitComponent.IsValid())
	{
		return;
	}
	
	bIsRagdoll = HitComponent->GetIsRagdoll();
	FlailPlayRate = HitComponent->RagdollVelocity.Size() / 1000.f;
	if (FlailPlayRate > 1.f)
	{
		FlailPlayRate = 1.f;
	}

}

void UNeonAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaTime)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaTime);

	if (!IsValid(OwnerPawn))
	{
		return;
	}

	// News
	if (UCharacterMovementComponent* MovementComponent = OwnerPawn->GetCharacterMovement())
	{
		bHasMovementInput = !MovementComponent->GetLastInputVector().IsNearlyZero();
	}

	bIsAiming =  OwnerPawn->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);

	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		CacheBoneTransforms.FindOrAdd(Overlay_Future_Hand_L_Offset_CachedKey) = Data->Overlay_IK_Hand_L_Offset;
		CacheBoneTransforms.FindOrAdd(Overlay_Future_Gun_Offset_CachedKey) = Data->Overlay_IK_Gun_Offset;
	}
	else
	{
		//CacheBoneTransforms.Remove(Overlay_Future_Hand_L_Offset_CachedKey);
	}

	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		CacheBoneTransforms.FindOrAdd(Overlay_Previous_Hand_L_Offset_CachedKey) = Data->Overlay_IK_Hand_L_Offset;
		CacheBoneTransforms.FindOrAdd(Overlay_Previous_Gun_Offset_CachedKey) = Data->Overlay_IK_Gun_Offset;
	}
	else
	{
		//CacheBoneTransforms.Remove(Overlay_Previous_Hand_L_Offset_CachedKey);
	}

	if (GetPreviousLayerWeight() > 0.f)
	{
		if(CacheBoneTransforms.Contains(Overlay_Previous_Hand_L_Offset_CachedKey))
			CacheBoneTransforms.FindOrAdd(Overlay_Final_Hand_L_Offset_CachedKey) = CacheBoneTransforms[Overlay_Previous_Hand_L_Offset_CachedKey];
	}
	else if (CacheBoneTransforms.Contains(Overlay_Future_Hand_L_Offset_CachedKey))
	{
		CacheBoneTransforms.FindOrAdd(Overlay_Final_Hand_L_Offset_CachedKey) = CacheBoneTransforms[Overlay_Future_Hand_L_Offset_CachedKey];
	}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	// 收集绘制调试信息的相关数据
	CollectDrawDebugData();
#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
}

void UNeonAnimInstance::NativePostEvaluateAnimation()
{
	Super::NativePostEvaluateAnimation();

	// Check the owner is valid
	if (!CharacterOwner || !CharacterMovementComp)
	{
		return;
	}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	// 调试绘制函数
	MainDebugDrawsFunctions();

	// 控制 Visual Logger 渲染模式
	MainControlVisualLoggerRenderMode();
#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
}

bool UNeonAnimInstance::UseMovingUpperLayer()
{
	if (MovementStateIsProne())
	{
		return true;
	}
	return Super::UseMovingUpperLayer();
}

#pragma region [NeonAnimState]
FVector UNeonAnimInstance::GetWeaponGrabLocation(bool& IsFound) const
{
	IsFound = false;
	if (UNeonShootWeaponDataAsset* WeaponData = GetActiveWeaponData())
	{
		USkeletalMeshComponent* WeaponMesh =
			UNeonBlueprintFunctionLibrary::GetCurrentMainHandActiveEquipmentSkeletalMesh(OwnerPawn);
		if (WeaponMesh->DoesSocketExist(WeaponData->LeftHandGrabSocketName))
		{
			IsFound = true;
			const FVector WeaponLocation = WeaponMesh->GetSocketLocation(WeaponData->LeftHandGrabSocketName);
			return WeaponLocation;
		}
	}
	return FVector::ZeroVector;
}
EAngleDirection UNeonAnimInstance::GetInputDirection() const
{
	check(OwnerPawn);

	// Define the default foot direction type
	EAngleDirection theFootDirection = EAngleDirection::MAX;

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	OwnerPawn->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = OwnerPawn->GetActorRotation();

	// Get the input rotation
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (OwnerPawn->IsPivotalRotationMode4GameplayTag())
	{
		//// Choose movement direction
		//switch (MovementDirection)
		//{
		//case EAngleDirection::ForwardLeft:
		//	return FRotator(0.f, -45.f, 0.f);

		//case EAngleDirection::ForwardRight:
		//	return FRotator(0.f, 45.f, 0.f);

		//case EAngleDirection::BackwardLeft:
		//	return FRotator(0.f, 45.f, 0.f);

		//case EAngleDirection::BackwardRight:
		//	return FRotator(0.f, -45.f, 0.f);
		//}
	}

	// Calculate the local view rotation
	FRotator theLocalViewRotation = theEyeRot - theAvatarRotation;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	// Calculate the start direction type
	theFootDirection = UVMM_Library::GetAngleDirectionType(theDesiredInputRotation.Yaw);

	// Output the rotation value
// 	if (OutRotation != nullptr)
// 	{
// 		*OutRotation = theDesiredInputRotation;
// 	}

	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("theFootDirection:%s"), *UVMM_Library::GetAngleDirectionString (theFootDirection));
	
	// Return the result
	return theFootDirection;
}

bool UNeonAnimInstance::IsRightFoot() const
{
	return false;
}

bool UNeonAnimInstance::IsAiming() const
{
	return bIsAiming; 
}

bool UNeonAnimInstance::IsWalking() const
{
	/*return GetGaitAxisRange().X == 0;*/
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}

	return GetCurrentGait() == GlobalSettings->GetLocomotionGaitModeWalk();
}

bool UNeonAnimInstance::IsRunning() const
{
	/*return GetGaitAxisRange().X == 1;*/
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}

	return GetCurrentGait() == GlobalSettings->GetLocomotionGaitModeRun();
}

bool UNeonAnimInstance::IsSprinting() const
{
	/*return GetGaitAxisRange().X == 2;*/
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}

	return GetCurrentGait() == GlobalSettings->GetLocomotionGaitModeSprint();
}

bool UNeonAnimInstance::MovementStateIsProne() const
{
	if (CharacterOwner == nullptr)
	{
		return false;
	}

	return CharacterOwner->GetNeonCharacterState().bProne;
}

bool UNeonAnimInstance::MovementStateIsDive() const
{
	if (CharacterOwner == nullptr)
	{
		return false;
	}

	return CharacterOwner->GetNeonCharacterState().bDive;
}

bool UNeonAnimInstance::GetAllowEnableFootIK() const
{
	bool bAllowFootIK = false;
	bAllowFootIK = !MovementStateIsProne() && !MovementStateIsDive();
	if (CVarVMM_EnableDebugDraw.GetValueOnAnyThread())
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("Hero FootIK Opening status Is %s , MovementState: Prone Is %s, Dive Is %s")
			,bAllowFootIK ? TEXT("True") : TEXT("False")
			,MovementStateIsProne() ? TEXT("True") : TEXT("False")
			,MovementStateIsDive() ? TEXT("True") : TEXT("False"));
		
	}
	
	return bAllowFootIK ;
}

#pragma endregion [NeonAnimState]

#pragma region [GunBallisticLogic]

FRotator UNeonAnimInstance::GetGunBallisticRotation() const
{
	return GunBallisticRotation;
}

FVector UNeonAnimInstance::GetGunBallisticTranslation() const
{
	return GunBallisticTranslation;
}

void UNeonAnimInstance::SetGunBallisticRotation(const FRotator& InRotator)
{
	GunBallisticRotation = InRotator;
}

void UNeonAnimInstance::SetGunBallisticTranslation(const FVector& InVector)
{
	GunBallisticTranslation = InVector;
}

void UNeonAnimInstance::SetGunBreathRotation(const FRotator& InRotator)
{
	GunBreathRotation = InRotator;
}

void UNeonAnimInstance::SetGunBreathTranslation(const FVector& InVector)
{
	GunBreathTranslation = InVector;
}

FRotator UNeonAnimInstance::GetGunSwayRollRotation() const
{
	return GunSwayRollRotation;
}

void UNeonAnimInstance::SetGunSwayRollRotation(const FRotator& InRotator)
{
	GunSwayRollRotation = InRotator;
}

FRotator UNeonAnimInstance::GetGunBreathRotation() const
{
	return GunBreathRotation;
}

FVector UNeonAnimInstance::GetGunBreathTranslation() const
{
	return GunBreathTranslation;
}

float UNeonAnimInstance::GetLookAtClamp() const
{
	if (UNeonShootWeaponDataAsset* ShootWeaponData = GetActiveWeaponData())
	{
		return ShootWeaponData -> LookAtClamp;
	}
	return 2.0f;
}

FVector UNeonAnimInstance::GetLookAtPivotOffset() const
{
	UNeonShootWeaponDataAsset* DataAsset = GetActiveWeaponData();
	if (!IsValid(DataAsset))
	{
		return FVector::ZeroVector;
	}
	return DataAsset -> LookAtPivotOffset;
}

#pragma endregion [GunBallisticLogic]





void UNeonAnimInstance::SetLocomotionData(const UVMM_LocomotionData* InData)
{
	Super::SetLocomotionData(InData);
}

void UNeonAnimInstance::OnWeaponChanged(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance)
{
	Super::OnWeaponChanged(OldWeaponInstance, NewWeaponInstance);
	
if (NewWeaponInstance)
{
    if (auto* WeaponData = Cast<UNeonWeaponDataAsset>(NewWeaponInstance->GetWeaponData()))
    {
        FMemMark Mark(FMemStack::Get());

        // --- 优化 1: 提取循环外的准备工作 ---
        if (OverlayPoses.Num() == 0) return;

        // // 假设所有动画共享同一个骨架（通常如此），先拿第一个有效的骨架进行初始化
        // USkeleton* Skeleton = nullptr;
        // for (auto& It : OverlayPoses)
        // {
	       //  if (It.Key)
	       //  {
		      //   Skeleton = It.Key->GetSkeleton();
	       //  	break;
	       //  }
        // }
        // if (!Skeleton) return;
        //
        // const FReferenceSkeleton& RefSkel = Skeleton->GetReferenceSkeleton();
        //
        // // 缓存骨骼索引，避免在循环内重复查找字符串
        // int32 SI_Hand_L = RefSkel.FindBoneIndex(Overlay_Hand_L_BoneName);
        // int32 SI_Hand_R = RefSkel.FindBoneIndex(Overlay_Hand_R_BoneName);
        // int32 SI_Hand_Gun = RefSkel.FindBoneIndex(Overlay_Hand_Gun_BoneName);
        // int32 SI_Spine = RefSkel.FindBoneIndex(Overlay_Spine_BoneName);
        //
        // TArray<FBoneIndexType> RequiredBones;
        // RequiredBones.Reserve(RefSkel.GetNum());
        // for (int32 i = 0; i < RefSkel.GetNum(); ++i)
        // {
	       //  RequiredBones.Add(i);
        // }

        // 只创建一次 BoneContainer
        //FBoneContainer TempBoneContainer(RequiredBones, FCurveEvaluationOption(false), *Skeleton);

        // --- 循环开始 ---
        for (auto& OverlayPose : OverlayPoses)
        {
            UAnimSequence* BaseAnimKey = OverlayPose.Key;
            UAnimSequence* OverlayAnim = OverlayPose.Value.OverlayPose;

            if (!BaseAnimKey || !OverlayAnim) continue;


        	UAnimSequence* AnimSeq = OverlayPose.Value.OverlayPose;
        	USkeleton* Skeleton = AnimSeq->GetSkeleton();//WeaponData->PreviewSkeletalMesh->GetSkeleton();
        	const FReferenceSkeleton& RefSkel =
				Skeleton->GetReferenceSkeleton();

        	TArray<FBoneIndexType> RequiredBones;
        	RequiredBones.Reserve(RefSkel.GetNum());

        	for (int32 i = 0; i < RefSkel.GetNum(); ++i)
        	{
        		RequiredBones.Add(i);
        	}

        	FBoneContainer TempBoneContainer(
				RequiredBones,
				FCurveEvaluationOption(false),
				*Skeleton
			);
        	int32 SI_Hand_R = RefSkel.FindBoneIndex(Overlay_Hand_R_BoneName);
            FAnimExtractContext ExtractContext(0.f, false);
            FTransform AimRightHandTransform = FTransform::Identity;

            // 1. 提取 BaseAnimKey 第一帧位置
            {
                FCompactPose BasePose;
                BasePose.SetBoneContainer(&TempBoneContainer);
                FBlendedCurve Curve;
                UE::Anim::FStackAttributeContainer Attributes;
                FAnimationPoseData PoseData(BasePose, Curve, Attributes);
                
                BaseAnimKey->GetAnimationPose(PoseData, ExtractContext);

                FCSPose<FCompactPose> CSPose;
                CSPose.InitPose(BasePose);

                FCompactPoseBoneIndex CI_Hand_R = TempBoneContainer.GetCompactPoseIndexFromSkeletonIndex(SI_Hand_R);
                if (CI_Hand_R.IsValid())
                {
                    AimRightHandTransform = CSPose.GetComponentSpaceTransform(CI_Hand_R);
                }
            }

            // 2. 提取 OverlayAnim 第一帧位置
            {
                FCompactPose OPose;
                OPose.SetBoneContainer(&TempBoneContainer);
                FBlendedCurve Curve;
                UE::Anim::FStackAttributeContainer Attributes;
                FAnimationPoseData PoseData(OPose, Curve, Attributes);

                OverlayAnim->GetAnimationPose(PoseData, ExtractContext);

                FCSPose<FCompactPose> CSPose;
                CSPose.InitPose(OPose);

                // 定义安全提取变换的辅助 Lambda
                auto GetSafeTransform = [&](int32 SkeletonIndex) -> FTransform {
                    FCompactPoseBoneIndex CI = TempBoneContainer.GetCompactPoseIndexFromSkeletonIndex(SkeletonIndex);
                    return CI.IsValid() ? CSPose.GetComponentSpaceTransform(CI) : FTransform::Identity;
                };
            	int32 BI_Hand_L = RefSkel.FindBoneIndex(Overlay_Hand_L_BoneName);
            	int32 BI_Hand_Gun = RefSkel.FindBoneIndex(Overlay_Hand_Gun_BoneName);
            	int32 BI_Hand_R = RefSkel.FindBoneIndex(Overlay_Hand_R_BoneName);
            	int32 BI_Spine = RefSkel.FindBoneIndex(Overlay_Spine_BoneName);

            	FTransform T_Hand_L = GetSafeTransform(BI_Hand_L);
            	FTransform T_Hand_R = GetSafeTransform(BI_Hand_R);
            	FTransform T_Hand_Gun = GetSafeTransform(BI_Hand_Gun);
            	FTransform T_Spine =  GetSafeTransform(BI_Spine);

            	OverlayPose.Value.ItemRZ = T_Hand_Gun.GetLocation().Z;

                // 计算右手在两个动画之间的差值（用于姿态对齐）
                OverlayPose.Value.IK_Hand_ROverlay2BaseOffset = T_Hand_R.GetRelativeTransform(AimRightHandTransform);

            	OverlayPose.Value.IK_Hand_ROverlay2BaseOffset.SetLocation(T_Hand_R.GetLocation()-AimRightHandTransform.GetLocation());
            	// if (USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
            	// {
            	// 	// 获取 spine_03 的组件空间变换
             //
            	// 	// 3. 计算基准旋转 (Yaw - 90)
            	// 	FRotator SpineRotation = T_Spine.GetRotation().Rotator();
            	// 	FQuat BaseQuat = FRotator(0.f, 90.f-SpineRotation.Yaw, 0.f).Quaternion();
	            //
            	// 	// 4. 统一转换整个 Transform
            	// 	// 我们创建一个只包含基准旋转的 Transform
            	// 	FTransform BaseTransform = FTransform::Identity;
	            //
            	// 	BaseTransform.SetRotation(BaseQuat);
            	// 	// 核心计算：BaseTransform * RawTransform
            	// 	// FTransform 的乘法会自动完成以下逻辑：
            	// 	// NewRotation = BaseQuat * RawRotation
            	// 	// NewTranslation = BaseQuat * RawTranslation
            	// 	OverlayPose.Value.IK_Hand_ROverlay2BaseOffset = OverlayPose.Value.IK_Hand_ROverlay2BaseOffset*BaseTransform;
            	// }


            	
            	//OverlayPose.Value.IK_Hand_ROverlay2BaseOffset.SetRotation(T_Hand_R.GetLocation()-AimRightHandTransform.GetLocation());
                // 3. 处理左手抓握位置 (Socket 优先级最高)
                bool bHasHandLGrabSocket = false;
                if (!WeaponData->LeftHandGrabSocketName.IsNone())
                {
                    if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(NewWeaponInstance->GetShowActor()))
                    {
                        if (USkeletalMeshComponent* WeaponMesh = ShowActor->GetShowSkeletalMesh())
                        {
                            if (WeaponMesh->DoesSocketExist(WeaponData->LeftHandGrabSocketName))
                            {
                                OverlayPose.Value.Overlay_IK_Hand_L_Offset = WeaponMesh->GetSocketTransform(
                                    WeaponData->LeftHandGrabSocketName, RTS_ParentBoneSpace);
                                bHasHandLGrabSocket = true;
                            }
                        }
                    }
                }

                // 如果没有 Socket，则使用动画中的相对位姿
                if (!bHasHandLGrabSocket)
                {
                    OverlayPose.Value.Overlay_IK_Hand_L_Offset = T_Hand_L.GetRelativeTransform(T_Hand_Gun);
                }

                // 计算武器骨骼相对于右手的偏移 (用于 Gun Offset)
                OverlayPose.Value.Overlay_IK_Gun_Offset = T_Hand_Gun.GetRelativeTransform(T_Hand_R);
            }
        }
    }
}
}

const FTransform UNeonAnimInstance::GetFuture_Overlay_IK_Hand_L_Offset() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return Data->Overlay_IK_Hand_L_Offset;
	}
	return FTransform();
}

const FTransform UNeonAnimInstance::GetPrevious_Overlay_IK_Hand_L_Offset() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return Data->Overlay_IK_Hand_L_Offset;
	}
	return FTransform();
}

FVector UNeonAnimInstance::GetPreviousRightHandIKoOffsetTranslation() const
{
	FVector ReturnValue = FVector::ZeroVector;
	
	// 1. 获取原始的偏移数据
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		ReturnValue = Data->IK_Hand_ROverlay2BaseOffset.GetLocation();
	}

	// // 2. 如果向量有效，则进行绕 Z 轴的旋转转换
	// if (!ReturnValue.IsNearlyZero() && LookAtAlpha != 0 && LookAtAlpha != 1)
	// {
	// 	if (USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
	// 	{
	// 		// 获取 spine_03 在组件空间（Component Space）的变换
	// 		FTransform SpineTransform = Mesh->GetSocketTransform(TEXT("spine_05"), RTS_Component);
 //            
	// 		// 提取旋转并只保留 Yaw（绕 Z 轴旋转）
	// 		FRotator SpineRotation = SpineTransform.GetRotation().Rotator();
 //            
	// 		// 创建一个新的旋转器：Pitch = 0, Roll = 0, 只保留 Yaw
	// 		FRotator YawOnlyRotation = FRotator(0.f, SpineRotation.Yaw-90, 0.f);
 //            
	// 		// 使用这个只包含 Z 轴旋转的旋转器来旋转向量
	// 		// RotateVector 保证了旋转后向量的长度（Size）绝对不变
	// 		ReturnValue = YawOnlyRotation.RotateVector(ReturnValue);
	// 	}
	// }
	
	return ReturnValue;
}

FRotator UNeonAnimInstance::GetPreviousRightHandIKoOffsetRotator() const
{
	// 1. 获取原始的旋转偏移数据
	FRotator RawOffset = FRotator::ZeroRotator;
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		RawOffset = Data->IK_Hand_ROverlay2BaseOffset.Rotator();
	}

	// // 2. 如果旋转偏移不是零，则将其转换到基于 spine_03 的坐标系中
	// if (!RawOffset.IsNearlyZero() && LookAtAlpha != 0 && LookAtAlpha != 1)
	// {
	// 	if (USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
	// 	{
	// 		// 获取 spine_03 在组件空间的变换
	// 		FTransform SpineTransform = Mesh->GetSocketTransform(TEXT("spine_05"), RTS_Component);
 //            
	// 		// 提取旋转并只保留 Yaw - 90 (与 Translation 逻辑完全一致)
	// 		FRotator SpineRotation = SpineTransform.GetRotation().Rotator();
	// 		FRotator BaseRotation = FRotator(0.f, SpineRotation.Yaw - 90.f, 0.f);
	//
	// 		// 3. 将原始偏移旋转叠加在基准旋转之上
	// 		// 使用四元数相乘是叠加旋转最安全、最准确的方法
	// 		// 顺序：BaseRotation * RawOffset 表示在 Base 的坐标系基础上应用 Raw 的旋转
	// 		FQuat CombinedQuat =  BaseRotation.Quaternion()*RawOffset.Quaternion();
	//
	// 		return CombinedQuat.Rotator();
	// 	}
	// }

	return RawOffset;
}

FVector UNeonAnimInstance::GetFutureRightHandIKoOffsetTranslation() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return Data->IK_Hand_ROverlay2BaseOffset.GetLocation();
	}
	return FVector::ZeroVector;
}

FRotator UNeonAnimInstance::GetFutureRightHandIKoOffsetRotator() const
{
	
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return Data->IK_Hand_ROverlay2BaseOffset.Rotator();
	}
	return FRotator::ZeroRotator;
}

float UNeonAnimInstance::GetPreviousOverlayLookAtWeight() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return Data->OverlayLookAtWeight * OverlayLookAtAlpha;
	}
	return 0.f;
}

float UNeonAnimInstance::GetFutureOverlayLookAtWeight() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return Data->OverlayLookAtWeight * OverlayLookAtAlpha;
	}
	return 0.f;
}


#pragma region [Lookat&AO]

FVector UNeonAnimInstance::CorrectLookAtPoint(const FVector& InLookAtPoint, const FVector& CameraLocation,
	const FVector& CameraDirection, float TraceDistance)
{
	FVector CorrectedPoint = InLookAtPoint;

	if (!CharacterOwner)
	{
		return CorrectedPoint;
	}

	// Get character transform
	const FVector CharacterLocation = CharacterOwner->GetActorLocation();
	const FVector CharacterForward = CharacterOwner->GetActorForwardVector();

	// === Check 1: Prevent LookAt behind character (horizontal plane) ===
	FVector CharacterToLookAt = CorrectedPoint - CharacterLocation;
	FVector CharacterToLookAtHorizontal = CharacterToLookAt;
	CharacterToLookAtHorizontal.Z = 0;
	const float HorizontalDot = FVector::DotProduct(CharacterToLookAtHorizontal.GetSafeNormal(), CharacterForward);

	// Gradual correction when approaching behind threshold
	// -0.17 (100°) = full correction, 0.0 (90°) = no correction
	constexpr float BehindThreshold = -0.17f;
	constexpr float SafeThreshold = 0.0f;

	if (HorizontalDot < SafeThreshold)
	{
		// Calculate correction weight (0.0 at 90°, 1.0 at 100°+)
		float CorrectionWeight = FMath::Clamp((SafeThreshold - HorizontalDot) / (SafeThreshold - BehindThreshold), 0.f, 1.f);

		if (CorrectionWeight > 0.0f)
		{
			// Blend between original point and safe fallback point
			FVector SafePoint = CameraLocation + (CameraDirection * TraceDistance);
			CorrectedPoint = FMath::Lerp(CorrectedPoint, SafePoint, CorrectionWeight);
		}
	}

	// === Check 2: Prevent weapon clipping (too close to weapon sockets) ===
	if (USkeletalMeshComponent* CharacterMesh = CharacterOwner->GetMesh())
	{
		// Get hand socket location as reference point
		FVector ItemRLocation = CharacterMesh->GetSocketLocation(TEXT("ItemR"));

		// Get weapon AO socket location (WeaponAOSocketName -> WeaponMuzzleSocketName -> ItemR + 50cm)
		FVector MuzzleLocation = GetAOSocketLocation();

		// If AO socket returns zero, use hand + forward offset as fallback
		if (MuzzleLocation.IsZero())
		{
			MuzzleLocation = ItemRLocation + CharacterForward * 50.f;
		}

		// Calculate weapon length and direction
		const float WeaponLength = FVector::Dist(ItemRLocation, MuzzleLocation);
		const FVector MuzzleToLookAt = CorrectedPoint - MuzzleLocation;
		const float DistFromMuzzle = MuzzleToLookAt.Size();
		const FVector MuzzleDirection = MuzzleToLookAt.GetSafeNormal();

		// Calculate pitch angle (negative = looking down)
		const float PitchAngle = FMath::RadiansToDegrees(FMath::Asin(-MuzzleDirection.Z));

		// Dynamic safety distance based on pitch angle
		float SafetyMultiplier = 1.0f;
		if (PitchAngle < -30.f)
		{
			// Looking down > 30 degrees: need more safety distance
			SafetyMultiplier = FMath::Lerp(1.0f, 2.5f, FMath::Clamp((FMath::Abs(PitchAngle) - 30.f) / 60.f, 0.f, 1.f));
		}

		const float MinSafeDistance = WeaponLength * SafetyMultiplier + 50.f; // +50cm buffer

		// Too close to weapon: push it away
		if (DistFromMuzzle < MinSafeDistance)
		{
			CorrectedPoint = MuzzleLocation + MuzzleDirection * MinSafeDistance;
		}
	}

	return CorrectedPoint;
}

FRotator UNeonAnimInstance::CalculateEyeRotation(const FRotator& CameraRotation,float DeltaSeconds)
{
	auto WeaponDataAsset = GetActiveWeaponData();
	auto VMMLocomotionData = GetLocomotionData();

	FRotator EyeRotation = FRotator::ZeroRotator;

	// Calculate AO based on LookAt target (primary method)
	if (bEnableLookAt && !LookAtPoint.IsZero())
	{
		// Use weapon AO socket if aiming, otherwise use eye location
		FVector TargetOrigin = bIsAiming ? GetAOSocketLocation() : GetEyeLocation();

		// Smooth origin position to avoid jitter from socket animation
		if (CVarVMM_EnableAOOriginSmoothing.GetValueOnAnyThread())
		{
			if (StableAOOrigin.IsZero() || StableAOOrigin.ContainsNaN())
			{
				StableAOOrigin = TargetOrigin;
			}
			else
			{
				constexpr float OriginInterpSpeed = 20.f;
				StableAOOrigin = FMath::VInterpTo(StableAOOrigin, TargetOrigin, DeltaSeconds, OriginInterpSpeed);
			}
		}
		else
		{
			StableAOOrigin = TargetOrigin;
		}

		// Calculate AO angle using smoothed origin
		FVector TargetDirection = (DelayedLookAtPoint - StableAOOrigin).GetSafeNormal();
		FRotator TargetRotation = TargetDirection.Rotation();
		EyeRotation = (TargetRotation - GetRootRotation());

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CVarVMM_DebugLookAt.GetValueOnAnyThread())
		{
			DrawDebugSphere(GetWorld(), StableAOOrigin, 2.f, 8, FColor::Red, false, -1.0f, 0, 0.8f);
			DrawDebugLine(GetWorld(), StableAOOrigin, DelayedLookAtPoint, FColor::Orange, false, -1.0f, 0, 1.5f);
		}
#endif
	}
	else
	{
		// Fallback: use camera-aligned rotation
		EyeRotation = (CameraRotation - GetRootRotation());
	}

	EyeRotation.Normalize();

	// Apply weapon-specific pitch limits (ADS only)
	if (WeaponDataAsset && bIsAiming)
	{
		EyeRotation.Pitch = FMath::Clamp(EyeRotation.Pitch, WeaponDataAsset->MinPitchAngle, WeaponDataAsset->MaxPitchAngle);
	}

	// Apply head rotation range limits (all states)
	if (VMMLocomotionData && VMMLocomotionData->bEnableHeadRotationLimit)
	{
		EyeRotation.Yaw = FMath::Clamp(EyeRotation.Yaw, VMMLocomotionData->MinYawAngle, VMMLocomotionData->MaxYawAngle);
		EyeRotation.Pitch = FMath::Clamp(EyeRotation.Pitch, VMMLocomotionData->MinHeadPitchAngle, VMMLocomotionData->MaxHeadPitchAngle);
	}

	// Apply weapon-specific AO targeting offset for screen center alignment
	if (WeaponDataAsset)
	{
		EyeRotation.Yaw += WeaponDataAsset->AOTargetingOffset.X;
		EyeRotation.Pitch += WeaponDataAsset->AOTargetingOffset.Y;
	}

	// Apply curve mapping (ADS only)
	if (WeaponDataAsset && WeaponDataAsset->bEnableAimOffsetMapping &&
		WeaponDataAsset->PitchToYawCurve && WeaponDataAsset->PitchToPitchCurve && bIsAiming)
	{
		EyeRotation.Yaw = WeaponDataAsset->PitchToYawCurve->GetFloatValue(EyeRotation.Pitch);
		EyeRotation.Pitch = WeaponDataAsset->PitchToPitchCurve->GetFloatValue(EyeRotation.Pitch);
	}

	// Zero out if no AO blend space available
	const UBlendSpace* CurrentAimOffset = GetAimOffset();
	if (!CurrentAimOffset)
	{
		EyeRotation.Yaw = 0.f;
		EyeRotation.Pitch = 0.f;
	}

	return EyeRotation;
}

void UNeonAnimInstance::LookAtTrace(float InDeltaSeconds)
{
	// LookAt is a client-side visual feature (camera trace, AO calculation)
	if (!CharacterOwner || !CharacterOwner->IsLocallyControlled())
	{
		return;
	}
	if (!OwnerPawn) return;

	USkeletalMeshComponent* WeaponMesh = OwnerPawn->GetActiveWeaponShowSkeletalMesh();
	if (!WeaponMesh) return;
	APlayerController* PC = CharacterOwner->GetController<APlayerController>();
	UNeonShootWeaponDataAsset* WeaponData = GetActiveWeaponData();

	// Enable LookAt when: has skill AO OR has weapon LookAt config, AND in aiming state
	/*
	 *LookAt在飞扑过程中也开启 && !CharacterOwner->GetNeonCharacterState().HasState(ENeonCharacterState::Dive
	 *NEON_UE_LOG(CharacterOwner, LogNeonVMM,Warning,TEXT("The Character State Is Dive?: %d"),CharacterOwner->GetNeonCharacterState().HasState(ENeonCharacterState::Dive));
	*/
	bEnableLookAt = (PC &&
		(CachedActiveSkillAimOffset || (WeaponData && WeaponData->bEnableLookAt)) &&
		CharacterOwner->IsTargetedRotationMode4GameplayTag());
	
	if (bEnableLookAt)
	{
		// Get LookAt parameters (prefer weapon DA, fallback to defaults)
		const float LookAtTraceDistance = (WeaponData && WeaponData->bEnableLookAt) ? WeaponData->LookAtTraceDistance : 3500.f;
		const float LookAtMinDistance = (WeaponData && WeaponData->bEnableLookAt) ? WeaponData->LookAtMinDistance : 1500.f;
		const float LookAtInterpSpeed = (WeaponData && WeaponData->bEnableLookAt) ? WeaponData->LookAtInterpSpeed : 15.f;

		auto CameraManager = UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromController(PC);
		const FVector CameraLocation = CameraManager->GetCameraLocation();
		const FVector CameraDirection = CameraManager->GetCameraRotation().Vector();

		// Perform line trace
		FHitResult HitResult;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ false);
		QueryParams.AddIgnoredActor(CharacterOwner);
		const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
			QueryParams, false);
		const bool bHit = GetWorld()->LineTraceSingleByChannel(
			HitResult,
			CameraLocation,
			CameraLocation + CameraDirection * LookAtTraceDistance,
			TraceChannel,
			QueryParams
		);

		// Calculate and interpolate target distance
		const float TargetDistance = bHit ? FMath::Max(FVector::Dist(HitResult.ImpactPoint, CameraLocation), LookAtMinDistance) : LookAtTraceDistance;
		//CurrentDistance = FMath::FInterpTo(CurrentDistance, TargetDistance, InDeltaSeconds, LookAtInterpSpeed);
		//LookAtPoint = CameraLocation + CameraDirection * CurrentDistance;

		USkeletalMeshComponent* CharacterMesh = CharacterOwner->GetMesh();

		if (!CharacterMesh)
		{
			return;
		}
		OverlayLookAtPoint = CameraLocation + CameraDirection.GetSafeNormal2D() * LookAtTraceDistance;
		OverlayLookAtPoint.Z = CharacterMesh->GetComponentLocation().Z;
		if(GetOverlayPoseData())
		{
			OverlayLookAtPoint.Z+=GetOverlayPoseData()->ItemRZ;
		}

		if (1 - GunHoldAlpha < KINDA_SMALL_NUMBER)
		{
			// Calculate and interpolate target distance
			//const float TargetDistance = bHit ? FMath::Max(FVector::Dist(HitResult.ImpactPoint, CameraLocation), LookAtMinDistance) : LookAtTraceDistance;
			CurrentDistance = FMath::FInterpTo(CurrentDistance, TargetDistance, InDeltaSeconds, LookAtInterpSpeed);
			LookAtPoint = CameraLocation + CameraDirection * CurrentDistance;
			
			// CurrentLookAtRot = FMath::RInterpTo(CurrentLookAtRot, TargetRotation_CS, InDeltaSeconds, LookAtInterpSpeed);
			//
			// FVector V2_CS = CurrentLookAtRot.Vector();
			//
			// // 4. 在本地空间计算射线交点距离 n
			// FVector W_CS = P1_CS - P2_CS;
			// float b = FVector::DotProduct(V1_CS, V2_CS);
			// float d = FVector::DotProduct(V1_CS, W_CS);
			// float e = FVector::DotProduct(V2_CS, W_CS);
			//
			// float Denominator = 1.0f - b * b;
			//
			// float n = 0.0f;
			// if (Denominator > KINDA_SMALL_NUMBER)
			// {
			// 	n = (b * e - d) / Denominator;
			// }
			// else
			// {
			// 	n = TargetDistance; 
			// }
			//
			// n = FMath::Clamp(n, LookAtMinDistance, LookAtTraceDistance);
			//
			// // 5. 在本地空间得到最终点，然后转回世界空间
			// // 我们选择让点落在相机射线上 (P1_CS + V1_CS * n)
			// FVector LookAtPoint_CS = P1_CS + V1_CS * n;
			// LookAtPoint = ComponentTransform.TransformPosition(LookAtPoint_CS);
		}
		else
		{
			// Alpha 不足时，直接使用当前的本地目标
			LookAtPoint = CameraLocation + CameraDirection * TargetDistance;
			CurrentDistance = TargetDistance;
		}
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CVarVMM_DebugLookAt.GetValueOnAnyThread())
		{
			DrawDebugSphere(GetWorld(), CameraLocation, 0.1f, 8, FColor::Cyan, false, -1.0f, 0, 0.3f);
			DrawDebugSphere(GetWorld(), LookAtPoint, 5.f, 12, FColor::Yellow, false, -1.0f, 0, 1.0f);
			DrawDebugLine(GetWorld(), CameraLocation, LookAtPoint, FColor::Green, false, -1.0f, 0, 0.1f);
			if (bHit)
			{
				DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 3.f, 8, FColor::Red, false, -1.0f, 0, 0.5f);
			}
		}
#endif
	}

	// Delayed LookAt interpolation - adds lag to LookAt point for smoother AO response
	if (bEnableLookAt && WeaponData && WeaponData->bEnableDelayedLookAt)
	{
		
		if (WeaponStateComponent)
		{
			WeaponStateComponent->SetLookAtLocation(LookAtPoint);
		}
		
		const bool bJustEnabled = (bEnableLookAt && !bPreviousEnableLookAt);
		bool bAngleExceeded = false;

		// Calculate angle between current and delayed directions (only if delayed point is valid)
		if (!DelayedLookAtPoint.IsZero() && !DelayedLookAtPoint.ContainsNaN())
		{
			auto CameraManager = UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromController(PC);
			const FVector CameraLocation = CameraManager->GetCameraLocation();
			const FVector DirToCurrentPoint = (LookAtPoint - CameraLocation).GetSafeNormal();
			const FVector DirToDelayedPoint = (DelayedLookAtPoint - CameraLocation).GetSafeNormal();

			// Calculate angle using dot product and reset if exceeds threshold (90 degrees)
			const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(DirToCurrentPoint, DirToDelayedPoint), -1.0f, 1.0f)));
			constexpr float AngleResetThreshold = 90.0f;
			bAngleExceeded = (AngleDegrees > AngleResetThreshold);
		}

		// Reset delayed point when: first time OR just enabled OR angle difference too large
		if (DelayedLookAtPoint.IsZero() || DelayedLookAtPoint.ContainsNaN() || bJustEnabled || bAngleExceeded)
		{
			DelayedLookAtPoint = LookAtPoint;
		}

		DelayedLookAtPoint = FMath::VInterpTo(DelayedLookAtPoint, LookAtPoint, InDeltaSeconds, WeaponData->DelayedLookAtInterpSpeed);

		//计算LookAtPointFixedByMuzzle
		{
			const FVector DirToCurrentPoint = (LookAtPoint - StableAOOrigin).GetSafeNormal();
			LookAtPointFixedByMuzzle = LookAtPoint;

			if (!WeaponData->FireSocketName.IsNone() && WeaponMesh->DoesSocketExist(WeaponData->FireSocketName))
			{
				FVector MuzzleWorldLoc = WeaponMesh->GetSocketLocation(WeaponData->FireSocketName);
			
				FVector LocalMuzzleOffset = WeaponMesh->GetComponentTransform().InverseTransformPosition(MuzzleWorldLoc);
				FRotator LookAtRotator = FRotationMatrix::MakeFromYZ(DirToCurrentPoint,FVector::UpVector).Rotator();
				FVector RotatedMuzzleOffset = LookAtRotator.RotateVector(LocalMuzzleOffset);

				//减去旋转后的偏移
				LookAtPointFixedByMuzzle = LookAtPoint - RotatedMuzzleOffset;
			}
		}
		
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CVarVMM_DebugLookAt.GetValueOnAnyThread())
		{
			DrawDebugSphere(GetWorld(), DelayedLookAtPoint, 6.f, 12, FColor::Purple, false, -1.0f, 0, 1.0f);
			DrawDebugLine(GetWorld(), LookAtPoint, DelayedLookAtPoint, FColor::Green, false, -1.0f, 0, 0.5f);
			DrawDebugSphere(GetWorld(), LookAtPointFixedByMuzzle, 5.f, 12, FColor::Blue, false, -1.0f, 0, 1.0f);

		}
#endif
	}
	else
	{
		DelayedLookAtPoint = LookAtPoint;
	}
	bPreviousEnableLookAt = bEnableLookAt;

	

	if (!IsHoldingGrenade())
	{
		GunHoldAlpha = OwnerPawn->GunHoldAlpha;
	}
	else
	{
		GunHoldAlpha = 0;
	}
	//OverlayLookAtAlpha
	if (OwnerPawn->GunHoldAlpha == 1)
	{
		OverlayLookAtAlpha = FMath::FInterpTo(OverlayLookAtAlpha, 1, InDeltaSeconds, 20.0f);
	}else
	{
		OverlayLookAtAlpha = FMath::FInterpTo(OverlayLookAtAlpha, 0, InDeltaSeconds, 20.0f);
	}
	UE_VLOG_UELOG(this, LogVirtualMotionMatching, Verbose, TEXT("%llu, %hs, (Verify) GunHoldAlpha: %f"), GFrameCounter, __FUNCTION__, GunHoldAlpha);


	//需要在进入aim和退出aim的时候用自己的overlayweight
	if (!PreviousLocomotionData || !FutureLocomotionData)
	{
		return;
	}
	bool bIsToAimLayer = false;
	bool bIsPreviousIsAimLayer = PreviousLocomotionData->GetName().EndsWith(TEXT("_Aim"), ESearchCase::IgnoreCase);
	bool bIsFutureIsAimLayer = FutureLocomotionData->GetName().EndsWith(TEXT("_Aim"), ESearchCase::IgnoreCase);
	
		if (bIsPreviousIsAimLayer && !bIsFutureIsAimLayer)
		{
			SetOverlayPreviousLayerWeight(GunHoldAlpha);
		}else if (!bIsPreviousIsAimLayer && bIsFutureIsAimLayer)
		{
			SetOverlayPreviousLayerWeight(1 - GunHoldAlpha);
		}
	
	if ((bIsPreviousIsAimLayer && bIsFutureIsAimLayer) ||
		(!bIsPreviousIsAimLayer && !bIsFutureIsAimLayer))
	{
		OverlayPreviousLayerWeight.Reset();
		AimOffsetPreviousLayerWeight.Reset();
	}
}

void UNeonAnimInstance::GunHoldAlphaTick(float InDeltaSeconds)
{
	
	//补偿旋转
	if (CharacterAddtiveRotation == CharacterMovementComp->CurAdditiveRotation)
	{
		LookAtTargetRotateFixed = FQuat::Identity;
	}
	else
	{
		CharacterAddtiveRotation = CharacterMovementComp->CurAdditiveRotation;
		LookAtTargetRotateFixed = CharacterAddtiveRotation;
	}
	
	
	const FVector DirToCurrentPoint = (LookAtPoint - StableAOOrigin).GetSafeNormal();

	if (!OwnerPawn) return;
	
	//不在GunHold下直接结束状态
	bool bIsHoldGun = OwnerPawn->GetNeonCharacterState().bHoldGun;

	USkeletalMeshComponent* CharacterMesh =GetSkelMeshComponent();
	if (!CharacterMesh)
	{
		return ;
	}
	// 3. 方向与一致性计算
	const FVector DirToTarget = (LookAtPoint - StableAOOrigin).GetSafeNormal2D();
	const FQuat RootQuat = CharacterOwner->GetActorQuat(); // 使用 ActorQuat 通常比 Socket("root") 更高效
    
	// 获取角色的右向量和前向量 (用于判定侧向评分)
	const FVector CharacterRight = RootQuat.GetRightVector();
	const FVector CharacterForward = RootQuat.GetForwardVector();

	// SideScore: 判定目标在角色的左边还是右边
	float SideScore = FVector::DotProduct(CharacterRight, DirToTarget);

	// IsSameDirection 判定
	float CharacterYawRate = LookAtTargetRotateFixed.Rotator().Yaw;
	bool bIsSameDirection = CharacterYawRate * SideScore <= 0;

	// 优化：使用点积代替 Acos。Cos(30deg) = 0.866
	float DotForward = FVector::DotProduct(DirToTarget, CharacterForward);
	if (DotForward > 0.866f) // 即角度小于 30 度
	{
		bIsSameDirection = true;
	}
	
	float BlendTime = 0.0f;

	// Update state for next frame，对于开启lookat，需要进行一个lerp过程，防止跳变,现在根据角度来控制lerp的大小，目前只对枪械有效

	UNeonShootWeaponDataAsset* WeaponData = GetActiveWeaponData();
	
	if (WeaponData && WeaponData->bEnableLookAt)
	{
			if (!WeaponStateComponent)
			{
				return ;
			}
			UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponStateComponent->GetActiveEquipItemInstance());
			
			BlendTime = ShootWeaponInstance->GetPivotDelayFireTime();
			//NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::LookAtTrace BlendSpeed: %f"), BlendTime);
	}
	else
	{
		// 技能AimOffset或武器不支持LookAt时：给一个默认关断时间
		BlendTime = 0.2f;
	}
	GunHoldAlphaTarget = bIsHoldGun?1.f:0.f;
	if (BlendTime > KINDA_SMALL_NUMBER)
	{
		float Speed = 1.0f / BlendTime;
		if (!bIsSameDirection && GunHoldAlphaTarget == 1)
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Display,TEXT("notSameDirection,currentAlpha = %.2f"),GunHoldAlpha);
		}
		else
		{
			OwnerPawn->GunHoldAlpha = FMath::FInterpConstantTo(OwnerPawn->GunHoldAlpha, GunHoldAlphaTarget, InDeltaSeconds, Speed);
		}
	}
	else
	{
		OwnerPawn->GunHoldAlpha = GunHoldAlphaTarget;
	}
}

void UNeonAnimInstance::CalculateViewRotation(const float InDeltaSeconds, bool bForceUpdate)
{
	if (!bForceUpdate)
	{
		float AimOffsetCurveWeight = 0.f;
		if (GetCurveValue(AimOffsetWeightName, AimOffsetCurveWeight))
		{
			AimOffsetWeight = AimOffsetCurveWeight;
		}
		else if (AimOffsetWeight != DesiredAimOffsetWeight)
		{
			AimOffsetWeight = FMath::FInterpTo(AimOffsetWeight, DesiredAimOffsetWeight, InDeltaSeconds, AimOffsetWeightInterpSpeed);
		}

		if (!bUpdateAimOffsetBlendInput)
		{
			return;
		}

		// If it is a free view, we should clear the aiming offset
		if (!FAnimWeight::IsFullWeight(DesiredAimOffsetWeight))
		{
			return;
		}
	}

	const FRotator LookingRotation = DesiredLookingRotation.IsSet() ? DesiredLookingRotation.GetValue() :
	CharacterOwner->GetLookingRotation();

	// Get camera rotation for AO calculation
	APlayerController* PC = CharacterOwner->GetController<APlayerController>();
	FRotator CameraAlignedRotation = LookingRotation;
	if (PC && PC->PlayerCameraManager)
	{
		CameraAlignedRotation = PC->PlayerCameraManager->GetCameraRotation();
	}

	FRotator theEyeRotation = CalculateEyeRotation(CameraAlignedRotation, InDeltaSeconds);

	// Calculate base smooth speed from LocomotionData
	auto VMMLocomotionData = GetLocomotionData();
	float SmoothSpeed = AimOffsetInterpSpeed;
	if (VMMLocomotionData)
	{
		SmoothSpeed = VMMLocomotionData->AimOffsetInterpSpeed;

		if (VMMLocomotionData->bEnableCombatAimOffsetSpeed && (CharacterOwner->GetNeonCharacterState().bPreFire || CharacterOwner->GetNeonCharacterState().bGunFire || bAnimatedPreFire.Value))
		{
			SmoothSpeed = VMMLocomotionData->CombatAimOffsetInterpSpeed;
		}
	}

	if (DesiredAimOffsetSpeed.IsSet())
	{
		SmoothSpeed = DesiredAimOffsetSpeed.GetValue();
	}

	PrevAimOffsetBlendInput = AimOffsetBlendInput;

	// Apply AO interpolation using extracted helper function
	ApplyAOInterpolation(theEyeRotation, InDeltaSeconds, SmoothSpeed);

	// Update final normalized output
	NormalizedOffsetBlendInput.X = UKismetMathLibrary::MapRangeClamped(AimOffsetBlendInput.X, -180.f, 180.f, 0.f, 1.f);
	NormalizedOffsetBlendInput.Y = AimOffsetBlendInput.Y;

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CVarVMM_DebugAimOffset.GetValueOnAnyThread())
	{
		if (CharacterOwner && CharacterOwner->IsLocallyControlled() && GEngine)
		{
			GEngine->AddOnScreenDebugMessage(10200, -1.0f, FColor::Yellow,
				FString::Printf(TEXT("[AO] Yaw:%.1f Pitch:%.1f → BS[%.3f, %.1f]"),
					AimOffsetBlendInput.X, AimOffsetBlendInput.Y,
					NormalizedOffsetBlendInput.X, NormalizedOffsetBlendInput.Y));
		}
	}
#endif

	// Update dynamic idle playrate (must be after PrevAimOffsetBlendInput is saved and AO is applied)
	UpdateDynamicIdlePlayRate(InDeltaSeconds);
}

void UNeonAnimInstance::ApplyAOInterpolation(const FRotator& TargetEyeRotation, float DeltaSeconds, float BaseSmoothSpeed)
{
	auto WeaponDataAsset = GetActiveWeaponData();
	auto VMMLocomotionData = GetLocomotionData();

	// Path 1: Quaternion smoothing (for dive/prone animations with full rotation range)
	if (VMMLocomotionData && VMMLocomotionData->bEnableAimOffsetQuaternionSmoothing)
	{
		FRotator CurrentRotation(AimOffsetBlendInput.Y, AimOffsetBlendInput.X, 0.f);
		FQuat NewRotation = FMath::QInterpTo(CurrentRotation.Quaternion(), TargetEyeRotation.Quaternion(), DeltaSeconds, BaseSmoothSpeed);
		AimOffsetBlendInput.X = NewRotation.Rotator().Yaw;
		AimOffsetBlendInput.Y = NewRotation.Rotator().Pitch;
	}
	// Path 2: ADS mode - spring or FInterp
	else if (bIsAiming && WeaponDataAsset && WeaponDataAsset->bADSEnableAO)
	{
		// === Common: Calculate angle delta and rotation mode change state (used by both spring and traditional) ===
		float YawDelta = FMath::Abs(FRotator::NormalizeAxis(TargetEyeRotation.Yaw - AimOffsetBlendInput.X));
		float PitchDelta = FMath::Abs(TargetEyeRotation.Pitch - AimOffsetBlendInput.Y);
		float TotalAngleDelta = FMath::Sqrt(YawDelta * YawDelta + PitchDelta * PitchDelta);

		// Track rotation mode change timer
		if (bRotationModeJustChanged)
		{
			RotationModeChangedTimer += DeltaSeconds;
			if (RotationModeChangedTimer >= WeaponDataAsset->RotationModeChangeFastInterpTime)
			{
				bRotationModeJustChanged = false;
				RotationModeChangedTimer = 0.0f;
			}
		}

		// Calculate speed multiplier for rotation mode change (used by both modes)
		float SpeedMultiplier = 1.0f;
		if (bRotationModeJustChanged && WeaponDataAsset->RotationModeChangeAOSpeedCurve)
		{
			const float CurveMultiplier = WeaponDataAsset->RotationModeChangeAOSpeedCurve->GetFloatValue(TotalAngleDelta);
			if (CurveMultiplier > 0.0f)
			{
				SpeedMultiplier = CurveMultiplier;
		}
		}
		
		// === Path 2A: Spring damper interpolation 
		if (WeaponDataAsset->bUseSpringDamperForADSAO)
		{
			static double YawRate = 0.0;
			static double PitchRate = 0.0;
			float AdjustedSmoothingTime = WeaponDataAsset->ADSAOSpringSmoothingTime / SpeedMultiplier;
			float AdjustedDampingRatio = WeaponDataAsset->ADSAOSpringDampingRatio;

			// Spring damper for Yaw axis
			FMath::SpringDamperSmoothing(
				AimOffsetBlendInput.X,
				YawRate,
				static_cast<double>(TargetEyeRotation.Yaw),
				0.0,  // Target rate is 0 (we want to settle at target, not track moving target)
				DeltaSeconds,
				AdjustedSmoothingTime,
				AdjustedDampingRatio
			);
			AimOffsetBlendInput.X = FRotator(0.f, AimOffsetBlendInput.X, 0.f).Yaw;

			// Spring damper for Pitch axis
			FMath::SpringDamperSmoothing(
				AimOffsetBlendInput.Y,
				PitchRate,
				static_cast<double>(TargetEyeRotation.Pitch),
				0.0,
				DeltaSeconds,
				AdjustedSmoothingTime,
				AdjustedDampingRatio
			);
		}
		
		// === Path 2B: FInterp 
		else
		{
			// Calculate interpolation speed with multiplier
			float AOInterpSpeed = WeaponDataAsset->ADSAOSpeed * SpeedMultiplier;

			// Interpolate Yaw and Pitch separately with normalized yaw wrap
		AimOffsetBlendInput.X = FMath::FInterpTo(AimOffsetBlendInput.X, TargetEyeRotation.Yaw, DeltaSeconds, AOInterpSpeed);
		AimOffsetBlendInput.X = FRotator(0.f, AimOffsetBlendInput.X, 0.f).Yaw;
		AimOffsetBlendInput.Y = FMath::FInterpTo(AimOffsetBlendInput.Y, TargetEyeRotation.Pitch, DeltaSeconds, AOInterpSpeed);
	}
	}
	// Path 3: Default interpolation (non-ADS states)
	else
	{
		AimOffsetBlendInput = FMath::Vector2DInterpTo(AimOffsetBlendInput, FVector2D(TargetEyeRotation.Yaw, TargetEyeRotation.Pitch), DeltaSeconds, BaseSmoothSpeed);
	}
}

void UNeonAnimInstance::UpdateDynamicIdlePlayRate(float DeltaSeconds)
{
	const UVMM_LocomotionData* LocomotionData = GetLocomotionData();
	if (!LocomotionData)
	{
		return;
	}

	// Check firing state first - stop idle animation completely when firing
	bool bIsFiring = (CharacterOwner->GetNeonCharacterState().bPreFire ||
					 CharacterOwner->GetNeonCharacterState().bGunFire ||
					 bAnimatedPreFire.Value);

	if (bIsFiring)
	{
		// 这里不能完全给 0
		DynamicIdlePlayRate = 0.0001f;
		return;
	}

	// Not firing: check if AO is actively interpolating  12/12 目前除了开火的时候 其他的时候DynamicIdlePlayRate都需要是1 
	DynamicIdlePlayRate = 1.f;
	// FVector2D AODelta = AimOffsetBlendInput - PrevAimOffsetBlendInput;
	// float AOChangeSpeed = AODelta.Size() / DeltaSeconds;
	// bIsAOActivelyInterpolating = bEnableAimOffset && (AOChangeSpeed > 10.0f || FMath::Abs(AimOffsetBlendInput.X) > 10.0f || FMath::Abs(AimOffsetBlendInput.Y) > 10.0f);
	//
	// DynamicIdlePlayRate = bIsAOActivelyInterpolating ? LocomotionData->IdlePlayRateWhenAOActive : 1.0f;
}

FVector UNeonAnimInstance::GetAOSocketLocation() const
{
	if (!CharacterOwner)
	{
		return FVector::ZeroVector;
	}

	USkeletalMeshComponent* CharacterMesh = CharacterOwner->GetMesh();
	if (!CharacterMesh)
	{
		return FVector::ZeroVector;
	}

	// Get hand socket as fallback
	FVector HandLocation = CharacterMesh->GetSocketLocation(TEXT("ItemR"));

	// Try to get weapon mesh
	if (!OwnerPawn)
	{
		return HandLocation;
	}

	USkeletalMeshComponent* WeaponMesh = OwnerPawn->GetActiveWeaponShowSkeletalMesh();
	if (!WeaponMesh)
	{
		return HandLocation;
	}

	// Get weapon data to read socket names
	UNeonShootWeaponDataAsset* WeaponData = GetActiveWeaponData();
	if (!WeaponData)
	{
		return HandLocation;
	}

	// Priority 1: Try WeaponAOSocketName (most precise)
	if (!WeaponData->WeaponAOSocketName.IsNone() && WeaponMesh->DoesSocketExist(WeaponData->WeaponAOSocketName))
	{
		return WeaponMesh->GetSocketLocation(WeaponData->WeaponAOSocketName);
	}

	// Priority 2: Try WeaponMuzzleSocketName (standard fallback)
	if (!WeaponData->FireSocketName.IsNone() && WeaponMesh->DoesSocketExist(WeaponData->FireSocketName))
	{
		return WeaponMesh->GetSocketLocation(WeaponData->FireSocketName);
	}

	// Priority 3: Hand socket (final fallback)
	return HandLocation;
}


#pragma endregion [Lookat&AO]

#pragma region DebugDraws

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

void UNeonAnimInstance::MainDebugDrawsFunctions()
{
	DrawMovementDataShapeDebug();
	DrawMovementHistoryShapeDebug();
	DrawLocomotionStatesGraphDebug();
	DrawLocomotionCurvesGraphsDebug();
	DrawJumpLandingAngleDiffDebug();
}

/**
 * 绘制角色移动数据的可视化调试信息
 * 包括：控制器方向、目标方向、角色方向、胶囊体方向等
 */
void UNeonAnimInstance::DrawMovementDataShapeDebug()
{
	// 调试开关检查
	if (!CVarVirtualMotionMatching_DrawMovementDataShapeDebug.GetValueOnAnyThread())
	{
		return;
	}
	
	// 角色和移动组件有效性检查
	if (!CharacterOwner || !CharacterMovementComp)
	{
		return;
	}

	// 只为本地控制的角色绘制调试信息
	if (!CharacterOwner->IsLocallyControlled())
	{
		return;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	// World Drawer：Runtime 实时绘制
	FDebugDrawer WorldDrawer = FDebugDrawer::MakeDebugDrawer(World);
	
	// Visual Logger Drawer：仅记录历史（不实时绘制）
	FDebugDrawer VLogDrawer = FDebugDrawer::MakeVisualLoggerDebugDrawer(
		this, 
		LogNeonVMM, 
		ELogVerbosity::Verbose, 
		false,  // bDrawToScene - 是否同时在场景中执行绘制
		false   // bDrawToSceneWhileRecording - 是否录制时同时也在场景绘制
	);

	// 合并两种 Drawer
	FDebugDrawer DebugDrawer = FDebugDrawer::MakeMergedDebugDrawer({WorldDrawer, VLogDrawer});

	// ========== 收集角色变换信息 ==========
	
	// 胶囊体信息（角色物理碰撞体）
	UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
	if (!CapsuleComp)
	{
		return;
	}
	
	const FTransform CapsuleWorldTM = CapsuleComp->GetComponentToWorld();
	FTransform CapsuleTransform = FTransform::Identity;
	CapsuleTransform.SetLocation(CapsuleWorldTM.GetLocation() - FVector(0.f, 0.f, CapsuleComp->GetScaledCapsuleHalfHeight()));
	CapsuleTransform.SetRotation(CapsuleWorldTM.GetRotation());
	const FVector CapsuleLocation = CapsuleTransform.GetLocation();
	const FRotator CapsuleRotation = CapsuleTransform.Rotator();

	// 角色 Actor 信息
	const FTransform CharacterTransform = CharacterOwner->GetActorTransform();
	const FRotator ActorRotation = CharacterTransform.Rotator();
	
	// 骨骼网格体信息
	USkeletalMeshComponent* MeshComp = CharacterOwner->GetMesh();
	const FVector MeshLocation = MeshComp->GetComponentLocation();
	const FRotator MeshRotation = MeshComp ? UKismetMathLibrary::ComposeRotators(MeshComp->GetComponentRotation(), FRotator(0.f, 90.f, 0.f))
										   : ActorRotation;

	// 控制器信息（玩家视角方向）
	FRotator ControllerRotation = FRotator::ZeroRotator;
	FRotator ControllerRotationYaw = FRotator::ZeroRotator;
	if (AController* Controller = CharacterOwner->GetController())
	{
		if (CharacterOwner->IsLocallyControlled())
		{
			ControllerRotation = Controller->GetControlRotation();
			ControllerRotationYaw = FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f);
		}
		else
		{
			ControllerRotation = CharacterOwner->GetBaseAimRotation();
			ControllerRotationYaw = FRotator(0.f, CharacterOwner->GetBaseAimRotation().Yaw, 0.f);
		}
	}

	// 文本朝向旋转（始终面向摄像机）
	const FRotator TextFacingRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);

	// 基础参考圆半径
	const float CommonCircleRadius = 50.f;

	// ========== 绘制参考圆圈 ==========
	{
		FDrawDebugLineStyle CircleLineStyle;
		CircleLineStyle.LineType    = EDrawDebugLineType::Solid;
		CircleLineStyle.Thickness   = 1.0f;
		CircleLineStyle.Color       = FColor::Black;

		bool CircleDepthTest = true;
		float CircleRadius = 40.f;
		float CircleSegments = 50.f;

		UDrawDebugLibrary::DrawDebugCircle(
			DebugDrawer,
        	CapsuleLocation,
        	CapsuleRotation,
        	CircleLineStyle,
        	CircleDepthTest,
        	CircleRadius,
        	CircleSegments
		);
	}

	// ========== 绘制控制器方向 ==========
	// 蓝色箭头 + 文本标签 + 旋转角度
    if(true)
    {
    	// 绘制箭头
    	FVector ArrowLocation = CapsuleLocation;
    	FRotator ArrowRoation = ControllerRotationYaw;
    	
    	FDrawDebugLineStyle ArrowLineStyle;
    	ArrowLineStyle.LineType    = EDrawDebugLineType::Solid;
    	ArrowLineStyle.Thickness   = 1.0f;
    	ArrowLineStyle.Color       = FLinearColor::Blue;

    	FDrawDebugArrowSettings ArrowSettings;
    	ArrowSettings.bArrowheadOnStart        = false;
    	ArrowSettings.bArrowLineEndsAtStartHead = false;
    	ArrowSettings.ArrowHeadStartSize       = 5.f;
    	ArrowSettings.ArrowHeadStartType       = EDrawDebugArrowHead::Simple;
    	ArrowSettings.bArrowheadOnEnd          = true;
    	ArrowSettings.bArrowLineEndsAtEndHead  = true;
    	ArrowSettings.ArrowHeadEndSize         = 10.f;
    	ArrowSettings.ArrowHeadEndType         = EDrawDebugArrowHead::Triangle;


    	float ArrowAngle = 0.f;
    	bool ArrowDepthTest = true;
    	float ArrowRadius = CommonCircleRadius + 5.f;
    	float ArrowLength = 80.f;

    	// 胶囊体朝向箭头
    	UDrawDebugLibrary::DrawDebugCircleArrow(
    		DebugDrawer,
    		ArrowLocation,
    		ArrowRoation,
    		ArrowAngle,
    		ArrowLineStyle,
    		ArrowDepthTest,
    		ArrowRadius,
    		ArrowLength,
    		ArrowSettings
    	);

    	// 绘制文本标签
    	const FVector TextLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f) + 
									 ControllerRotation.RotateVector(FVector(0.f, 80.f, -70.f));
    	const FRotator TextRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);
    	
    	FDrawDebugLineStyle TextLineStyle = ArrowLineStyle;
    	TextLineStyle.LineType    = EDrawDebugLineType::Solid;
    	TextLineStyle.Thickness   = 0.5f;
    	TextLineStyle.Color       = FLinearColor::Blue;

    	FDrawDebugStringSettings TextSettings;
    	TextSettings.Height          = 5.f;

    	const float ControlYawDeg = FRotator::NormalizeAxis(ControllerRotation.Yaw);
    	const FString TextString = FString::Printf(TEXT("Control Rotation   ( %.1f )"), ControlYawDeg);
    	bool TextDepthTest = false;

    	UDrawDebugLibrary::DrawDebugString(
			DebugDrawer,
			TextString,
			TextLocation,
			TextRotation,
			TextLineStyle,
			TextDepthTest,
			TextSettings
		);
    }

	// ========== 绘制目标方向 ==========
	// 黄色箭头 + 文本标签 + 旋转角度 + 弧形角度差
    if(true)
    {
    	FVector ArrowLocation = CapsuleLocation;
    	FRotator DesiredRotation = ControllerRotationYaw;
    	CharacterMovementComp->CalculateDesiredRotation(DesiredRotation);
    	FRotator ArrowRoation = DesiredRotation;
    	
    	FDrawDebugLineStyle ArrowLineStyle;
    	ArrowLineStyle.LineType    = EDrawDebugLineType::Solid;
    	ArrowLineStyle.Thickness   = 1.0f;
    	ArrowLineStyle.Color       = FLinearColor::Yellow;

    	FDrawDebugArrowSettings ArrowSettings;
    	ArrowSettings.bArrowheadOnStart        = false;
    	ArrowSettings.bArrowLineEndsAtStartHead = false;
    	ArrowSettings.ArrowHeadStartSize       = 5.f;
    	ArrowSettings.ArrowHeadStartType       = EDrawDebugArrowHead::Simple;
    	ArrowSettings.bArrowheadOnEnd          = true;
    	ArrowSettings.bArrowLineEndsAtEndHead  = true;
    	ArrowSettings.ArrowHeadEndSize         = 10.f;
    	ArrowSettings.ArrowHeadEndType         = EDrawDebugArrowHead::Triangle;
    	
    	float ArrowAngle = 0.f;
    	bool ArrowDepthTest = true;
    	float ArrowRadius = CommonCircleRadius + 45.f;
    	float ArrowLength = 20.f;

    	// 胶囊体朝向箭头
    	UDrawDebugLibrary::DrawDebugCircleArrow(
    		DebugDrawer,
    		ArrowLocation,
    		ArrowRoation,
    		ArrowAngle,
    		ArrowLineStyle,
    		ArrowDepthTest,
    		ArrowRadius,
    		ArrowLength,
    		ArrowSettings
    	);

    	// 绘制文本标签
    	const FVector TextLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f) + 
									 ControllerRotation.RotateVector(FVector(0.f, 80.f, -77.f));
    	const FRotator TextRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);
		
    	FDrawDebugLineStyle TextLineStyle = ArrowLineStyle;
    	TextLineStyle.LineType    = EDrawDebugLineType::Solid;
    	TextLineStyle.Thickness   = 0.5f;
    	TextLineStyle.Color       = FLinearColor::Yellow;

    	FDrawDebugStringSettings TextSettings;
    	TextSettings.Height          = 5.f;

    	const float DesiredYawDeg = FRotator::NormalizeAxis(DesiredRotation.Yaw);
    	const FString TextString = FString::Printf(TEXT("Target Rotation    ( %.1f )"), DesiredYawDeg);
    	bool TextDepthTest = false;

    	UDrawDebugLibrary::DrawDebugString(
			DebugDrawer,
			TextString,
			TextLocation,
			TextRotation,
			TextLineStyle,
			TextDepthTest,
			TextSettings
		);
    	
    	// 绘制角度差弧线
    	FDrawDebugLineStyle ArcLineStyle;
    	ArcLineStyle.LineType    = EDrawDebugLineType::Solid;
    	ArcLineStyle.Thickness   = 1.0f;
    	ArcLineStyle.Color       = FColor::Yellow;

    	FVector ArcLocation = CapsuleLocation;
    	FRotator ArcRoation = DesiredRotation;
    	float ArcAngle = UKismetMathLibrary::NormalizedDeltaRotator(ControllerRotation,ArcRoation).Yaw;
    	bool ArcDepthTest = true;
    	float ArcRadius = CommonCircleRadius + 45.f;
    	float ArcSegments = 50.f;

    	UDrawDebugLibrary::DrawDebugArc(
			DebugDrawer,
			ArcLocation,
			ArcRoation,
			ArcAngle,
			ArcLineStyle,
			ArcDepthTest,
			ArcRadius,
			ArcSegments
		);
    }

	// ========== 绘制角色方向 ==========
	// 绿色箭头 + 文本标签 + 旋转角度 + 弧形角度差
	if (true)
	{
		FVector ArrowLocation = CapsuleLocation;
		FRotator ArrowRoation = CharacterMovementComp->CharacterRotation.Rotator();
		
		FDrawDebugLineStyle ArrowLineStyle;
		ArrowLineStyle.LineType    = EDrawDebugLineType::Solid;
		ArrowLineStyle.Thickness   = 1.0f;
		ArrowLineStyle.Color       = FColor::Green;

		FDrawDebugArrowSettings ArrowSettings;
		ArrowSettings.bArrowheadOnStart        = false;
		ArrowSettings.bArrowLineEndsAtStartHead = false;
		ArrowSettings.ArrowHeadStartSize       = 5.f;
		ArrowSettings.ArrowHeadStartType       = EDrawDebugArrowHead::Simple;
		ArrowSettings.bArrowheadOnEnd          = true;
		ArrowSettings.bArrowLineEndsAtEndHead  = true;
		ArrowSettings.ArrowHeadEndSize         = 10.f;
		ArrowSettings.ArrowHeadEndType         = EDrawDebugArrowHead::Triangle;
		
		float ArrowAngle = 0.f;
		bool ArrowDepthTest = true;
		float ArrowRadius = CommonCircleRadius + 25.f;
		float ArrowLength = 20.f;
		
		const FRotator MeshDirRot = MeshRotation;
		UDrawDebugLibrary::DrawDebugCircleArrow(
			DebugDrawer,
			ArrowLocation,
			ArrowRoation,
			ArrowAngle,
			ArrowLineStyle,
			ArrowDepthTest,
			ArrowRadius,
			ArrowLength,
			ArrowSettings
		);

		// 绘制文本标签
		const FVector TextLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f) + 
									 ControllerRotation.RotateVector(FVector(0.f, 80.f, -84.f));
		const FRotator TextRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);
		
		FDrawDebugLineStyle TextLineStyle = ArrowLineStyle;
		TextLineStyle.LineType    = EDrawDebugLineType::Solid;
		TextLineStyle.Thickness   = 0.5f;
		TextLineStyle.Color       = FLinearColor::Green;

		FDrawDebugStringSettings TextSettings;
		TextSettings.Height          = 5.f;

		const float CharacterYawDeg = FRotator::NormalizeAxis(MeshDirRot.Yaw);
		const FString TextString = FString::Printf(TEXT("Character Rotation ( %.1f )"), CharacterYawDeg);
		bool TextDepthTest = false;

		UDrawDebugLibrary::DrawDebugString(
			DebugDrawer,
			TextString,
			TextLocation,
			TextRotation,
			TextLineStyle,
			TextDepthTest,
			TextSettings
		);
		
		// 绘制角度差弧线
		FDrawDebugLineStyle ArcLineStyle;
		ArcLineStyle.LineType    = EDrawDebugLineType::Solid;
		ArcLineStyle.Thickness   = 1.0f;
		ArcLineStyle.Color       = FColor::Green;

		FVector ArcLocation = CapsuleLocation;
		FRotator ArcRoation = CharacterMovementComp->CharacterRotation.Rotator();
		float ArcAngle = UKismetMathLibrary::NormalizedDeltaRotator(ControllerRotation,ArcRoation).Yaw;
		bool ArcDepthTest = true;
		float ArcRadius = CommonCircleRadius + 25.f;
		float ArcSegments = 50.f;

		UDrawDebugLibrary::DrawDebugArc(
			DebugDrawer,
			ArcLocation,
			ArcRoation,
			ArcAngle,
			ArcLineStyle,
			ArcDepthTest,
			ArcRadius,
			ArcSegments
		);
	}
	
	// ========== 绘制胶囊体方向 ==========
	// 红色箭头 + 文本标签 + 旋转角度 + 弧形角度差
	if(true)
	{
		FDrawDebugLineStyle ArrowLineStyle;
		ArrowLineStyle.LineType    = EDrawDebugLineType::Solid;
		ArrowLineStyle.Thickness   = 1.0f;
		ArrowLineStyle.Color       = FLinearColor::Red;

		FDrawDebugArrowSettings ArrowSettings;
		ArrowSettings.bArrowheadOnStart        = false;
		ArrowSettings.bArrowLineEndsAtStartHead = false;
		ArrowSettings.ArrowHeadStartSize       = 5.f;
		ArrowSettings.ArrowHeadStartType       = EDrawDebugArrowHead::Simple;
		ArrowSettings.bArrowheadOnEnd          = true;
		ArrowSettings.bArrowLineEndsAtEndHead  = true;
		ArrowSettings.ArrowHeadEndSize         = 10.f;
		ArrowSettings.ArrowHeadEndType         = EDrawDebugArrowHead::Triangle;

		FVector ArrowLocation = CapsuleLocation;
		FRotator ArrowRoation = CapsuleRotation;
		float ArrowAngle = 0.f;
		bool ArrowDepthTest = true;
		float ArrowRadius = CommonCircleRadius + 5.f;
		float ArrowLength = 20.f;

		// 胶囊体朝向箭头
		UDrawDebugLibrary::DrawDebugCircleArrow(
			DebugDrawer,
			ArrowLocation,
			ArrowRoation,
			ArrowAngle,
			ArrowLineStyle,
			ArrowDepthTest,
			ArrowRadius,
			ArrowLength,
			ArrowSettings
		);

		// 绘制文本标签
		const FVector TextLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f) + 
									 ControllerRotation.RotateVector(FVector(0.f, 80.f, -91.f));
		const FRotator TextRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);
		
		FDrawDebugLineStyle TextLineStyle = ArrowLineStyle;
		TextLineStyle.LineType    = EDrawDebugLineType::Solid;
		TextLineStyle.Thickness   = 0.5f;
		TextLineStyle.Color       = FLinearColor::Red;

		FDrawDebugStringSettings TextSettings;
		TextSettings.Height          = 5.f;

		const float CapsuleYawDeg = FRotator::NormalizeAxis(CapsuleRotation.Yaw);
		const FString TextString = FString::Printf(TEXT("Capsule Rotation   ( %.1f )"), CapsuleYawDeg);
		bool TextDepthTest = false;

		UDrawDebugLibrary::DrawDebugString(
			DebugDrawer,
			TextString,
			TextLocation,
			TextRotation,
			TextLineStyle,
			TextDepthTest,
			TextSettings
		);
		
		// 绘制角度差弧线
		FDrawDebugLineStyle ArcLineStyle;
		ArcLineStyle.LineType    = EDrawDebugLineType::Solid;
		ArcLineStyle.Thickness   = 1.0f;
		ArcLineStyle.Color       = FColor::Red;

		FVector ArcLocation = CapsuleLocation;
		FRotator ArcRoation = CapsuleRotation;
		float ArcAngle = UKismetMathLibrary::NormalizedDeltaRotator(ControllerRotation,ArcRoation).Yaw;
		bool ArcDepthTest = true;
		float ArcRadius = CommonCircleRadius + 5.f;
		float ArcSegments = 50.f;

		UDrawDebugLibrary::DrawDebugArc(
			DebugDrawer,
			ArcLocation,
			ArcRoation,
			ArcAngle,
			ArcLineStyle,
			ArcDepthTest,
			ArcRadius,
			ArcSegments
		);
	}
}

/**
 * 绘制角色移动历史轨迹
 * 使用青色箭头显示角色最近的位置历史
 */
void UNeonAnimInstance::DrawMovementHistoryShapeDebug()
{
	// 调试开关检查
	if (!CVarVirtualMotionMatching_DrawMovementHistoryShapeDebug.GetValueOnAnyThread())
	{
		return;
	}

	// 角色和移动组件有效性检查
	if (!CharacterOwner || !CharacterMovementComp)
	{
		return;
	}

	// 只为本地控制的角色绘制调试信息
	if (!CharacterOwner->IsLocallyControlled())
	{
		return;
	}
	
	// 获取当前世界上下文（AnimInstance的GetWorld()需确保所属Actor已初始化）
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	// World Drawer：Runtime 实时绘制
	FDebugDrawer WorldDrawer = FDebugDrawer::MakeDebugDrawer(World);
	
	// Visual Logger Drawer：仅记录历史（不实时绘制）
	FDebugDrawer VLogDrawer = FDebugDrawer::MakeVisualLoggerDebugDrawer(
		this, 
		LogNeonVMM, 
		ELogVerbosity::Verbose, 
		false,  // bDrawToScene - 是否同时在场景中执行绘制
		false   // bDrawToSceneWhileRecording - 是否录制时同时也在场景绘制
	);

	// 合并两种 Drawer
	FDebugDrawer DebugDrawer = FDebugDrawer::MakeMergedDebugDrawer({WorldDrawer, VLogDrawer});
	
	// ========== 绘制角色位置历史轨迹 ==========
	if (true)
	{
		// 校验历史点位数量：至少需要2个点位才能绘制轨迹箭头
		if (PositionHistory.Num() > 1)
		{
			// 配置箭头线条样式（核心：根据bDrawArrowShaft控制箭身显示）
			FDrawDebugLineStyle HistoryArrowLineStyle;
			// 正常绘制箭身：实线、有厚度、青色
			HistoryArrowLineStyle.LineType    = EDrawDebugLineType::Solid;    // 线条类型：实线
			HistoryArrowLineStyle.Thickness   = 1.0f;                         // 线条厚度：1cm
			HistoryArrowLineStyle.Color       = FColor::Cyan;                 // 线条颜色：青色
			HistoryArrowLineStyle.DashWidth   = 2.5f;                         // 虚线宽度（实线模式下无效）
			HistoryArrowLineStyle.DashSpacing = 1.0f;                         // 虚线间距（实线模式下无效）
			HistoryArrowLineStyle.DotSpacing  = 1.0f;                         // 点线间距（实线模式下无效）

			// 配置箭头头部样式（无论是否显示箭身，箭头头部都正常显示）
			FDrawDebugArrowSettings HistoryArrowSettings;
			// 起点箭头头部配置（关闭）
			HistoryArrowSettings.bArrowheadOnStart        = false;            // 不显示起点箭头头部
			HistoryArrowSettings.bArrowLineEndsAtStartHead = false;           // 箭杆不截止到起点头部（起点无头部，此参数无效）
			HistoryArrowSettings.ArrowHeadStartSize       = 2.f;              // 起点头部大小（关闭状态下无效）
			HistoryArrowSettings.ArrowHeadStartType       = EDrawDebugArrowHead::Simple; // 起点头部样式（关闭状态下无效）
			// 终点箭头头部配置（始终开启）
			HistoryArrowSettings.bArrowheadOnEnd          = true;             // 显示终点箭头头部（核心：间距小时仅显示这个）
			HistoryArrowSettings.ArrowHeadEndSize         = 5.f;              // 终点头部大小：5cm
			HistoryArrowSettings.ArrowHeadEndType         = EDrawDebugArrowHead::Simple; // 终点头部样式：简单三角
			
			// 反向遍历位置历史数组（从最新点位到最旧点位，符合轨迹时间顺序）
			for (int32 i = PositionHistory.Num() - 1; i > 0; --i)
			{
				// 获取相邻两个历史点位
				const FVector& CurrentPos = PositionHistory[i].Position;   // 新点位（当前遍历位置）
				const FVector& PreviousPos = PositionHistory[i-1].Position;// 旧点位（上一个遍历位置）
				
				// 执行单段箭头绘制
				FVector StartPos = PreviousPos;
				FVector EndPos = CurrentPos;
				UDrawDebugLibrary::DrawDebugArrow(
					DebugDrawer,          // 调试绘制器
					StartPos,             // 箭头起点
					EndPos,               // 箭头终点
					HistoryArrowLineStyle,  // 线条样式（控制箭身显示）
					true,                   // 深度测试：开启（箭头会被场景物体遮挡，更真实）
					HistoryArrowSettings    // 箭头头部样式（始终显示）
				);
			}
		}
	}
}

/**
 * 绘制运动状态图表调试信息
 * 包括：移动模式、姿态、旋转模式、步态、动画选择器、当前动画资源等
 */
void UNeonAnimInstance::DrawLocomotionStatesGraphDebug()
{
	// 角色和移动组件有效性检查
	if (!CharacterOwner || !CharacterMovementComp)
	{
		return;
	}

	// 只为本地控制的角色绘制调试信息
	if (!CharacterOwner->IsLocallyControlled())
	{
		return;
	}

	// 调试开关检查
	if (!CVarVirtualMotionMatching_DrawLocomotionStatesGraphDebug.GetValueOnAnyThread())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	// ========== 收集角色变换信息 ==========
	
	// 胶囊体信息
	UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
	if (!CapsuleComp)
	{
		return;
	}
	
	const FTransform CapsuleWorldTM = CapsuleComp->GetComponentToWorld();
	
	// 控制器信息
	FRotator ControllerRotation = FRotator::ZeroRotator;
	if (AController* Controller = CharacterOwner->GetController())
	{
		ControllerRotation = CharacterOwner->IsLocallyControlled() 
			? Controller->GetControlRotation() 
			: CharacterOwner->GetBaseAimRotation();
	}

	
	// ========== 计算绘制原点位置 ==========
	// 应用缩放和偏移参数
	const FVector BaseOffset = DrawGraphGlobalOffsetLocation * DrawGraphGlobalOffsetScale;
	const FVector DrawOriginLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f) + 
									   ControllerRotation.RotateVector(BaseOffset);
	const FRotator DrawOriginRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);

	// World Drawer：Runtime 实时绘制
	FDebugDrawer WorldDrawer = FDebugDrawer::MakeDebugDrawer(World);
	
	// Visual Logger Drawer：仅记录历史（不实时绘制）
	FDebugDrawer VLogDrawer = FDebugDrawer::MakeVisualLoggerDebugDrawer(
		this, 
		LogNeonVMM, 
		ELogVerbosity::Verbose, 
		false,  // bDrawToScene - 是否同时在场景中执行绘制
		false   // bDrawToSceneWhileRecording - 是否录制时同时也在场景绘制
	);

	// 合并两种 Drawer
	FDebugDrawer DebugDrawer = FDebugDrawer::MakeMergedDebugDrawer({WorldDrawer, VLogDrawer});
	
	// ========== 绘制基础运动信息 ==========
	// 移动模式 | 姿态 | 旋转模式 | 步态
	if(true)
	{
		// Movement Mode
		FString MovementModeStr = *UEnum::GetValueAsString(TEXT("Engine.EMovementMode"), CharacterMovementComp->MovementMode);
		
		// Stance
		FString StanceStr;
		
		// Rotation Mode
		FString RotationModeStr;
		
		// Gait
		FString GaitStr;

		// 从运动能力中获取当前状态
		if (UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent())
		{
			// Find UVMM_GameplayAbility_Locomotion
			TArray<FGameplayAbilitySpec> Specs = ASC->GetActivatableAbilities();
			for (const FGameplayAbilitySpec& Spec : Specs)
			{
				if (Spec.Ability && Spec.Ability->IsA(UVMM_GameplayAbility_Locomotion::StaticClass()))
				{
					if (UVMM_GameplayAbility_Locomotion* LocomotionAbility = Cast<UVMM_GameplayAbility_Locomotion>(Spec.GetPrimaryInstance()))
					{
						FChooserFilterParameters CurChooserFilterParameters = LocomotionAbility->GetCurrentChooserFilterParameter();

						// Stance
						StanceStr = *CurChooserFilterParameters.Stance.Last().GetTagLeafName().ToString();

						// Rotation Mode
						RotationModeStr = *CurChooserFilterParameters.RotationMode.Last().GetTagLeafName().ToString();

						// Gait
						GaitStr = *CurChooserFilterParameters.Gait.Last().GetTagLeafName().ToString();
					}
					break;
				}
			}
		}

		// 组合输出字符串
		FString OuputString = FString::Printf(TEXT("%s | %s | %s | %s"), *MovementModeStr, *StanceStr, *RotationModeStr, *GaitStr);

		// 计算文本位置（应用偏移）
		FVector TextLocation = DrawOriginLocation + ControllerRotation.RotateVector(FVector(0.f, 80.f, -10.f));
		FRotator TextRotation = DrawOriginRotation;
		
		// 文本：名称 + 角度
		FDrawDebugLineStyle TextLineStyle;
		TextLineStyle.LineType    = EDrawDebugLineType::Solid;
		TextLineStyle.Thickness   = 0.5f;
		TextLineStyle.Color       = FLinearColor::Black;
		TextLineStyle.DashWidth   = 2.5f;
		TextLineStyle.DashSpacing = 1.0f;
		TextLineStyle.DotSpacing  = 1.0f;

		FDrawDebugStringSettings StringSettings;
		StringSettings.Height          = 5.f;
		StringSettings.bMonospaced     = true;
		StringSettings.WidthScale      = 1.f;
		StringSettings.HeightScale     = 1.f;
		StringSettings.LineSpacing     = 1.0f;
		StringSettings.CharacterSpacing = 0.0f;

		UDrawDebugLibrary::DrawDebugString(
			DebugDrawer,
			OuputString,
			TextLocation,
			TextRotation,
			TextLineStyle,
			false,
			StringSettings
		);
	}

	// ========== 绘制动画选择信息 ==========
	// 运动状态、是否有输入、脚部类型、角度方向、输入方向
	if(true)
	{
		// LocomotionStatus
		ELocomotionStatus CurLocomotionStatus = ELocomotionStatus::MAX;
		FString CurLocomotionStatusStr = TEXT("Locomotion Status: ");
		FString CurLocomotionStatusResultStr = TEXT("");
		
		// HasPlayerInput
		bool CurPlayerInput = false;
		FString CurPlayerInputStr = TEXT("HasPlayerInput: ");
		FString CurPlayerInputResultStr = TEXT("");
		
		// IsRightFoot
		bool CurIsRightFoot = false;
		FString CurIsRightFootStr = TEXT("FootType: ");
		FString CurIsRightFootResultStr = TEXT("");
		
		// AngleDirection
		EAngleDirection CurAngleDirection = EAngleDirection::MAX;
		FString CurAngleDirectionStr = TEXT("AngleDirection: ");
		FString CurAngleDirectionResultStr = TEXT("");
		
		// InputDirection
		EInputDirection CurInputDirection = EInputDirection::MAX;
		FString CurInputDirectionStr = TEXT("InputDirection: ");
		FString CurInputDirectionResultStr = TEXT("");
		
		// Locomotion Status & Animation Data
		if (UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent())
		{
			// Find UVMM_GameplayAbility_Locomotion
			TArray<FGameplayAbilitySpec> Specs = ASC->GetActivatableAbilities();
			for (const FGameplayAbilitySpec& Spec : Specs)
			{
				if (Spec.Ability && Spec.Ability->IsA(UVMM_GameplayAbility_Locomotion::StaticClass()))
				{
					if (UVMM_GameplayAbility_Locomotion* LocomotionAbility = Cast<UVMM_GameplayAbility_Locomotion>(Spec.GetPrimaryInstance()))
					{
						FChooserFilterParameters CurChooserFilterParameters = LocomotionAbility->GetCurrentChooserFilterParameter();
						
						// Locomotion Status
						CurLocomotionStatus = CurChooserFilterParameters.LocomotionStatus;
						/*CurLocomotionStatusResultStr = *UEnum::GetValueAsString(CurLocomotionStatus);*/
						CurLocomotionStatusResultStr = *UEnum::GetDisplayValueAsText(CurLocomotionStatus).ToString();

						// HasPlayerInput
						CurPlayerInput = CurChooserFilterParameters.bHasMovementInput;
						CurPlayerInputResultStr = CurPlayerInput ? TEXT("True") : TEXT("False");

						// IsRightFoot
						CurIsRightFoot = CurChooserFilterParameters.bIsRightFoot;
						CurIsRightFootResultStr = CurIsRightFoot ? TEXT("Right") : TEXT("Left");

						// AngleDirection
						CurAngleDirection = CurChooserFilterParameters.AngleDirection;
						/*CurAngleDirectionResultStr = *UEnum::GetValueAsString(CurAngleDirection);*/
						CurAngleDirectionResultStr = *UEnum::GetDisplayValueAsText(CurAngleDirection).ToString();
						
						// InputDirection
						CurInputDirection = CurChooserFilterParameters.InputDirection;
						/*CurInputDirectionResultStr = *UEnum::GetValueAsString(CurInputDirection);*/
						CurInputDirectionResultStr = *UEnum::GetDisplayValueAsText(CurInputDirection).ToString();
					}
					break;
				}
			}
		}
		
		// 文本：名称 + 角度
		FDrawDebugLineStyle TextLineStyle;
		TextLineStyle.LineType    = EDrawDebugLineType::Solid;
		TextLineStyle.Thickness   = 0.5f;
		TextLineStyle.Color       = FLinearColor::Black;
		TextLineStyle.DashWidth   = 2.5f;
		TextLineStyle.DashSpacing = 1.0f;
		TextLineStyle.DotSpacing  = 1.0f;

		FDrawDebugLineStyle TextResultLineStyle = TextLineStyle;

		FDrawDebugStringSettings StringSettings;
		StringSettings.Height          = 5.f;
		StringSettings.bMonospaced     = true;
		StringSettings.WidthScale      = 1.f;
		StringSettings.HeightScale     = 1.f;
		StringSettings.LineSpacing     = 1.0f;
		StringSettings.CharacterSpacing = 0.0f;
		
		// Text Location
		FRotator TextRotation = DrawOriginRotation;
		FVector TextLocation = DrawOriginLocation + ControllerRotation.RotateVector(FVector(0.f, 80.f, -20.f));
		float SpacingAmount = 5.f;
		
		// LocomotionStatus
		FVector TextLocation_LocomotionStatus = TextLocation;
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurLocomotionStatusStr,TextLocation,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_LocomotionStatus = UDrawDebugLibrary::DrawDebugStringDimensions(CurLocomotionStatusStr,StringSettings);
		TextResultLineStyle.Color = CurLocomotionStatus == ELocomotionStatus::MAX ? FLinearColor::Red : FLinearColor::Green;
		FVector TextLocation_LocomotionStatusReuslt = TextLocation_LocomotionStatus + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_LocomotionStatus.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurLocomotionStatusResultStr,TextLocation_LocomotionStatusReuslt,TextRotation,TextResultLineStyle,false,StringSettings);
		
		// HasPlayerInput
		FVector TextLocation_HasPlayerInput = TextLocation - ControllerRotation.RotateVector(FVector(0.f, 0.f, SpacingAmount * 1.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurPlayerInputStr,TextLocation_HasPlayerInput,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_HasPlayerInput = UDrawDebugLibrary::DrawDebugStringDimensions(CurPlayerInputStr,StringSettings);
		TextResultLineStyle.Color = CurPlayerInput ? FLinearColor::Green : FLinearColor::Red;
		FVector TextLocation_HasPlayerInputResult = TextLocation_HasPlayerInput + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_HasPlayerInput.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurPlayerInputResultStr,TextLocation_HasPlayerInputResult,TextRotation,TextResultLineStyle,false,StringSettings);
		
		// IsRightFoot
		FVector TextLocation_IsRightFoot = TextLocation - ControllerRotation.RotateVector(FVector(0.f, 0.f, SpacingAmount * 2.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurIsRightFootStr,TextLocation_IsRightFoot,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_IsRightFoot = UDrawDebugLibrary::DrawDebugStringDimensions(CurIsRightFootStr,StringSettings);
		TextResultLineStyle.Color = CurIsRightFoot ? FLinearColor::Green : FLinearColor::Red;
		FVector TextLocation_IsRightFootResult = TextLocation_IsRightFoot + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_IsRightFoot.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurIsRightFootResultStr,TextLocation_IsRightFootResult,TextRotation,TextResultLineStyle,false,StringSettings);
		
		// AngleDirection
		FVector TextLocation_AngleDirection = TextLocation - ControllerRotation.RotateVector(FVector(0.f, 0.f, SpacingAmount * 3.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurAngleDirectionStr,TextLocation_AngleDirection,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_AngleDirection = UDrawDebugLibrary::DrawDebugStringDimensions(CurAngleDirectionStr,StringSettings);
		TextResultLineStyle.Color = CurAngleDirection == EAngleDirection::MAX ? FLinearColor::Red : FLinearColor::Green;
		FVector TextLocation_AngleDirectionResult = TextLocation_AngleDirection + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_AngleDirection.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurAngleDirectionResultStr,TextLocation_AngleDirectionResult,TextRotation,TextResultLineStyle,false,StringSettings);
		
		// InputDirection
		FVector TextLocation_InputDirection = TextLocation - ControllerRotation.RotateVector(FVector(0.f, 0.f, SpacingAmount * 4.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurInputDirectionStr,TextLocation_InputDirection,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_InputDirection = UDrawDebugLibrary::DrawDebugStringDimensions(CurInputDirectionStr,StringSettings);
		TextResultLineStyle.Color = CurInputDirection == EInputDirection::MAX ? FLinearColor::Red : FLinearColor::Green;
		FVector TextLocation_InputDirectionResult = TextLocation_InputDirection + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_InputDirection.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurInputDirectionResultStr,TextLocation_InputDirectionResult,TextRotation,TextResultLineStyle,false,StringSettings);
	}

	// ========== 绘制动画库数据 ==========
	// Chooser 和当前动画资源
	if(true)
	{
		// Chooser
		FString CurChooserStr = TEXT("Current Chooser: ");
		FString CurChooserResultStr = TEXT("");

		// AnimAsset
		FString CurAnimAssetStr = TEXT("Current Anim: ");
		FString CurAnimAssetResultStr = TEXT("");
			
		// Locomotion Status & Animation Data
		if (UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent())
		{
			// Find UVMM_GameplayAbility_Locomotion
			TArray<FGameplayAbilitySpec> Specs = ASC->GetActivatableAbilities();
			for (const FGameplayAbilitySpec& Spec : Specs)
			{
				if (Spec.Ability && Spec.Ability->IsA(UVMM_GameplayAbility_Locomotion::StaticClass()))
				{
					if (UVMM_GameplayAbility_Locomotion* LocomotionAbility = Cast<UVMM_GameplayAbility_Locomotion>(Spec.GetPrimaryInstance()))
					{
						FChooserFilterParameters CurChooserFilterParameters = LocomotionAbility->GetCurrentChooserFilterParameter();

						// Chooser
						CurChooserResultStr = FString::Printf(TEXT("%s -> %s"), *CurChooserFilterParameters.ChooserName, *CurChooserFilterParameters.NestedChooserName);
						
						// AnimAsset
						UAnimMontage* AnimAsset = LocomotionAbility->GetLocomotionMontage();
						if (AnimAsset)
						{
							CurAnimAssetResultStr = AnimAsset->GetName();
						}
						
					}
					break;
				}
			}
		}
		
		// 文本：名称 + 角度
		FDrawDebugLineStyle TextLineStyle;
		TextLineStyle.LineType    = EDrawDebugLineType::Solid;
		TextLineStyle.Thickness   = 0.5f;
		TextLineStyle.Color       = FLinearColor::Black;
		TextLineStyle.DashWidth   = 2.5f;
		TextLineStyle.DashSpacing = 1.0f;
		TextLineStyle.DotSpacing  = 1.0f;

		FDrawDebugLineStyle TextResultLineStyle = TextLineStyle;

		FDrawDebugStringSettings StringSettings;
		StringSettings.Height          = 5.f;
		StringSettings.bMonospaced     = true;
		StringSettings.WidthScale      = 1.f;
		StringSettings.HeightScale     = 1.f;
		StringSettings.LineSpacing     = 1.0f;
		StringSettings.CharacterSpacing = 0.0f;
		
		// Text Location
		FRotator TextRotation = DrawOriginRotation;
		FVector TextLocation = DrawOriginLocation + ControllerRotation.RotateVector(FVector(0.f, 80.f, -50.f));
		float SpacingAmount = 5.f;

		// AnimAsset
		FVector TextLocation_AnimAsset = TextLocation;
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurAnimAssetStr,TextLocation_AnimAsset,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_AnimAsset = UDrawDebugLibrary::DrawDebugStringDimensions(CurAnimAssetStr,StringSettings);
		FVector TextLocation_AnimAssetResult = TextLocation_AnimAsset + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_AnimAsset.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurAnimAssetResultStr,TextLocation_AnimAssetResult,TextRotation,TextResultLineStyle,false,StringSettings);
			
		// Chooser
		FVector TextLocation_Chooser = TextLocation - ControllerRotation.RotateVector(FVector(0.f, 0.f, SpacingAmount * 1.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurChooserStr,TextLocation_Chooser,TextRotation,TextLineStyle,false,StringSettings);

		FVector TextDimensionsLocation_Chooser = UDrawDebugLibrary::DrawDebugStringDimensions(CurChooserStr,StringSettings);
		FVector TextLocation_ChooserResult = TextLocation_Chooser + ControllerRotation.RotateVector(FVector(0.f, TextDimensionsLocation_Chooser.X+1.f, 0.f));
		UDrawDebugLibrary::DrawDebugString(DebugDrawer,CurChooserResultStr,TextLocation_ChooserResult,TextRotation,TextResultLineStyle,false,StringSettings);
	}
}

/**
 * 绘制运动曲线图表调试信息
 * 包括：角色速度历史、左右脚速度历史
 */
void UNeonAnimInstance::DrawLocomotionCurvesGraphsDebug()
{
	// 调试开关检查
	if (!CVarVirtualMotionMatching_DrawLocomotionCurvesGraphsDebug.GetValueOnAnyThread())
	{
		return;
	}

	// 角色和移动组件有效性检查
	if (!CharacterOwner || !CharacterOwner->IsLocallyControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ========== 收集角色变换信息 ==========

	// 胶囊体信息
	UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
	if (!CapsuleComp)
	{
		return;
	}

	// 收集角色信息
	const FTransform CapsuleWorldTM = CapsuleComp->GetComponentToWorld();
	const FVector Velocity = CharacterMovementComp->Velocity;
	const float Speed2D = Velocity.Size2D();

	// 控制器信息
	FRotator ControllerRotation = FRotator::ZeroRotator;
	if (AController* Controller = CharacterOwner->GetController())
	{
		ControllerRotation = CharacterOwner->IsLocallyControlled() 
			? Controller->GetControlRotation() 
			: CharacterOwner->GetBaseAimRotation();
	}

	// ========== 计算绘制原点位置 ==========

	// 绘制原点位置
	const FVector DrawOriginLocation = CapsuleWorldTM.GetLocation() + FVector(0.f, 0.f, 80.f);
	const FRotator DrawOriginRotation = FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch);

	// World Drawer：Runtime 实时绘制
	FDebugDrawer WorldDrawer = FDebugDrawer::MakeDebugDrawer(World);
	
	// Visual Logger Drawer：仅记录历史（不实时绘制）
	FDebugDrawer VLogDrawer = FDebugDrawer::MakeVisualLoggerDebugDrawer(
		this, 
		LogNeonVMM, 
		ELogVerbosity::Verbose, 
		false,  // bDrawToScene - 是否同时在场景中执行绘制
		false   // bDrawToSceneWhileRecording - 是否录制时同时也在场景绘制
	);

	// 合并两种 Drawer
	FDebugDrawer DebugDrawer = FDebugDrawer::MakeMergedDebugDrawer({WorldDrawer, VLogDrawer});
	
	// ========== 绘制角色速度图表 ==========
	if (true)
	{
		// 基础图表位置与朝向（放在角色上方）
		const FVector& Offset = FVector(0.0f, 80.0f, 0.0f);
		const FVector Location = DrawOriginLocation + ControllerRotation.RotateVector(Offset);
		const FRotator Rotation = DrawOriginRotation;
		const FVector2D& GraphSize = FVector2D(50.0f, 50.0f);
		const FVector2D& MinValue = FVector2D(0.0f, 0.0f);
		const FVector2D& MaxValue = FVector2D(50.0f, 800.0f);
		const FString& XAxisLabels = TEXT("");
		const FString& YAxisLabels = TEXT("0                800");

		// 更新速度历史
		UDrawDebugLibrary::AddToFloatHistoryArray(CharacterSpeedHistory, Speed2D, 50);

		// 配置曲线参数
		FDrawDebugGraphCurvesLineConfig CurvesLineParam;
		CurvesLineParam.LineName = TEXT("Character Speed");
		CurvesLineParam.LineColor = FLinearColor::Green;
		CurvesLineParam.Values = CharacterSpeedHistory;

		TArray<FDrawDebugGraphCurvesLineConfig> CurvesLineParams;
		CurvesLineParams.Add(CurvesLineParam);
		
		// 调用封装的多线图绘制函数
		UDrawDebugLibrary::DrawMultiLineDebugGraph(
			DebugDrawer,
			Location,
			Rotation,
			GraphSize,
			MinValue,
			MaxValue,
			XAxisLabels,
			YAxisLabels,
			CurvesLineParams
		);
	}

	// ========== 绘制脚部速度图表 ==========
	{
		// 基础图表位置与朝向（放在角色上方）
		const FVector& Offset = FVector(0.0f, 150.0f, 0.0f);
		const FVector Location = DrawOriginLocation + ControllerRotation.RotateVector(Offset);
		const FRotator Rotation = DrawOriginRotation;
		const FVector2D& GraphSize = FVector2D(50.0f, 50.0f);
		const FVector2D& MinValue = FVector2D(0.0f, 0.0f);
		const FVector2D& MaxValue = FVector2D(50.0f, 1500.0f);
		const FString& XAxisLabels = TEXT("");
		const FString& YAxisLabels = TEXT("0                1500");

		// 更新左脚速度历史
		const float LeftFootSpeed = GetCurveValue(TEXT("FootSpeed_L"));
		UDrawDebugLibrary::AddToFloatHistoryArray(CharacterLeftFootSpeedHistory, LeftFootSpeed, 100);

		// 配置左脚曲线参数
		FDrawDebugGraphCurvesLineConfig CurvesLineParam_LeftFoot;
		CurvesLineParam_LeftFoot.LineName = TEXT("FootSpeed_L");
		CurvesLineParam_LeftFoot.LineColor = FLinearColor::Red;
		CurvesLineParam_LeftFoot.Values = CharacterLeftFootSpeedHistory;

		// 更新右脚速度历史
		const float RightFootSpeed = GetCurveValue(TEXT("FootSpeed_R"));
		UDrawDebugLibrary::AddToFloatHistoryArray(CharacterRightFootSpeedHistory, RightFootSpeed, 100);

		// 配置右脚曲线参数
		FDrawDebugGraphCurvesLineConfig CurvesLineParam_RightFoot;
		CurvesLineParam_RightFoot.LineName = TEXT("FootSpeed_R");
		CurvesLineParam_RightFoot.LineColor = FLinearColor::Yellow;
		CurvesLineParam_RightFoot.Values = CharacterRightFootSpeedHistory;

		TArray<FDrawDebugGraphCurvesLineConfig> CurvesLineParams;
		CurvesLineParams.Add(CurvesLineParam_LeftFoot);
		CurvesLineParams.Add(CurvesLineParam_RightFoot);
		
		// 调用封装的多线图绘制函数
		UDrawDebugLibrary::DrawMultiLineDebugGraph(
			DebugDrawer,
			Location,
			Rotation,
			GraphSize,
			MinValue,
			MaxValue,
			XAxisLabels,
			YAxisLabels,
			CurvesLineParams
		);
	}

}

/**
 * 收集绘制调试信息所需的数据
 * 在线程安全的更新函数中调用
 */
void UNeonAnimInstance::CollectDrawDebugData()
{
	// ========== 收集角色位置历史 ==========
	if (CharacterOwner)
	{
		const int32 DrawCount = CVarVirtualMotionMatching_DrawMovementHistoryShapeDebug.GetValueOnAnyThread();
		if (UWorld* World = GetWorld())
		{
			if (DrawCount > 0)
			{
				const float CurrentTime = World->GetTimeSeconds();
				const float CapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				const FVector CurrentLocation = CharacterOwner->GetActorLocation() - FVector(0, 0, CapsuleHalfHeight);

				// 添加新记录
				FCharacterPositionRecord NewRecord;
				NewRecord.Position = CurrentLocation;
				NewRecord.Time = CurrentTime;
				PositionHistory.Add(NewRecord);

				// 清理过旧的记录
				while (PositionHistory.Num() > DrawCount)
				{
					PositionHistory.RemoveAt(0);
				}
			}
			else
			{
				// 禁用时清空历史
				PositionHistory.Empty();
			}
		}
	}

	// ========== 收集跳跃落地运动数据历史 ==========
	if (CharacterOwner && CharacterMovementComp)
	{
		const int32 DrawCount = CVarVirtualMotionMatching_DrawJumpShapeDebug.GetValueOnAnyThread();
		
		if (DrawCount > 0)
		{
			UNeonCharacterMovementComponentBase* MovementComp = CharacterMovementComp;
			const FJumpLandingMotionData& CurrentJumpData = MovementComp->GetJumpLandingMotionData();

			// 只有完整且有效的跳跃数据才会被添加到历史记录
			// 检查条件：
			// 1. 数据标记为有效（bIsValid = true）
			// 2. 同时记录了起跳和落地位置
			// 3. 这不是历史记录中的最后一条数据（防止重复添加）
			if (CurrentJumpData.bIsValid)
			{
				// 防止重复添加同一次跳跃数据（通过比较起跳位置）
				bool bAlreadyRecorded = false;
				if (JumpLandingMotionDataHistory.Num() > 0)
				{
					const FJumpLandingMotionData& LastRecorded = JumpLandingMotionDataHistory.Last();
					// 如果起跳位置几乎相同（误差 < 1cm），认为是同一次跳跃
					if (LastRecorded.JumpStartLocation.Equals(CurrentJumpData.JumpStartLocation, 1.0f))
					{
						bAlreadyRecorded = true;
					}
				}

				// 添加新的完整跳跃记录
				if (!bAlreadyRecorded)
				{
					JumpLandingMotionDataHistory.Add(CurrentJumpData);

					// 限制历史记录数量（最多保留 DrawCount 条，但不超过10条以避免性能问题）
					const int32 MaxHistoryCount = FMath::Min(DrawCount, 10);
					while (JumpLandingMotionDataHistory.Num() > MaxHistoryCount)
					{
						JumpLandingMotionDataHistory.RemoveAt(0); // 移除最旧的记录
					}
				}
			}
		}
		else
		{
			// 调试开关关闭时清空历史
			JumpLandingMotionDataHistory.Empty();
		}
	}
}

/**
 * 绘制跳跃落地角度差调试信息
 *   1. 水平参考箭头（绿色）：起跳点 → 水平方向（代表0度基准线）
 *   2. 实际跳跃箭头（彩色）：起跳点 → 落地点（代表真实跳跃轨迹）
 *   3. 角度弧线（扇形）：两个箭头之间的夹角可视化
 *   4. 角度数值（文本）
 *   5. 水平和垂直分量分解线（直角三角形）
 */
void UNeonAnimInstance::DrawJumpLandingAngleDiffDebug()
{
	// ========== 1. 前置检查 ==========
	
	const int32 DrawCount = CVarVirtualMotionMatching_DrawJumpShapeDebug.GetValueOnAnyThread();
	if (DrawCount <= 0)
	{
		return;
	}

	if (!CharacterOwner || !CharacterMovementComp || !CharacterOwner->IsLocallyControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ========== 2. 检查是否有历史记录可绘制 ==========
	
	if (JumpLandingMotionDataHistory.Num() == 0)
	{
		return; // 没有完整的跳跃记录，跳过绘制
	}

	// ========== 3. 创建调试绘制器 ==========
	
	FDebugDrawer WorldDrawer = FDebugDrawer::MakeDebugDrawer(World);
	FDebugDrawer VLogDrawer = FDebugDrawer::MakeVisualLoggerDebugDrawer(
		this, LogNeonVMM, ELogVerbosity::Verbose, false, false
	);
	FDebugDrawer DebugDrawer = FDebugDrawer::MakeMergedDebugDrawer({WorldDrawer, VLogDrawer});

	// ========== 4. 获取控制器旋转（用于文本朝向） ==========
	
	FRotator ControllerRotation = FRotator::ZeroRotator;
	if (AController* Controller = CharacterOwner->GetController())
	{
		ControllerRotation = CharacterOwner->IsLocallyControlled() 
			? Controller->GetControlRotation() 
			: CharacterOwner->GetBaseAimRotation();
	}

	// ========== 5. 遍历历史记录并绘制 ==========
	// 从最旧的记录开始绘制（越旧的越透明，越新的越清晰）
	
	for (int32 HistoryIndex = 0; HistoryIndex < JumpLandingMotionDataHistory.Num(); ++HistoryIndex)
	{
		const FJumpLandingMotionData& MotionData = JumpLandingMotionDataHistory[HistoryIndex];

		// 跳过无效数据
		if (!MotionData.IsValidForDebugDraw())
		{
			continue;
		}

		// ========== 5.1 解构数据 ==========
		
		const FVector& StartLocation = MotionData.JumpStartLocation;
		const FVector& LandLocation = MotionData.JumpLandLocation;
		const float AngleDifference = MotionData.JumpLandAngleDifference;
		const float HorizontalDistance = MotionData.HorizontalDistance;
		const float VerticalDistance = MotionData.VerticalDisplacement;
		const FVector& HorizontalDelta = MotionData.HorizontalDisplacement;

		// ========== 5.2 计算透明度（越旧越透明）==========
		
		// 如果只有一条记录，AlphaMultiplier 保持 1.0（完全不透明）
		float AlphaMultiplier = 1.0f;
	
		// 只有在有多条记录时才应用透明度渐变
		if (JumpLandingMotionDataHistory.Num() > 1)
		{
			// 计算当前记录在历史中的位置比例 (0.0 = 最旧, 1.0 = 最新)
			const float AgeRatio = static_cast<float>(HistoryIndex) / static_cast<float>(JumpLandingMotionDataHistory.Num() - 1);
		
			// 透明度：最旧=0.2（很透明），最新=1.0（完全不透明）
			AlphaMultiplier = FMath::Lerp(0.2f, 1.0f, AgeRatio);
		}
		
		// ========== 5.3 根据角度差决定颜色（平地=绿色, 上坡=黄色，下坡=红色） ==========
		
		FLinearColor AngleColor = FLinearColor::Green;	// 平地
		if (AngleDifference > 5.f)
		{
			AngleColor = FLinearColor::Yellow; // 上坡
		}
		else if (AngleDifference < -5.f)
		{
			AngleColor = FLinearColor::Red; // 下坡
		}
		
		// 应用透明度
		AngleColor.A = AlphaMultiplier;

		// ========== 5.4 绘制起跳点球体 ==========
		
		{
			FDrawDebugLineStyle SphereLineStyle;
			SphereLineStyle.LineType = EDrawDebugLineType::Solid;
			SphereLineStyle.Thickness = 1.5f;
			SphereLineStyle.Color = FLinearColor::Green;
			SphereLineStyle.Color.A = AlphaMultiplier;

			UDrawDebugLibrary::DrawDebugSphere(
				DebugDrawer,
				StartLocation,
				FRotator::ZeroRotator,
				SphereLineStyle,
				true,  // 深度测试
				5.f,   // 半径
				12     // 细分段数
			);
		}

		// ========== 5.5 绘制水平参考箭头（0度基准线）==========

		// 绿色箭头：起跳点 → 水平方向（投影到地面，代表平地跳跃）
		if (HorizontalDistance > 1.0f)
		{
			// 计算水平方向（即 HorizontalDelta 的方向）
			const FVector HorizontalDir = HorizontalDelta.GetSafeNormal();

			// 水平箭头的终点：起跳点 + 水平方向 * 水平距离
			const FVector HorizontalArrowEnd = StartLocation + HorizontalDir * HorizontalDistance;

			FDrawDebugLineStyle HorizontalArrowLineStyle;
			HorizontalArrowLineStyle.LineType = EDrawDebugLineType::Solid;
			HorizontalArrowLineStyle.Thickness = 1.0f;
			HorizontalArrowLineStyle.Color = FLinearColor::Green;
			HorizontalArrowLineStyle.Color.A = AlphaMultiplier;

			FDrawDebugArrowSettings HorizontalArrowSettings;
			HorizontalArrowSettings.bArrowheadOnStart = false;
			HorizontalArrowSettings.bArrowLineEndsAtStartHead = false;
			HorizontalArrowSettings.ArrowHeadStartSize = 5.f;
			HorizontalArrowSettings.ArrowHeadStartType = EDrawDebugArrowHead::Simple;
			HorizontalArrowSettings.bArrowheadOnEnd = true;
			HorizontalArrowSettings.bArrowLineEndsAtEndHead = true;
			HorizontalArrowSettings.ArrowHeadEndSize = 10.f;
			HorizontalArrowSettings.ArrowHeadEndType = EDrawDebugArrowHead::Triangle;

			UDrawDebugLibrary::DrawDebugArrow(
				DebugDrawer,
				StartLocation,
				HorizontalArrowEnd,
				HorizontalArrowLineStyle,
				false, // 不需要深度测试（总是可见）
				HorizontalArrowSettings
			);
		}

		// ========== 5.6 绘制实际跳跃箭头（起跳点 → 落地点）==========

		// 彩色箭头：颜色根据角度差变化（平地=绿色, 上坡=黄色，下坡=红色）
		{
			FDrawDebugLineStyle JumpArrowLineStyle;
			JumpArrowLineStyle.LineType = EDrawDebugLineType::Solid;
			JumpArrowLineStyle.Thickness = 1.5f;
			JumpArrowLineStyle.Color = AngleColor;

			FDrawDebugArrowSettings JumpArrowSettings;
			JumpArrowSettings.bArrowheadOnStart = false;
			JumpArrowSettings.bArrowLineEndsAtStartHead = false;
			JumpArrowSettings.ArrowHeadStartSize = 5.f;
			JumpArrowSettings.ArrowHeadStartType = EDrawDebugArrowHead::Simple;
			JumpArrowSettings.bArrowheadOnEnd = true;
			JumpArrowSettings.bArrowLineEndsAtEndHead = true;
			JumpArrowSettings.ArrowHeadEndSize = 15.f;
			JumpArrowSettings.ArrowHeadEndType = EDrawDebugArrowHead::Triangle;

			UDrawDebugLibrary::DrawDebugArrow(
				DebugDrawer,
				StartLocation,
				LandLocation,
				JumpArrowLineStyle,
				false, // 不需要深度测试
				JumpArrowSettings
			);
		}

		// ========== 5.7 绘制角度弧线（水平箭头 → 跳跃箭头的夹角）==========
		
		if (HorizontalDistance > 1.0f && FMath::Abs(AngleDifference) > 0.5f)
		{
			// 弧线的圆心：起跳点
			const FVector ArcCenter = StartLocation;

			// 水平箭头方向
			const FVector HorizontalDir = HorizontalDelta.GetSafeNormal();

			// 跳跃箭头方向
			const FVector JumpDir = (LandLocation - StartLocation).GetSafeNormal();

			// 计算两个箭头张成平面的法线，为了定义弧线的平面
			FVector PlaneNormal = FVector::CrossProduct(HorizontalDir, JumpDir).GetSafeNormal();

			// 处理共线情况，平地跳跃时两个方向可能几乎一致
			if (PlaneNormal.IsNearlyZero())
			{
				// 回退到使用重力方向的垂直平面
				PlaneNormal = FVector::CrossProduct(HorizontalDir, FVector::UpVector).GetSafeNormal();
			}

			// 将 XY 平面旋转到垂直平面
			const FVector ArcYAxis = FVector::CrossProduct(PlaneNormal, HorizontalDir).GetSafeNormal();

			// 根据角度符号调整弧线起始旋转
			FRotator ArcRotation;
			if (AngleDifference >= 0.f)
			{
				// 上坡跳跃（正角度）：从水平线开始，向上旋转
				ArcRotation = FRotationMatrix::MakeFromXY(HorizontalDir, ArcYAxis).Rotator();
			}
			else
			{
				// 下坡跳跃（负角度）：从水平线开始，向下旋转
				ArcRotation = FRotationMatrix::MakeFromXY(HorizontalDir, -ArcYAxis).Rotator();
			}

			// 弧线半径：根据跳跃距离自适应
			const float ArcRadius = FMath::Min(HorizontalDistance * 0.4f, 100.f);

			FDrawDebugLineStyle ArcLineStyle;
			ArcLineStyle.LineType = EDrawDebugLineType::Dotted;
			ArcLineStyle.Thickness = 2.0f;
			ArcLineStyle.Color = AngleColor;

			UDrawDebugLibrary::DrawDebugArc(
				DebugDrawer,
				ArcCenter,
				ArcRotation,  // 弧线的旋转方向（弧线平面与箭头平面对齐）
				AngleDifference, // 弧线扫过的角度（即落地角度差）
				ArcLineStyle,
				false,  // 深度测试
				ArcRadius,	// 弧线半径
				50     // 弧线细分段数
			);
		}

		// ========== 5.8 绘制角度数值文本==========

		// 在弧线中点位置绘制角度数值
		if (HorizontalDistance > 1.0f && FMath::Abs(AngleDifference) > 1.0f)
		{
			// 计算弧线中点方向（在弧线平面内，角度为 Angle/2）
			const FVector HorizontalDir = HorizontalDelta.GetSafeNormal();
			const FVector JumpDir = (LandLocation - StartLocation).GetSafeNormal();

			// 弧线半径：根据跳跃距离自适应
			const float ArcRadius = FMath::Min(HorizontalDistance * 0.4f, 100.f);
    
			// 插值得到中点方向
			const FVector MidDir = FMath::Lerp(HorizontalDir, JumpDir, 0.5f).GetSafeNormal();
			const FVector AngleLabelLocation = StartLocation + MidDir * (ArcRadius + 20.f);

			FDrawDebugLineStyle AngleLabelLineStyle;
			AngleLabelLineStyle.Color = AngleColor;
			AngleLabelLineStyle.Thickness = 1.f;

			FDrawDebugStringSettings AngleLabelSettings;
			AngleLabelSettings.Height = 15.f;

			// 根据角度差显示不同的描述
			FString AngleDescription;
			if (AngleDifference > 5.f)
			{
				AngleDescription = TEXT("(Uphill)");
			}
			else if (AngleDifference < -5.f)
			{
				AngleDescription = TEXT("(Downhill )");
			}
			else
			{
				AngleDescription = TEXT("(Flat)");
			}
    	
			const FString TextString = FString::Printf(
				TEXT("Angle(%.1f°) %s"), 
				AngleDifference,
				*AngleDescription
			);

			UDrawDebugLibrary::DrawDebugString(
				DebugDrawer,
				TextString,
				AngleLabelLocation,
				FRotator(ControllerRotation.Roll, ControllerRotation.Yaw + 90.f, ControllerRotation.Pitch),
				AngleLabelLineStyle,
				false,
				AngleLabelSettings
			);
		}

		// ========== 5.9 绘制垂直分量分解线（直角三角形）==========
		
		if (HorizontalDistance > 1.0f && FMath::Abs(VerticalDistance) > 1.0f)
		{
			FDrawDebugLineStyle ComponentLineStyle;
			ComponentLineStyle.LineType = EDrawDebugLineType::Dotted;
			ComponentLineStyle.Thickness = 1.0f;
			ComponentLineStyle.DotSpacing = 2.f;
			ComponentLineStyle.Color = FLinearColor(0.f, 0.5f, 1.f);
			ComponentLineStyle.Color.A = AlphaMultiplier;

			const FVector HorizontalEndPoint = StartLocation + HorizontalDelta;

			// 垂直分量线（深蓝色点线）
			UDrawDebugLibrary::DrawDebugLine(
				DebugDrawer, HorizontalEndPoint, LandLocation, ComponentLineStyle, false
			);
		}
	}
}

/**
 * 主调试绘制控制函数
 * 根据调试开关状态自动切换 Visual Logger 渲染模式
 */
void UNeonAnimInstance::MainControlVisualLoggerRenderMode()
{
	// 检查当前帧是否有任何调试开关开启
	const bool bCurrentFrameAnyDebugEnabled = IsAnyVMMDebugEnabled();

	// 状态变化检测：避免每帧重复设置控制台变量
	if (bCurrentFrameAnyDebugEnabled != bLastFrameAnyDebugEnabled)
	{
		if (bCurrentFrameAnyDebugEnabled)
		{
			// 有调试开关开启 -> 切换到 PausedOnly 模式（避免重叠）
			SetVisualLoggerPausedAndStopOnlyMode();
            
			UE_LOG(LogNeonVMM, Log, TEXT("VMM Debug Enabled -> Visual Logger set to PausedOnly mode"));
		}
		else
		{
			// 所有调试开关关闭 -> 恢复默认 Always 模式
			EnableVisualLoggerRendering();
            
			UE_LOG(LogNeonVMM, Log, TEXT("VMM Debug Disabled -> Visual Logger restored to Always mode"));
		}

		// 更新状态缓存
		bLastFrameAnyDebugEnabled = bCurrentFrameAnyDebugEnabled;
	}
}

/**
 * 检查是否有任何 VMM 调试开关处于开启状态
 */
bool UNeonAnimInstance::IsAnyVMMDebugEnabled() const
{
    // 检查所有调试控制台变量
    const bool bMovementDataEnabled = CVarVirtualMotionMatching_DrawMovementDataShapeDebug.GetValueOnAnyThread();
    const bool bMovementHistoryEnabled = CVarVirtualMotionMatching_DrawMovementHistoryShapeDebug.GetValueOnAnyThread() > 0;
    const bool bLocomotionStatesEnabled = CVarVirtualMotionMatching_DrawLocomotionStatesGraphDebug.GetValueOnAnyThread();
    const bool bLocomotionCurvesEnabled = CVarVirtualMotionMatching_DrawLocomotionCurvesGraphsDebug.GetValueOnAnyThread();
	const bool bJumpAngleDiffEnabled = CVarVirtualMotionMatching_DrawJumpShapeDebug.GetValueOnAnyThread() > 0;

    // 只要有一个开启就返回 true
    return bMovementDataEnabled
		|| bMovementHistoryEnabled
		|| bLocomotionStatesEnabled
		|| bLocomotionCurvesEnabled
		|| bJumpAngleDiffEnabled;
}

/**
 * 设置 Visual Logger 渲染模式（内部实现）
 */
void UNeonAnimInstance::SetVisualLoggerRenderMode(int32 Mode)
{
	// 查找控制台变量（注意：必须与 RewindDebuggerVLog.cpp 中的变量名一致）
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("a.RewindDebugger.VisualLogs.DrawMode")))
	{
		CVar->Set(Mode, ECVF_SetByCode);

		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("Visual Logger的绘制模式设置为：%d"), Mode);
	}
	else
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("找不到控制台变量 a.RewindDebugger.VisualLogs.DrawMode"));
	}
}

/**
 * 启用 Visual Logger 渲染（Always 模式）
 */
void UNeonAnimInstance::EnableVisualLoggerRendering()
{
	SetVisualLoggerRenderMode(0);  // 0 = Always
}

/**
 * 禁用 Visual Logger 渲染
 */
void UNeonAnimInstance::DisableVisualLoggerRendering()
{
	SetVisualLoggerRenderMode(3);  // 3 = Disabled
}

/**
 * 设置为仅暂停/停止后渲染模式
 */
void UNeonAnimInstance::SetVisualLoggerPausedAndStopOnlyMode()
{
	SetVisualLoggerRenderMode(1);  // 1 = PausedOnly
}

#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
#pragma endregion
