// Copyright 2021-2022 yeqing. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "VMM_Types.h"
#include "Interfaces/Interface_BoneReferenceSkeletonProvider.h"
#if WITH_EDITOR
#include "UObject/ObjectSaveContext.h"
#endif // WITH_EDITOR
#include "VMM_LocomotionData.generated.h"

class USkeleton;
class UPhysicsAsset;
class UAnimSequence;
class UBlendSpace;
class UChooserTable;

/**
 * Data asset dedicated to managing animation motion params comes from Virtual Motion Matching
 */
UCLASS(Blueprintable)
class NEONGAME_API UVMM_LocomotionData : public UDataAsset, public IBoneReferenceSkeletonProvider
{
	GENERATED_UCLASS_BODY()

#if 1 // Virtual Animation Skills

protected:

	/*-----------------------------------------------------------------------------
		It comes from the virtual animation skills plug-in.
		Once the two plug-ins need to be combined, we will focus on VAS.
	-----------------------------------------------------------------------------*/

	/** Fast path data name in data manager - Should Register Data Registry */
	UPROPERTY(EditDefaultsOnly, Category = Performance)
	FName DataName;

	/** Fast path data index in data manager */
	UPROPERTY(VisibleAnywhere, Category = Performance)
	uint16 DataIndex;

public:

	/** Set the global data name from global manager */
	void SetDataName(const FName& InDataName) { DataName = InDataName; }

	/** Set the global data index from global manager */
	void SetDataIndex(const uint16 InDataIndex) { DataIndex = InDataIndex; }

	/** Return fast path data name from data manager */
	const FName GetDataName() const;

	/** Return fast path data index from data manager */
	FORCEINLINE const uint16& GetDataIndex() const { return DataIndex; }

#endif // Virtual Animation Skills

#pragma region Chooser

public:
	
	bool CanUseChooserTableLocomotionData() const ;
	
	/** Gait animation in place, we can customize the index, Start, Moving, Stop, Pivot, Jump etc.. */
	UPROPERTY(BlueprintReadWrite, Category = Chooser)
	TObjectPtr <UChooserTable> AnimationChooser;

public:
	
	uint8 GetMovementGaitToGaitAxis(EMovementGait InGait) const;

	EMovementGait GetMovementGaitAxis(const FIntPoint& InGatAxisRange ,ELocomotionStatus InStatus, const bool IsHasMovementInput) const;


#pragma endregion

 
#pragma region Pose Search

public:

	//是否使用组件空间的Transform，适用于没有IK骨骼的骨架
	UPROPERTY(EditAnywhere, Category = PoseSearch)
	bool bUseComponentPoseSearchBones = false;

	UPROPERTY(EditAnywhere, Category = PoseSearch)
	TArray<FBoneReference> PoseSearchBones;

	/** Use pose matching to choose the foot weight curve name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = PoseSearch)
	FName FootWeightCurveName;

	/** Use pose matching to choose the foot position curve name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = PoseSearch)
	FName FootPositionCurveName;

	/** Use pose matching to choose the pose distance curves name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = PoseSearch)
	TMap<float, FName> PoseDistanceCurvesNameMap;

public:

	/** Return the foot weight curve name */
	FORCEINLINE const FName& GetFootWeightCurveName() const { return FootWeightCurveName; }

	/** Return the foot position curve name */
	FORCEINLINE const FName& GetFootPositionCurveName() const { return FootPositionCurveName; }

	/** Return the pose distance curves name map */
	FORCEINLINE const TMap<float, FName>& GetPoseDistanceCurvesNameMap() const { return PoseDistanceCurvesNameMap; }

	/** Set the foot weight curve name */
	FORCEINLINE void SetFootWeightCurveName(const FName& InCurveName) { FootWeightCurveName = InCurveName; }

	/** Set the foot position curve name */
	FORCEINLINE void SetFootPositionCurveName(const FName& InCurveName) { FootPositionCurveName = InCurveName; }

	/** Set the pose distance curves name map */
	FORCEINLINE void SetPoseDistanceCurvesNameMap(const TMap<float, FName>& InCurvesNameMap) { PoseDistanceCurvesNameMap = InCurvesNameMap; }

	/** Set the pose search bones */
	FORCEINLINE void SetPoseSearchBones(const TArray<FBoneReference>& InPoseSearchBones) { PoseSearchBones = InPoseSearchBones; }

#pragma endregion

#if WITH_EDITOR
	virtual void PreSave(FObjectPreSaveContext SaveContext) override;
	/**
	 * This alternate version of PostEditChange is called when properties inside structs are modified.  The property that was actually modified
	 * is located at the tail of the list.  The head of the list of the FStructProperty member variable that contains the property that was modified.
	 */
	virtual void PostEditChangeChainProperty(struct FPropertyChangedChainEvent& InPropertyChangedEvent) override;
#endif // WITH_EDITOR

#pragma region Aim Offset

public:

