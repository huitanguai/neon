// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NeonAnimationDefine.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/BlendSpace.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "Animation/AimOffsetBlendSpace1D.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Animation/BoneReference.h"
#include "Animation/NeonCharacterAnimDataAsset.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Player/NeonPlayerTypeDefine.h"
#include "Character/NeonCharacterDefines.h"
#include "RootMotion/VMM_Types.h"
#include "RootMotion/VMM_AnimInstance.h"

#include "NeonAnimInstance.generated.h"

struct FDebugDrawer;

/**
 * UNeonAnimInstance
 *
 *	The base game animation instance class used by this project.
 */
UCLASS(Config = Game)
class UNeonAnimInstance : public UVMM_AnimInstance
{
	GENERATED_BODY()

public:

	UNeonAnimInstance(const FObjectInitializer& ObjectInitializer);

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaTime) override;
	virtual void NativePostEvaluateAnimation() override;
	virtual bool UseMovingUpperLayer() override;

protected:
	UPROPERTY()
	TObjectPtr<class ALyraCharacter> OwnerPawn = nullptr;
public:
#pragma region [NeonAnimState]

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	bool bUseMontageStateMachine = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State", Transient)
	bool bHasMovementInput = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	bool bIsAiming = false;

	//return weapon point left hand should grab
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FVector GetWeaponGrabLocation(bool& IsFound) const;

	/** Return desired input angle direction. Example: Start, Pivot */
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	EAngleDirection GetInputDirection() const;
	
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool IsRightFoot() const;
				
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool IsAiming() const;
			
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool IsWalking() const;
			
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool IsRunning() const;
				
	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool IsSprinting() const;

	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool MovementStateIsProne() const;

	UFUNCTION(BlueprintPure, Category = "State", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool MovementStateIsDive() const;

#pragma endregion [NeonAnimState]


#pragma region [NeonOverlay]

	virtual void SetLocomotionData(const UVMM_LocomotionData* InData) override;

	virtual void OnWeaponChanged(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance) override;

	
	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Hand_L_BoneName = TEXT("hand_l");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Hand_Gun_BoneName = TEXT("ItemR");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Hand_R_BoneName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Spine_BoneName = TEXT("spine_05");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Future_Hand_L_Offset_CachedKey = TEXT("ik_hand_l_Future_Offset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Previous_Hand_L_Offset_CachedKey = TEXT("ik_hand_l_Previous_Offset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Final_Hand_L_Offset_CachedKey = TEXT("ik_hand_l_Final_Offset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Future_Gun_Offset_CachedKey = TEXT("ik_hand_gun_Future_Offset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Previous_Gun_Offset_CachedKey = TEXT("ik_hand_gun_Previous_Offset");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FName Overlay_Final_Gun_Offset_CachedKey = TEXT("ik_hand_gun_Final_Offset");
	//FTransform Future_Overlay_IK_Hand_L_Offset;
	//FTransform Previous_Overlay_IK_Hand_L_Offset;

	//平行于POSE下的枪械位置，用于过滤掉呼吸、移动造成的准心抖动
	UPROPERTY(BlueprintReadOnly,Category = "Overlay")
	FVector OverlayLookAtPoint = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly,Category = "Overlay")
	float OverlayLookAtAlpha = 0;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	const FTransform GetFuture_Overlay_IK_Hand_L_Offset() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	const FTransform GetPrevious_Overlay_IK_Hand_L_Offset() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FVector GetPreviousRightHandIKoOffsetTranslation() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FRotator GetPreviousRightHandIKoOffsetRotator() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FVector GetFutureRightHandIKoOffsetTranslation() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FRotator GetFutureRightHandIKoOffsetRotator() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	float GetPreviousOverlayLookAtWeight() const;
	
	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	float GetFutureOverlayLookAtWeight() const;

#pragma endregion [Neon]


#pragma region [NeonFootIK]

public:
	
	UFUNCTION(BlueprintPure, Category = "FootIK", Meta = (BlueprintProtected, BlueprintThreadSafe))
	bool GetAllowEnableFootIK() const;
	
#pragma endregion [NeonFootIK]

#pragma region [GunBallisticLogic]
protected:
	FRotator GunBallisticRotation = FRotator::ZeroRotator;
	FRotator GunBreathRotation = FRotator::ZeroRotator;
	FVector GunBallisticTranslation = FVector::ZeroVector;
	FVector GunBreathTranslation = FVector::ZeroVector;

	FRotator GunSwayRollRotation = FRotator::ZeroRotator;
	 
public:
	UFUNCTION(BlueprintPure, Category = "RealGun|GunBallisticLogic", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FRotator GetGunBallisticRotation() const;
	void SetGunBallisticRotation(const FRotator& InRotator);
	
	UFUNCTION(BlueprintPure, Category = "RealGun|GunBallisticLogic", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FVector GetGunBallisticTranslation() const;
	void SetGunBallisticTranslation(const FVector& InVector);


	
	UFUNCTION(BlueprintPure, Category = "RealGun|GunBreath", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FRotator GetGunBreathRotation() const;
	void SetGunBreathRotation(const FRotator& InRotator);
	
	UFUNCTION(BlueprintPure, Category = "RealGun|GunBreath", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FVector GetGunBreathTranslation() const;
	void SetGunBreathTranslation(const FVector& InVector);

	UFUNCTION(BlueprintPure, Category = "RealGun|GunSway", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FRotator GetGunSwayRollRotation() const;
	void SetGunSwayRollRotation(const FRotator& InRotator);

	UFUNCTION(BlueprintPure, Category = "RealGun", Meta = (BlueprintProtected, BlueprintThreadSafe))
	float GetLookAtClamp() const;

	UFUNCTION(BlueprintPure, Category = "RealGun", Meta = (BlueprintProtected, BlueprintThreadSafe))
	FVector GetLookAtPivotOffset() const;
#pragma endregion [GunBallisticLogic]

#pragma region [Lookat&AO]

	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	FVector LookAtPoint ;

	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	FVector LookAtPointFixedByMuzzle;


	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	FQuat LookAtTargetRotateFixed;

	
	FQuat CharacterAddtiveRotation;

	/** 延迟跟随的LookAt点（用于计算AO，产生滞后感） */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	FVector DelayedLookAtPoint;

	bool bEnableLookAt;

	/** Track previous frame's LookAt state to detect state changes */
	bool bPreviousEnableLookAt;

	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	float GunHoldAlpha;
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	float GunHoldAlphaTarget;

	/** Correct LookAt point to prevent weapon clipping and abnormal situations */
	FVector CorrectLookAtPoint(const FVector& InLookAtPoint, const FVector& CameraLocation, const FVector& CameraDirection, float TraceDistance);

	/** Calculate eye rotation based on camera and LookAt target */
	FRotator CalculateEyeRotation(const FRotator& CameraRotation,float DeltaSeconds);
	
	void LookAtTrace(float InDeltaSeconds);

	//这个函数放在这里主要是因为这个值会受具体的动画表现影响，例如骨骼的旋转方向、AO朝向等
	void GunHoldAlphaTick(float InDeltaSeconds);

	/** Calculate view rotation */
	virtual void CalculateViewRotation(const float InDeltaSeconds, bool bForceUpdate = false) override;

	/** Apply AO interpolation based on current state (quaternion smoothing, ADS, or default) */
	void ApplyAOInterpolation(const FRotator& TargetEyeRotation, float DeltaSeconds, float BaseSmoothSpeed);

	/** Update dynamic idle playrate based on AO activity and firing state */
	void UpdateDynamicIdlePlayRate(float DeltaSeconds);

	/** Get weapon AO socket location with fallback priority: WeaponAOSocketName -> WeaponMuzzleSocketName -> ItemR hand socket */
	FVector GetAOSocketLocation() const;
#pragma endregion [Lookat&AO]
	
#pragma region DebugDraws
public:

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	void MainDebugDrawsFunctions();
	
	void DrawMovementDataShapeDebug();
	
	void DrawMovementHistoryShapeDebug();

	void DrawLocomotionStatesGraphDebug();

	void DrawLocomotionCurvesGraphsDebug();

	void CollectDrawDebugData();

	/**
	 * 绘制跳跃落地角度差调试信息
	 * 包括：起跳点、落地点、角度差弧线、角度数值文本
	 */
	void DrawJumpLandingAngleDiffDebug();
#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	
protected:

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	/** 角色位置历史记录（用于绘制移动轨迹） */
	struct FCharacterPositionRecord
	{
		FVector Position;
		float Time;
	};
	
	TArray<FCharacterPositionRecord> PositionHistory;

	/** 角色速度历史数据（用于绘制速度曲线图表） */
	TArray<float> CharacterSpeedHistory;
	TArray<float> CharacterLeftFootSpeedHistory;
	TArray<float> CharacterRightFootSpeedHistory;
	
	// 存储最近N次完整的跳跃运动数据（起跳、落地、角度差等）
	TArray<FJumpLandingMotionData> JumpLandingMotionDataHistory;

	// 绘制图表整体大小偏移
	float DrawGraphGlobalOffsetScale = 1.f;

	// 绘制图表整体水平和垂直偏移
	FVector DrawGraphGlobalOffsetLocation = FVector::ZeroVector;
#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	
protected:
	/**
	 * 主调试绘制控制函数
	 * 根据调试开关状态自动切换 Visual Logger 渲染模式
	 */
	void MainControlVisualLoggerRenderMode();

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	/**
	 * 检查是否有任何 VMM 调试开关处于开启状态
	 * @return true 表示至少有一个调试开关开启
	 */
	bool IsAnyVMMDebugEnabled() const;
	/** 启用 Visual Logger 渲染 */

	/**
	 * 设置 Visual Logger 渲染模式
	 * @param Mode - 渲染模式 (0=Always, 1=PausedOnly, 2=RuntimeOnly, 3=Disabled)
	 */
	void SetVisualLoggerRenderMode(int32 Mode);

	/**
	 * 启用 Visual Logger 渲染
	 */
	void EnableVisualLoggerRendering();
    
	/**
	 * 禁用 Visual Logger 渲染
	 */
	void DisableVisualLoggerRendering();
    
	/**
	 * 设置为仅暂停时渲染模式
	 */
	void SetVisualLoggerPausedAndStopOnlyMode();
	
	/** 上一帧的调试开关状态（用于检测变化） */
	bool bLastFrameAnyDebugEnabled = false;

#endif // !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	
#pragma endregion


protected:
	UPROPERTY(BlueprintReadOnly)
	bool bIsRagdoll;

	UPROPERTY(BlueprintReadOnly)
	float FlailPlayRate;

	TWeakObjectPtr<UNeonHeroHitComponent> HitComponent;
};