	/** AimOffset animation asset */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	TObjectPtr<UBlendSpace> AimOffset;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AimOffset)
	TMap<TObjectPtr<class UAnimMontage>, TObjectPtr<class UBlendSpace>> DynamicAimOffsets;

	/** Important bone names for baking */
	UPROPERTY(VisibleDefaultsOnly, Category = AimOffset)
	TArray<FName> PhysicsBonesName;

public:
	/** Enable smooth interpolation for AimOffset (if false, AimOffset will respond immediately) */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableAimOffsetSmoothing = true;
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableAimOffsetQuaternionSmoothing = false;

	/** AimOffset interpolation speed for smooth transitions */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	float AimOffsetInterpSpeed = 20.0f;

	// 如果勾选，将启用开火战斗状态下的专属插值速度
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableCombatAimOffsetSpeed = false;
	
	// 开火战斗状态下的专属插值速度
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableCombatAimOffsetSpeed"))
	float CombatAimOffsetInterpSpeed = 80.0f;

// Head Rotation Range Limits (Default: -80° ~ +80° for both Yaw and Pitch)
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableHeadRotationLimit = true;
	
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableHeadRotationLimit", EditConditionHides))
	float MaxYawAngle = 80.f;
	
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableHeadRotationLimit", EditConditionHides))
	float MinYawAngle = -80.f;
	
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableHeadRotationLimit", EditConditionHides))
	float MaxHeadPitchAngle = 80.f;
	
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableHeadRotationLimit", EditConditionHides))
	float MinHeadPitchAngle = -80.f;

	/** IDLE PlayRate when AO is actively interpolating */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (UIMin = "0.01", UIMax = "1.0"))
	float IdlePlayRateWhenAOActive = 0.1f;

public:

	/** Return the aim offset asset */
	FORCEINLINE UBlendSpace* GetAimOffsetAsset() const { return AimOffset; }

	/** Return the aim offset asset physics bone name */
	FORCEINLINE const TArray<FName>& GetPhysicsBonesName() const { return PhysicsBonesName; }

	/** Set the aim offset asset */
	FORCEINLINE void SetAimOffsetAsset(UBlendSpace* InAimOffset) { AimOffset = InAimOffset; }

	/** Set the physics bone names */
	FORCEINLINE void SetPhysicsBonesName(const TArray<FName>& InPhysicsBonesName) { PhysicsBonesName = InPhysicsBonesName; }

#pragma endregion


#pragma region Transition

public:

	/** The transition animation type will be randomly selected based on this range */
	UPROPERTY(EditDefaultsOnly, Category = Transition)
	FIntPoint ResponseRandomTransitionIndexRange;
	
	UPROPERTY(EditDefaultsOnly, Category = Transition)
	bool bForceDataTransition = false;
	
	UPROPERTY(EditDefaultsOnly, Category = Transition)
	bool bSyncTransitionPos = true;

#pragma endregion


#pragma region TurnInPlace

public:

	/** Defines whether to perform a turn animation in response */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	uint8 bResponseTurnInPlace : 1;
	
	/** Defines whether to perform a turn animation in response */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	uint8 bResponseStopTurnInPlace : 1;


	/** 是否允许起步之前转身,适用于那些没有轴向多方向起步动画的怪物*/
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	uint8 bResponseTurnBeforeMoveStart : 1;

	/** Minimum interval time for responding to turn animations */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	float ResponseTurnInPlaceIntervalTime;
	
	/** Minimum interval time for responding to turn animations */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	float ResponseTurnInPlaceIntervalTimeFromStop = 0.2f;
		
	//允许转身的最小速度
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace)
	float ResponseTurnInPlaceSpeedFromStop = 50.f;

	/** Minimum angle for responsive turn animation */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace,Meta = (DisplayName = "DontResponseTurnInPlaceAngleRange"))
	FVector2D ResponseTurnInPlaceAngleRange;

	/** The turn animation type will be randomly selected based on this range, in units of 10 */
	UPROPERTY(EditDefaultsOnly, Category = TurnInPlace/*, meta = (UIMin = "0", ClampMin = "0")*/)
	FIntPoint ResponseRandomTurnInPlaceIndexRange;

public:

	/** Return the response turn in place animation condition */
	FORCEINLINE const bool CanResponseTurnInPlace() const { return bResponseTurnInPlace; }

	/** Return the response turn in place animation minimum angle */
	FORCEINLINE const FVector2D& GetResponseTurnInPlaceAngleRange() const { return ResponseTurnInPlaceAngleRange; }

	/** Return the response turn in place animation minimum interval time */
	FORCEINLINE const float& GetResponseTurnInPlaceIntervalTime() const { return ResponseTurnInPlaceIntervalTime; }

	/** Set the response turn in place condition */
	FORCEINLINE void SetResponseTurnInPlace(bool bInResponseTurnInPlace) { bResponseTurnInPlace = bInResponseTurnInPlace; }

	/** Set the response turn in place interval time */
	FORCEINLINE void SetResponseTurnInPlaceIntervalTime(float InIntervalTime) { ResponseTurnInPlaceIntervalTime = InIntervalTime; }

	/** Set the response turn in place angle range */
	FORCEINLINE void SetResponseTurnInPlaceAngleRange(const FVector2D& InAngleRange) { ResponseTurnInPlaceAngleRange = InAngleRange; }

#pragma endregion


#pragma region Start

public:

	/** Defines whether to perform a start animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Start)
	uint8 bResponseStartStep : 1;

	/** If true, do not respond when the TurnInPlace end */
	UPROPERTY(EditDefaultsOnly, Category = Start)
	uint8 bResponseStartStepWaitTurn : 1;

	/** If true, do not respond when the foot is locked */
	UPROPERTY(EditDefaultsOnly, Category = Start)
	uint8 bResponseStartStepWaitFootLock : 1;

	//是不是spline move,如果是，轴向起步将不再选择起步动画。
	UPROPERTY(EditDefaultsOnly, Category = Start)
	uint8 bEnableSplineMove : 1;

	/** 起步的时候是否要计算起步的动画位移，保证起步大拐弯的时候，MotionWarping的旋转正确。比如004的run start*/
	UPROPERTY(EditDefaultsOnly, Category = Start)
	uint8 bCalcRootmotionOnStartMotionWarping : 1;



	//** 大角度轴向起步的最小距离,小于这个距离不进行轴向起步，而是使用原地转身*/
	UPROPERTY(EditDefaultsOnly, Category = Start, meta = (EditCondition = "bCalcRootmotionOnStartMotionWarping"))
	float BigAngleRunStartMinDistance  = 1500.f;

	/** Delay time to respond to the turn animation and then respond to the input */
	UPROPERTY(EditDefaultsOnly, Category = Start)
	float ResponseStartAfterTurnTime;

	/** Delay time to respond to the start animation from stop status */
	UPROPERTY(EditDefaultsOnly, Category = Start)
	float ResponseStartAfterStopTime;

	/** Return start animation params from desired data. */
	/*const FLocomotionParams* GetStartParams(EAngleDirection InAngleDirection, ECardinalDirection InDirectionType, const FIntPoint& InGaitAxisRange, int32 InFootIndex = 0) const;*/

	/** Return start animation params from desired data. */
	/*const FLocomotionParams* GetTargetedStartParams(EInputDirection InDirection, const FIntPoint& InGaitAxisRange, int32 InFootIndex = 0) const;*/

public:

	/** Return the response start step animation condition */
	FORCEINLINE const bool CanResponseStartStep() const { return bResponseStartStep; }

	/** Return the response start step animation condition */
	FORCEINLINE const bool CanResponseStartStepWaitTurn() const { return bResponseStartStepWaitTurn; }

	/** Return the response start step animation condition */
	FORCEINLINE const bool CanResponseStartStepWaitFootLock() const { return bResponseStartStepWaitFootLock; }

	/** Return delay time to respond to the turn animation and then respond to the input */
	FORCEINLINE const float& GetResponseStartAfterTurnTime() const { return ResponseStartAfterTurnTime; }

	/** Return delay time to respond to the start animation and then respond to the input */
	FORCEINLINE const float& GetResponseStartAfterStopTime() const { return ResponseStartAfterStopTime; }

#pragma endregion


#pragma region Moving

public:
	
	/** Defines whether to perform a moving arch animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Moving)
	uint8 bUpdateCircle : 1;

	/** Defines whether to perform a moving arch animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Moving)
	uint8 bResponseCircle : 1;

	/** If it is true, we also use moving circle in looking rotation mode */
	UPROPERTY(EditDefaultsOnly, Category = Moving)
	uint8 bResponseCircleInLookingMode : 1;

	/** Defines whether to perform a moving arch animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Moving)
	float ResponseCicleAngle = 30.f;
	
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float UpdateCirclePressedTime = 0.2f;

	//如果不为0才进行emotion timer判断。
	UPROPERTY(EditDefaultsOnly, Category = Emotion)
	FVector2D MovementLoop_Emotion_CoolDownRange;

	//性能优化，防止不配置的Gait，比如走路之类的也进一遍timer，如果需要也可以配上
	UPROPERTY(EditDefaultsOnly, Category = Emotion)
	FGameplayTagContainer EmotionGaidTags;

public:

	/** Return rotation offset alpha from gait axis. */
	const float GetRotationOffsetAlpha(const FGameplayTag& InGait, const ECardinalDirection InDirectionType = ECardinalDirection::Forward) const;

	/** Return movement lean animation blend space from gait axis. */
	UBlendSpace* GetRotationOffsetAsset(const FGameplayTag& InGait, const ECardinalDirection InDirectionType = ECardinalDirection::Forward) const;

public:

	/** Return the response moving arch animation condition */
	FORCEINLINE const bool CanResponseCircle() const { return bResponseCircle; }

	/** Return use moving circle in looking rotation mode condition */
	FORCEINLINE const bool CanbResponseCircleInLookingMode() const { return bResponseCircleInLookingMode; }

	/** Return the response moving arch animation angle */
	FORCEINLINE const float& GetResponseCicleAngle() const { return ResponseCicleAngle; }

public:

	/** Return movement lean animation blend space from gait axis. */
	UBlendSpace* GetSlopeOffsetAsset(const FGameplayTag& InGait) const;

#pragma endregion


#pragma region Pivot

public:

	/** Defines whether to perform a pivot animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	uint8 bResponsePivotStep : 1;
	
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	uint8 bResponsePivotStartStep : 1;

	/** If it is true, we will respond to stop first in the smart pivot, otherwise we will respond to start directly */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	uint8 bResponsePivotStop : 1;
	
	/** If it is true, we will respond to stop first in the smart pivot, otherwise we will respond to start directly */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	bool bCheckPivotRotationAlpha = false;
		
	/** If it is true, we will respond to stop first in the smart pivot, otherwise we will respond to start directly */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	bool bCheckPivotSpeed = false;
			
	/** If it is true, we will respond to stop first in the smart pivot, otherwise we will respond to start directly */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	bool bCheckPivotState = false;

	/** Minimum angle for responding to pivot animations */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotAngle;

	/** Minimum interval for responding to pivot animations */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotIntervalTime = 0.f;

	/** 连续/频繁输入时的允许的最大响应角度阈值（度）,防止连续输入时角度过大使用非预期内折返动画 */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponseContinuousInputMaxAngle = 135.f;

	/** 连续/频繁输入时的最小角度阈值（度）,小于此角度不触发折返 */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponseContinuousInputMinAngle = 70.f;

	/** 连续/频繁输入的最小输入间隔（秒）, 小于此时间间隔不触发折返 */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponseContinuousInputIntervalTime = 0.1f;
	
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	TArray<FLocomotionPivotSection> ResponsePivotIntervalSections;
	
	/** Minimum interval for responding to pivot animations */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotRotationAlpha = 0.8f;

public:
	/** Stop to pivot condition - moving montage weight: MontageWeight >= this */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotAsSpeedAlpha = 0.95f;

	/** Stop to pivot condition - moving montage weight: MontageWeight >= this */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotAsMovingWeightFromStop;

	/** Stop to pivot condition - moving montage blend out time: BlendOutTime <= this */
	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotAsMovingBlendTimeFromStop;

	UPROPERTY(EditDefaultsOnly, Category = Pivot)
	float ResponsePivotAsCircleTime = 0.2f;

public:

	/** Return the response pivot animation condition */
	/*const bool CanResponsePivotStep(const int32 InGaitAxis = INDEX_NONE) const;*/
	const bool CanResponsePivotStep(const FGameplayTag InGait) const;

	/** Return the response pivot stop animation condition */
	FORCEINLINE const bool CanResponsePivotStop() const { return bResponsePivotStop; }

	/** Return the response pivot animation minimum angle */
	FORCEINLINE const float GetResponsePivotAngle() const { return ResponsePivotAngle; }

	/** Return the response pivot animation minimum interval time */
	FORCEINLINE const float GetResponsePivotIntervalTime() const { return ResponsePivotIntervalTime; }

	/** 获取连续输入时的最大响应角度阈值 */
	FORCEINLINE const float GetResponseContinuousInputMaxAngle() const { return ResponseContinuousInputMaxAngle; }

	/** 获取连续输入时的最小角度阈值 */
	FORCEINLINE const float GetResponseContinuousInputMinAngle() const { return ResponseContinuousInputMinAngle; }

	/** 获取连续输入时的时间间隔阈值 */
	FORCEINLINE const float GetResponseContinuousInputIntervalTime() const { return ResponseContinuousInputIntervalTime; }

	/** Return the response pivot animation minimum interval time */
	FORCEINLINE const TArray<FLocomotionPivotSection> GetResponsePivotIntervalSections() const { return ResponsePivotIntervalSections; }

#pragma endregion


#pragma region Stop

public:

	/** 是否允许不在地面也响应ResponseDirection，现在是给MB006使用 */
	UPROPERTY(EditDefaultsOnly, Category = Stop)
	bool bResponseDirectionNotOnGround = false;

	/** Defines whether to perform a stop animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Stop)
	uint8 bResponseStopStep : 1;
		
	/** Defines whether to perform a stop animation in response */
	UPROPERTY(EditDefaultsOnly, Category = Stop)
	bool bResponseDelayStop = false;
		
	/** Minimum interval for responding to pivot animations */
	UPROPERTY(EditDefaultsOnly, Category = Stop)
	float ResponseStopIntervalCurveAlpha = 0.8f;

public:

	/** Return the response pivot animation condition */
	FORCEINLINE const bool CanResponseStopStep() const { return bResponseStopStep; }

#pragma endregion

#pragma region Animation

	/** Base pose animation. */
	UPROPERTY(EditDefaultsOnly, Category = Animation)
	TObjectPtr<UAnimSequence> BasePose;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation, meta = (ForceInlineRow))
	TMap<TObjectPtr<class UAnimMontage>, TObjectPtr<class UAnimSequence>> DynamicBasePoses;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation, meta = (ForceInlineRow))
	TMap<TObjectPtr<class UAnimSequence>, FPronePoseDirectionData> DynamicBasePosesDirection;
	
	/** Base pose animation. */
	UPROPERTY(EditDefaultsOnly, Category = Animation)
	TObjectPtr<UBlendSpace> BasePoseSpace;
	
	/** Animation index set corresponding to each gait can be a gait corresponding to multiple animation types */
	UPROPERTY(EditDefaultsOnly, Category = Animation)
	TArray<FLocomotionGaitAttributesData> GaitAttributesData;
	
	/*
	 * Collect all animation params so that you can quickly get the specified params according to the index
	 * Not displayed in the editor, because it may cause lag
	 */
	UPROPERTY()
	TArray<FLocomotionParams> LocomotionParams;

public:

	// ------------------------------------------ Setter Methods ------------------------------------------ //
	
	/** Set the base pose animation */
	FORCEINLINE void SetBasePose(UAnimSequence* InBasePose) { BasePose = InBasePose; }
	
	/** Set the gait attributes data */
	FORCEINLINE void SetGaitAttributesData(const TArray<FLocomotionGaitAttributesData>& InGaitAttributesData) { GaitAttributesData = InGaitAttributesData; }
	
	// ------------------------------------------ Getter Methods ------------------------------------------ //

	/** Return the base pose animation */
	FORCEINLINE UAnimSequence* GetBasePose() const { return BasePose; }

	/** Return the gait attributes data */
	FORCEINLINE const TArray<FLocomotionGaitAttributesData>& GetGaitAttributesData() const { return GaitAttributesData; }
	
	// ------------------------------------------ Gait ------------------------------------------ //

	/** Return gait attribute data from gait axis */
	const FLocomotionGaitAttributeData* GetGaitAttributeData(const uint8& InGaitAxis, const uint8& InLastGaitAxis) const;

	/** Return gait attributes data from gait axis */
	/*const FLocomotionGaitAttributesData* GetGaitAttributesData(const uint8& InGaitAxis) const;*/
	const FLocomotionGaitAttributesData* GetGaitAttributesData(const FGameplayTag& InGait) const;

#pragma endregion


#pragma region Editor

public: // IBoneReferenceSkeletonProvider
	virtual class USkeleton* GetSkeleton(bool& bInvalidSkeletonIsError, const class IPropertyHandle* PropertyHandle);

#if WITH_EDITORONLY_DATA

	/** Skeleton used by the first animation asset */
	UPROPERTY(EditAnywhere, Category = Editor)
	TObjectPtr<USkeleton> Skeleton;

	/** Physics asset used by the first animation asset */
	UPROPERTY(EditDefaultsOnly, Category = Editor)
	TObjectPtr<UPhysicsAsset> PhysicsAsset;

#endif

#if WITH_EDITOR
public:

#endif // WITH_EDITOR
#pragma endregion
};
