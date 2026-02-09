// Copyright 2021-2022 yeqing. All Rights Reserved.

#pragma once

#include "AlphaBlend.h"
#include "Animation/Skeleton.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimationAsset.h"
#include "HAL/IConsoleManager.h"
#include "StructUtils/InstancedStruct.h"
#include "VMM_Types.generated.h"

class UBlendSpace;
class UAnimMontage;
class UAnimSequenceBase;
class UVMM_LocomotionData;
class UChooserTable;
class UAnimInstance;

DECLARE_LOG_CATEGORY_EXTERN(LogVirtualMotionMatching, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_CoreLogic, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_START, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_MOVING, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_CIRCLE, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_STOP, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_GAITTRANSITION, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_PIVOT, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_TRANSITION, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_TURNINPLACE, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_IDLEBREAKS, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogVMM_JUMP, Log, All);
DECLARE_STATS_GROUP(TEXT("Virtual Motion Matching"), STATGROUP_VirtualMotionMatching, STATCAT_Advanced);
#define LOCOMOTION_WARPTARGET_NAME "Locomotion"
#define JUMPTARGET_WARPTARGET_NAME "JumpTarget"
//#define LOCOMOTION_SLOT_NAME "LowerBodySlot"
static TAutoConsoleVariable<bool> CVarVMM_EnableRootMotion(TEXT("a.VMM.Character.Enable"), true, TEXT(""));
static TAutoConsoleVariable<bool> CVar_EnableMontageStateMachine(TEXT("a.VMM.EnableMontageStateMachine"), false, TEXT(""));
static TAutoConsoleVariable<bool> CVarVMM_EnableDebugDraw(TEXT("a.VMM.EnableDebugDraw"), false, TEXT(" Enable Debug Log. "));

/** Types of Motion Matching curve tools */
UENUM()
enum class EMotionCurveType : uint8
{
	Speed,
	SpeedAlpha,
	ForwardMovement,
	ForwardMovementAlpha,
	RightMovement,
	RightMovementAlpha,
	UpMovement,
	UpMovementAlpha,
	TranslationAlpha,
	PitchRotation,
	PitchRotationAlpha,
	YawRotation,
	YawRotationAlpha,
	RollRotation,
	RollRotationAlpha,
	RotationAlpha,
	MAX UMETA(Hidden)
};

/** An enumeration for the different methods of transitioning between animations in motion matching */
UENUM(BlueprintType)
enum class EVirtualTransitionMethod : uint8
{
	None,
	Blend,
	Inertialization
};

UENUM(BlueprintType)
enum class EInputDirection : uint8
{
	Forward,
	ForwardLeft,
	ForwardRight,
	Left,
	Right,
	Backward,
	BackwardLeft,
	BackwardRight,
	MAX UMETA(Hidden)
};

/** Types of virtual motion cardinal direction */
UENUM(BlueprintType)
enum class ECardinalDirection : uint8
{
	Forward,
	Backward,
	Left,
	Right,
	MAX UMETA(Hidden)
};

/** Types of virtual motion angle direction */
UENUM(BlueprintType)
enum class EAngleDirection : uint8
{
	ForwardLF,
	ForwardRF,
	ForwardLeft,
	ForwardRight,
	Left,
	Right,
	BackwardLeft,
	BackwardRight,
	BackwardLF,
	BackwardRF,
	MAX UMETA(Hidden)
};

/** Types of rotation mode **/
UENUM(BlueprintType)
enum class ECharacterRotationMode : uint8
{
	Pivotal,
	Targeted,
	MAX UMETA(Hidden)
};

/** Types of virtual motion matching status */
UENUM(BlueprintType)
enum class ELocomotionStatus : uint8
{
	STOP		UMETA(DisplayName = "Stop"),
	START		UMETA(DisplayName = "Start"),
	MOVING	    UMETA(DisplayName = "Moving"),
	CIRCLE	    UMETA(DisplayName = "Circle"),
	GAITTRANSITION		UMETA(DisplayName = "Gait Transition"),
	PIVOT		UMETA(DisplayName = "Pivot"),
	TRANSITION		UMETA(DisplayName = "Transition"),
	TURNINPLACE		UMETA(DisplayName = "Turn InPlace"),
	JUMPSTART		UMETA(DisplayName = "Jump Start"),
	JUMPFALLING	    UMETA(DisplayName = "Jump Falling"),
	JUMPPREDICTLAND		UMETA(DisplayName = "Jump Predict Land"),
	JUMPLAND		UMETA(DisplayName = "Jump Land"),
	JUMPMOBILELAND		UMETA(DisplayName = "Jump Mobile Land"),
	IDLEBREAKS		UMETA(DisplayName = "Idle Breaks"),
	MAX		UMETA(Hidden),
};

/** Types of virtual motion stop section */
UENUM(BlueprintType)
enum class ELocomotionStopSection : uint8
{
	Normal,
	Immediate,
	MAX UMETA(Hidden)
};

/** Types of virtual motion Movement Gait section */
UENUM(BlueprintType)
enum class EMovementGait : uint8
{
	Walk,
	Run,
	Sprint,
	Idle,
	MAX UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EGaitTransitionType : uint8
{
	ToWalk,
	ToRun,
	ToSprint,
	MAX UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EIDleState : uint8
{
	IdleLoop,
	IdleBreak,
	MAX UMETA(Hidden)
};


UENUM(BlueprintType)
enum class ELocomotionDataChangedType : uint8
{
	FromStanceChanged,
	FromRotationModeChanged,
	FromWeaponChanged,
	MAX UMETA(Hidden)
};

USTRUCT(BlueprintType)
struct FPronePoseDirectionRange
{
	GENERATED_USTRUCT_BODY()
	
	/** Display the montage slot data text */
	UPROPERTY(EditAnywhere, Category = "Montage Params")
	TArray<FFloatRange> Angles;
	
	FPronePoseDirectionRange()
	{
		
	}
};

USTRUCT(BlueprintType)
struct FPronePoseDirectionData
{
	GENERATED_USTRUCT_BODY()
	
	/** Display the montage slot data text */
	UPROPERTY(EditAnywhere, Category = "Montage Params")
	TMap<EInputDirection, FPronePoseDirectionRange> PoseDirectionMap;
	
	FPronePoseDirectionData()
	{
		for (int32 Index = 0; Index < static_cast<int32>(EInputDirection::MAX); Index++)
		{
			PoseDirectionMap.Add(static_cast<EInputDirection>(Index)).Angles.Add(FFloatRange::Inclusive(0.f, 0.f));
		}
	}
};

#if 1 // Virtual Animation Skills
/** Struct of animation asset montages slot data */
USTRUCT(BlueprintType)
struct FSkillMontageSlotData
{
	GENERATED_USTRUCT_BODY()
	
	/** Display the montage slot data text */
	UPROPERTY(EditAnywhere, Category = "Montage Params")
	FText DisplayText;

	/** Slots name used by the current montages */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage Params")
	TArray<FName> SlotsName;

	FSkillMontageSlotData()
	{
		SlotsName.AddUnique(FAnimSlotGroup::DefaultSlotName);
	}
};

/** Structure for animation data in the VirtualAnimationSkill. */
USTRUCT(BlueprintType)
struct FAnimSkillParams
{
	GENERATED_USTRUCT_BODY()
	
	/** Represents the global index for this parameter, through which we will do quick queries */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Settings)
	int32 Index;

	/** Flag the animation is looping asset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	uint8 bLooping : 1;

	/** The animation sequence asset to play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UAnimSequenceBase> Asset;

	/** The animation sequence asset to play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UAnimMontage> Montage;

	/** Sync group settings for this player.  Sync groups keep related animations with different lengths synchronized. */
	UPROPERTY(EditDefaultsOnly, Category = Settings)
	FAnimationGroupReference SyncGroup;

	/** Animation initialize play rate */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float PlayRate;

	/** Animation initialize play start position */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float StartPosition;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FVector2D TimeRange = FVector2D(0.f, -1.f);

	/** Animation meta play start position, It can be used as any dynamic jump to data, such as a short emergency stop jump */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TArray<float> MetaStartPosition;

	/** Animation montage blend out trigger time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float BlendOutTriggerTime;

	/** Animation asset blend in data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FAlphaBlend BlendIn;

	/** Animation asset blend out data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FAlphaBlend BlendOut;

	/** Animation montage slots name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TArray<FName> MontageSlotsName;

	/** Animation rotation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Data)
	FRotator AnimatedRotation;

public:

	/** Return the animation params is valid */
	FORCEINLINE bool IsValid() const { return IsValidIndex() && IsValidAsset(); }

	/** Return the params index is valid */
	FORCEINLINE bool IsValidIndex() const { return Index != INDEX_NONE; }

	/** Return the animation asset is valid */
	FORCEINLINE bool IsValidAsset() const { return Asset != NULL || Montage != NULL; }

	/** Return the animation asset has rotation value */
	FORCEINLINE bool HasRotation() const { return AnimatedRotation != FRotator::ZeroRotator; }

	FORCEINLINE UAnimSequenceBase* GetAsset() const { return Asset; }

	void SetParamsIndex(int32 InIndex) { Index = InIndex; }

	void DeepCopyStruct(const FAnimSkillParams& Other)
	{
		// 
		Index = Other.Index;
		Asset = Other.Asset;
		Montage = Other.Montage;

		// 
		PlayRate = Other.PlayRate;
		bLooping = Other.bLooping;
		StartPosition = Other.StartPosition;
		MetaStartPosition = Other.MetaStartPosition;
		AnimatedRotation = Other.AnimatedRotation;

		// 
		SyncGroup = Other.SyncGroup;
		MontageSlotsName = Other.MontageSlotsName;
		BlendOutTriggerTime = Other.BlendOutTriggerTime;
		BlendIn = Other.BlendIn;
		BlendOut = Other.BlendOut;
	}

	FAnimSkillParams()
		: Index(INDEX_NONE)
		, bLooping(false)
		, Asset(nullptr)
		, Montage(nullptr)
		, PlayRate(1.0f)
		, StartPosition(0.f)
		, BlendOutTriggerTime(-1.f)
		, AnimatedRotation(ForceInitToZero)
	{
		BlendIn.SetBlendTime(0.2f);
		BlendIn.SetBlendOption(EAlphaBlendOption::HermiteCubic);
		BlendOut.SetBlendTime(0.2f);
		BlendOut.SetBlendOption(EAlphaBlendOption::HermiteCubic);
	}
};

/** Struct of animation skill params group data */
USTRUCT()
struct FVirtualSkillParamsGroup
{
	GENERATED_USTRUCT_BODY()

	/** Animation skill data index */
	UPROPERTY()
	TObjectPtr<const class UVMM_LocomotionData> DataAsset;

	UPROPERTY()
	TObjectPtr<UChooserTable> ChooserTable;

	/** Animation skill params index */
	UPROPERTY()
	int32 ParamsIndex;

public:

	/** Return the skill params in the group */
	const FAnimSkillParams* GetSkillParams() const;

	FVirtualSkillParamsGroup()
		: ParamsIndex(INDEX_NONE)
	{}
	FVirtualSkillParamsGroup(const UVMM_LocomotionData* InDataAsset, const int32 InParamsIndex)
		: DataAsset(InDataAsset)
		//, ChooserTable(InDataAsset->AnimationChooser)
		, ParamsIndex(InParamsIndex)
	{}

	FVirtualSkillParamsGroup(UChooserTable* InChooserTable, const int32 InParamsIndex)
	: ChooserTable(InChooserTable)
	, ParamsIndex(InParamsIndex)
	{}

	
	bool operator==(const FVirtualSkillParamsGroup& InOther) const
	{
		if (ChooserTable)
		{
			return ChooserTable == InOther.ChooserTable && ParamsIndex == InOther.ParamsIndex;
		}
		return DataAsset == InOther.DataAsset && ParamsIndex == InOther.ParamsIndex;
	}
};

#endif // Virtual Animation Skills

UENUM()
enum class ELocomotionParamType : uint8
{
	None,
	Jump,
	// 其他类型...
};

USTRUCT(BlueprintType)
struct FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom")
	FName ParamName;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom")
	ELocomotionParamType ParamType;

	virtual ~FLocomotionCustomParamBase() = default;
	FLocomotionCustomParamBase()
		: ParamName(NAME_None)
		, ParamType(ELocomotionParamType::None)
	{}

	virtual void Notify(UAnimInstance* AnimInstance) const {}
};

USTRUCT(BlueprintType)
struct FJumpMotionAnalysis
{
	GENERATED_USTRUCT_BODY()

	/** 竖直位移开始的时间 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float PreLaunchEndTime = 0.f;

	/** 竖直位移达到最高点的时间 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float LaunchEndTime = 0.f;

	/** 竖直位移开始接近地面的时间 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float FallingEndTime = 0.f;

	/** 动画总时长 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float TotalDuration = 0.f;
	
	FJumpMotionAnalysis() = default;
};

USTRUCT(BlueprintType)
struct FLocomotionJumpParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	FJumpMotionAnalysis JumpAnalysis;
    
	static ELocomotionParamType StaticParamType() { return ELocomotionParamType::Jump; }
    
	FLocomotionJumpParam()
	{
		ParamType = ELocomotionParamType::Jump;
		ParamName = TEXT("Jump");
	}
};

USTRUCT(BlueprintType)
struct FSetCurveValueParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TMap<FName, float> CurveValues;

	FSetCurveValueParam()
	{
		ParamName = TEXT("SetCurveValue");
	}
	virtual void Notify(UAnimInstance* AnimInstance) const override;
};

USTRUCT(BlueprintType)
struct FClearActivateInputDirectionParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()

	FClearActivateInputDirectionParam()
	{
		ParamName = TEXT("ClearActivateInputDirection");
	}
};

USTRUCT(BlueprintType)
struct FLerpAnimWeightParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float AnimLayerWeight;

	FLerpAnimWeightParam() : AnimLayerWeight(0.f)
	{
		ParamName = TEXT("LerpAnimWeight");
	}

	virtual void Notify(UAnimInstance* AnimInstance) const override;
};

USTRUCT(BlueprintType)
struct FSetCustomPoseParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<class UAnimSequence> CustomBasePose;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<class UBlendSpace> CustomAimOffset;
	
	FSetCustomPoseParam()
	: CustomBasePose(nullptr)
	, CustomAimOffset(nullptr)
	{
		ParamName = TEXT("SetCustomPose");
	}

	virtual void Notify(UAnimInstance* AnimInstance) const override;
};

USTRUCT(BlueprintType)
struct FAddGameplayTagsParam : public FLocomotionCustomParamBase
{
	GENERATED_USTRUCT_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	FGameplayTagContainer Tags;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float RemoveTime;

	FAddGameplayTagsParam()
	{
		RemoveTime = 0.f;
		ParamName = TEXT("AddGameplayTags");
	}
	virtual void Notify(UAnimInstance* AnimInstance) const override;
};

/** Struct of locomotion animation data */
USTRUCT(BlueprintType)
struct FLocomotionParams : public FAnimSkillParams
{
	GENERATED_USTRUCT_BODY()

	// ------------------------------------------ Static Data ------------------------------------------ //
	
	/** 运动状态 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	ELocomotionStatus LocomotionStatus;

	/* 姿势查询：提供查询的范围。如果保持为空则不进行姿势查询。*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TArray<FFloatRange> SearchRanges;

	/* 姿势查询：提供一个姿势作为查询特征使用*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UAnimSequence> SearchAsset;

	/* 自定义参数*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom Parameters", meta = (ExcludeBaseStruct, BaseStruct = "/Script/NeonGame.LocomotionCustomParamBase"))
	TArray<FInstancedStruct> CustomParams;

	template<typename T>
	T* GetCustomParam()
	{
		for(FInstancedStruct& Param : CustomParams)
		{
			if(FLocomotionCustomParamBase* BaseParam = Param.GetMutablePtr<FLocomotionCustomParamBase>())
			{
				if(BaseParam->ParamType == T::StaticParamType())
				{
					return Param.GetMutablePtr<T>();
				}
			}
		}
		return nullptr;
	}

	template<typename T>
	const T* GetCustomParam() const
	{
		for(const FInstancedStruct& Param : CustomParams)
		{
			if(const FLocomotionCustomParamBase* BaseParam = Param.GetPtr<FLocomotionCustomParamBase>())
			{
				if(BaseParam->ParamType == T::StaticParamType())
				{
					return Param.GetPtr<T>();
				}
			}
		}
		return nullptr;
	}
	
	template<typename T>
	const T* GetCustomParamPtr() const
	{
		for(const FInstancedStruct& Param : CustomParams)
		{
			if(const T* BaseParam = Param.GetPtr<T>())
			{
				return BaseParam;
			}
		}
		return nullptr;
	}
	
	FLocomotionParams()
		: LocomotionStatus(ELocomotionStatus::MAX)
	{
		MontageSlotsName.AddUnique(FAnimSlotGroup::DefaultSlotName);
		SearchRanges.Add(FFloatRange(FFloatRangeBound::Inclusive(0.f), FFloatRangeBound::Inclusive(0.2f)));
	}

	UAnimSequence* GetSearchAsset() const;
};

/** Struct of locomotion transition animations data */
USTRUCT(BlueprintType)
struct FLocomotionTransitionAnims
{
	GENERATED_USTRUCT_BODY()

	/** If true, then it only allows full body animations to be played, no need to use it as an upper body layer during movement etc. */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bPlayInUpperLayer : 1;

	/** Transition animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	float BlendOutTriggerTimeInUpperLayer;

	/** Transition animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FAlphaBlend BlendOutInUpperLayer;

	/** Transition animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionParams> MultiParams;

	FLocomotionTransitionAnims()
		: bPlayInUpperLayer(true)
		, BlendOutTriggerTimeInUpperLayer(-1.f)
	{
		BlendOutInUpperLayer.SetBlendTime(0.4f);
		BlendOutInUpperLayer.SetBlendOption(EAlphaBlendOption::HermiteCubic);
	}
};

/** Struct of locomotion jump animations data */
USTRUCT(BlueprintType)
struct FLocomotionJumpAnims
{
	GENERATED_USTRUCT_BODY()

	/** Jump start animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FLocomotionParams JumpStart;

	/** Jump falling animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionParams> JumpFallings;

	/** Jump land animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FLocomotionParams JumpLand;

	/** Jump mobile land animation params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FLocomotionParams JumpMobileLand;

	FLocomotionJumpAnims()
	{}
};

/** Struct of locomotion gait animations data */
USTRUCT(BlueprintType)
struct FLocomotionGaitAnims
{
	GENERATED_USTRUCT_BODY()

	/** Description for the current gait animations */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FName Tag;

	/** Movement circle incremental angle */
	UPROPERTY(EditDefaultsOnly, Category = Data, meta = (UIMin = "0.0", ClampMin = "0.0"))
	TArray<float> CircleIncrementalAngles;

	/** Movement circle incremental angle */
	UPROPERTY(EditDefaultsOnly, Category = Data, meta = (UIMin = "0.0", ClampMin = "0.0", UIMax = "1.0", ClampMax = "1.0"))
	TArray<float> RotationOffsetAlpha;

	/** Movement rotation offset animations blend space asset as cardinal direction */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<TObjectPtr<UBlendSpace>> RotationOffsetAnims;

	/** Idle animation params index range in global params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FIntPoint IdleAnimsIndicesRange;

	/** Turn animation type will be randomly selected based on this range, in units of 10 */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FIntPoint TurnAnimsIndicesRange;

	/** Movement start animations, 0 - 9 is forward start animation, 10 - 12 is other cardinal direction */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionParams> StartAnims;

	/** Movement loop animations, cardinal direction * (moving + left arch + right arch) */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionParams> MovingAnims;

	/** Movement pivot animations, 0 - 9 is forward pivot animation, 10 - 12 is other cardinal direction */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionParams> PivotAnims;

	/** Movement stop animations, cardinal direction * (left foot + right foot) */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<ELocomotionStopSection, FLocomotionParams> StopAnims_LF;
		
	/** Movement stop animations, cardinal direction * (left foot + right foot) */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<ELocomotionStopSection, FLocomotionParams> StopAnims_RF;
	
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> TargetedStartAnims_LF;
	
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> TargetedStartAnims_RF;
			
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> TargetetMovingAnims;
				
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> TargetetStopAnims_LF;
					
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> TargetetStopAnims_RF;
		
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToWalkAnims_LF;
						
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToWalkAnims_RF;
				
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToRunAnims_LF;
								
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToRunAnims_RF;
								
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToSprintAnims_LF;
	
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TMap<EInputDirection, FLocomotionParams> ToSprintAnims_RF;
	
	/** Movement jump animations */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionJumpAnims> JumpAnims;

	FLocomotionGaitAnims()
		: Tag(NAME_None)
		, IdleAnimsIndicesRange(INDEX_NONE)
		, TurnAnimsIndicesRange(INDEX_NONE)
	{
		CircleIncrementalAngles.Init(3.f, 5);
		RotationOffsetAnims.AddDefaulted();

		for (int32 Index = 0; Index < int32(EInputDirection::MAX); Index++)
		{
			TargetedStartAnims_LF.Add(EInputDirection(Index));
			TargetedStartAnims_RF.Add(EInputDirection(Index));
			TargetetMovingAnims.Add(EInputDirection(Index));
			TargetetStopAnims_LF.Add(EInputDirection(Index));
			TargetetStopAnims_RF.Add(EInputDirection(Index));
			ToWalkAnims_LF.Add(EInputDirection(Index));
			ToWalkAnims_RF.Add(EInputDirection(Index));
			ToRunAnims_LF.Add(EInputDirection(Index));
			ToRunAnims_RF.Add(EInputDirection(Index));
			ToSprintAnims_LF.Add(EInputDirection(Index));
			ToSprintAnims_RF.Add(EInputDirection(Index));
		}

		for (int32 Index = 0; Index < int32(ELocomotionStopSection::MAX); Index++)
		{
			StopAnims_LF.Add(ELocomotionStopSection(Index));
			StopAnims_RF.Add(ELocomotionStopSection(Index));
		}
	}
};

/** Struct of locomotion gait attribute animations data */
USTRUCT(BlueprintType)
struct FLocomotionGaitAttributeData
{
	GENERATED_USTRUCT_BODY()

	/** Description for the current gait animations */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FName Tag;

	/**  */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponseMovementStartInUp : 1;

	/**  */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponseMovementStartInDown : 1;

	/**  */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponseMovementStopInUp : 1;

	/**  */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponseMovementStopInDown : 1;

	/** Current gait axis to other gait axis skill params */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FLocomotionParams GaitChangedParams;

	FLocomotionGaitAttributeData()
		: Tag(NAME_None)
		, bResponseMovementStartInUp(false)
		, bResponseMovementStartInDown(false)
		, bResponseMovementStopInUp(false)
		, bResponseMovementStopInDown(false)
	{}
};

/** Struct of locomotion gait attributes animations data */
USTRUCT(BlueprintType)
struct FLocomotionGaitAttributesData
{
	GENERATED_USTRUCT_BODY()

	/** Description for the current gait animations */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FName Tag;

	/** Description for the current gait animations */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FGameplayTag Gait;

	/** Response pivot in gait axis */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponsePivot : 1;

	/** Why? */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bIgnorePoseMatchingByPivot : 1;

	/** Response transition stop in gait axis */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	uint8 bResponseTransitionStop : 1;

	/** The animation type will be randomly selected based on this range */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FIntPoint RandomIndexRange;

	/** We will randomize the playback magnification of the animation during initialization */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FVector2D RandomRateRange;

	/** The turn animation type will be randomly selected based on this range, in units of 10 */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	FIntPoint RandomTurnInPlaceIndexRange;

	/** Gait axis to other gait axis attribute data */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<FLocomotionGaitAttributeData> AttributesData;

	/** Whether to ignore the specified movement direction, it will be an invalid asset */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<ECardinalDirection> IgnoreCarinalDirections;

	/** Movement circle incremental angle */
	UPROPERTY(EditDefaultsOnly, Category = Data, meta = (UIMin = "0.0", ClampMin = "0.0", UIMax = "1.0", ClampMax = "1.0"))
	TArray<float> RotationOffsetAlpha;

	/** Movement rotation offset animations blend space asset as cardinal direction */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<TObjectPtr<UBlendSpace>> RotationOffsetAnims;
	
	/** Movement rotation offset animations blend space asset as cardinal direction */
	UPROPERTY(EditDefaultsOnly, Category = Data)
	TArray<TObjectPtr<UBlendSpace>> SlopeOffsetAnims;

	FLocomotionGaitAttributesData()
		: bResponsePivot(true)
		, bIgnorePoseMatchingByPivot(false)
		, bResponseTransitionStop(true)
		, RandomIndexRange(0)
		, RandomRateRange(FVector2D::ZeroVector)
		, RandomTurnInPlaceIndexRange(INDEX_NONE)
	{
		RotationOffsetAnims.AddDefaulted();
		SlopeOffsetAnims.AddDefaulted();
	}
};

/** Struct of locomotion animations style data */
USTRUCT(BlueprintType)
struct FLocomotionAnimData
{
	GENERATED_USTRUCT_BODY()

	/* TagQuery */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Config)
	FGameplayTagQuery TagQuery;

	/** Animation state locomotion data asset, Stand,Crouch,Prone - Relaxed etc. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Config)
	TObjectPtr<UChooserTable> AnimTable;

	/** Animation state locomotion data asset, Stand,Crouch,Prone - Aim etc. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Config)
	TObjectPtr<UVMM_LocomotionData> AnimConfig;
	

	FLocomotionAnimData()
	: AnimTable(nullptr)
	, AnimConfig(nullptr)
	{}
};


/** Struct of locomotion animations style data */
USTRUCT(BlueprintType)
struct FMotionAnimDataset : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()

#if WITH_EDITORONLY_DATA
	/** Description of the current animation type. */
	UPROPERTY(EditDefaultsOnly, Category = Editor)
	FText Description;
#endif // WITH_EDITORONLY_DATA

	/** Animation state locomotion data asset, Stand,Crouch,Prone - Aim etc. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Config, meta = (ForceInlineRow))
	TArray<FLocomotionAnimData> LocomotionAnimDataset;
	
	FMotionAnimDataset()
	{}
};

/**
 *  It comes from the virtual animation skills plug-in.
 *  Once the two plug-ins need to be combined, we will focus on VAS.
 *	It comes from the virtual animation skills plug-in.
 *  Once the two plug-ins need to be combined, we will focus on VAS.
 *  Data about animation skill montages that is replicated to simulated clients
 */
USTRUCT()
struct FLocomotionMontageReplicatedInfo
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	uint32 LocalID;

	/** AnimMontage ref */
	UPROPERTY(NotReplicated)
	TObjectPtr<class UAnimMontage> AnimMontage;

	/** Animation skill data index, It will search the skill data asset in the global manager */
	UPROPERTY()
	TObjectPtr<const class UVMM_LocomotionData> DataAsset;

	UPROPERTY()
	TObjectPtr<const UChooserTable> ChooserTable;
	
	/** Animation skill params index, It will search the skill data asset in the global manager */
	UPROPERTY()
	uint8 ParamsIndex;

	/** Play Rate */
	UPROPERTY()
	float PlayRate;

	/** Montage position */
	UPROPERTY()
	float Position;

	/** Montage current blend time */
	UPROPERTY()
	float BlendTime;

	/** NextSectionID */
	UPROPERTY()
	uint8 NextSectionID;
	
	/** Stops PlayRate from replicating to save bandwidth. PlayRate will be assumed to be 1.f. */
	UPROPERTY()
	uint8 bRepPlayRate : 1;

	/** flag indicating we should serialize the position or the current section id */
	UPROPERTY()
	uint8 bRepPosition : 1;

	/** Bit set when montage has been stopped. */
	UPROPERTY()
	uint8 IsStopped : 1;

	/** Bit flipped every time a new Montage is played. To trigger replication when the same montage is played again. */
	UPROPERTY()
	uint8 ForcePlayBit : 1;

	/** Stops montage position from replicating at all to save bandwidth */
	UPROPERTY()
	uint8 SkipPositionCorrection : 1;
	
	UPROPERTY()
	uint8 IgnoreMotionBlend : 1;

	UPROPERTY()
	uint8 TargetMovementMode;  
	
	// TEST
	UPROPERTY()
	TObjectPtr<const class UVMM_LocomotionData> FutureDataAsset;
	
public:

	FLocomotionMontageReplicatedInfo()
		: LocalID(0)
		, AnimMontage(nullptr)
		, DataAsset(nullptr)
		, ChooserTable(nullptr)
		, ParamsIndex(0)
		, PlayRate(1)
		, Position(0.f)
		, BlendTime(-1.f)
		, NextSectionID(0)
		, bRepPlayRate(false)
		, bRepPosition(false)
		, IsStopped(false)
		, ForcePlayBit(0)
		, SkipPositionCorrection(false)
		, IgnoreMotionBlend(false)
		, TargetMovementMode(MOVE_None)
		, FutureDataAsset(nullptr)
	{}

	const FLocomotionParams* GetLocomotionParams() const;

	FString ToString() const;

	bool operator==(const FLocomotionMontageReplicatedInfo& InOther) const
	{
		/*if (ChooserTable)
		{
			return ChooserTable == InOther.ChooserTable && ParamsIndex == InOther.ParamsIndex;
		}*/
		return InOther.DataAsset == DataAsset && InOther.ParamsIndex == ParamsIndex;
	}
};

/** Landing Types **/
UENUM(BlueprintType)
enum class ELandingType : uint8
{
	LightLanding   UMETA(DisplayName = "Light Landing"),
	MediumLanding  UMETA(DisplayName = "Medium Landing"),
	HeavyLanding   UMETA(DisplayName = "Heavy Landing"),
	MAX UMETA(Hidden)
};

/** Struct of locomotion gait animations data */
USTRUCT(BlueprintType)
struct FChooserFilterParameters
{
	GENERATED_USTRUCT_BODY()
	
	/** Represents the global index for this parameter, through which we will do quick queries */
	/*UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Settings)
	EMovementGait MovementGait;*/

	/** Locomotion status */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ELocomotionStatus LocomotionStatus;

	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	ECharacterRotationMode RotationMode;*/

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer OwnerTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer RotationMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer Stance;
	
	/** Represents the global index for this parameter, through which we will do quick queries */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Settings)
	FGameplayTagContainer Gait;
	
	/** Locomotion cardinal direction */
	/*UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ECardinalDirection CardinalDirection;*/

	/** Locomotion cardinal direction */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EAngleDirection AngleDirection;

	/** Locomotion cardinal direction */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EInputDirection InputDirection;

	// 当前仅用于匍匐起身的动画方向
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EInputDirection AnimatedDirection;

	/** Locomotion cardinal direction */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ELocomotionStopSection StopSection;

	/*UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EGaitTransitionType GaitTransition;*/

	/** Represents the global index for this parameter, through which we will do quick queries */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Settings)
	FGameplayTagContainer GaitTransition;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bHasMovementInput;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsRightFoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsBreak;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer PivotSection;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer InjuredSeveredLimb;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	ELandingType LandingType;

	UPROPERTY()
	TObjectPtr<UObject> Owner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float FocalAngle;

	UPROPERTY()
	FString ChooserName;

	UPROPERTY()
	FString NestedChooserName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float JumpLandAngleDifference;

	FChooserFilterParameters()
		: LocomotionStatus(ELocomotionStatus::MAX)
		  , AngleDirection(EAngleDirection::MAX)
		  , InputDirection(EInputDirection::MAX)
		  , AnimatedDirection(EInputDirection::Forward)
	      , StopSection(ELocomotionStopSection::MAX)
		  , bHasMovementInput(false)
		  , bIsRightFoot(false)
		  , bIsBreak(false)
		  , LandingType(ELandingType::MAX)
		  , Owner(nullptr)
		  , FocalAngle(0.f)
		  , JumpLandAngleDifference(0.f)
	{
	}
};

/** Struct of locomotion gait animations data */
USTRUCT(BlueprintType)
struct FChooserFootPositionSelection
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	bool bIsAssignPostion;

	UPROPERTY()
	int32 FootIndex;

	FChooserFootPositionSelection()
		: bIsAssignPostion(false)
		, FootIndex(0)
	{
	}

	FChooserFootPositionSelection(bool InIsAssignPosition, int32 InFootIndex)
		: bIsAssignPostion(InIsAssignPosition)
		, FootIndex(InFootIndex)
	{
	}
};

/** Struct of locomotion gait animations data */
USTRUCT(BlueprintType)
struct FLocomotionPivotSection
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Settings)
	FGameplayTag GaitTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Settings)
	FGameplayTag PivotSectionTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Settings)
	float PivotSectionTime;

	FLocomotionPivotSection()
		: PivotSectionTime(0.f)
	{
	}
	
};

struct FJumpMotionSample
{
	float Time;
	float VerticalDisplacement;
};

UENUM(BlueprintType)
enum class EJumpStage : uint8
{
	// 起跳前
	PreJump    UMETA(DisplayName = "PreJump"),
    
	// 上升阶段
	Rising       UMETA(DisplayName = "Rising"),
    
	// 下降阶段
	Falling      UMETA(DisplayName = "Falling"),
    
	// 落地及以后的阶段
	Landed       UMETA(DisplayName = "Landed"),

	MAX         UMETA(Hidden)
};

/**
 * 跳跃落地运动数据结构体
 * 用于存储跳跃过程中的关键物理运动信息（位置、位移、角度等）
 * 主要用途：
 *   1. 记录跳跃运动轨迹的核心数据
 *   2. 用于后续的动画选择逻辑（如根据落地角度选择不同落地动画）
 *   3. 供调试绘制系统读取和可视化
 */
USTRUCT(BlueprintType)
struct FJumpLandingMotionData
{
	GENERATED_USTRUCT_BODY()
	
	/** 起跳位置（世界坐标） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	FVector JumpStartLocation = FVector::ZeroVector;

	/** 落地位置（世界坐标） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	FVector JumpLandLocation = FVector::ZeroVector;
	
	/** 总位移向量（落地点 - 起跳点） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	FVector TotalDisplacement = FVector::ZeroVector;

	/** 水平位移向量（投影到重力平面） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	FVector HorizontalDisplacement = FVector::ZeroVector;

	/** 水平位移距离（cm，区分原地跳还是带距离的跳跃） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	float HorizontalDistance = 0.f;

	/** 垂直位移距离（cm，正值=上升，负值=下降） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	float VerticalDisplacement = 0.f;
	
	/** 
	 * 落地角度差（度数）
	 * 正值：落地点高于起跳点（上坡跳跃）
	 * 负值：落地点低于起跳点（下坡跳跃）
	 * 0值：平地跳跃
	 * 用途：选择合适的斜坡落地动画（上坡落地/下坡落地）
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	float JumpLandAngleDifference = 0.f;
	
	/** 是否已经记录了起跳位置 */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	bool bHasRecordedJumpStartLocation = false;
	
	/** 是否已经记录了落地位置 */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	bool bHasRecordedJumpLandLocation = false;
	
	/** 数据是否有效（是否已完成完整跳跃周期：起跳→落地） */
	UPROPERTY(BlueprintReadOnly, Category = "Jump Motion")
	bool bIsValid = false;
	
	/** 重置所有数据到初始状态 */
	void Reset()
	{
		JumpStartLocation = FVector::ZeroVector;
		JumpLandLocation = FVector::ZeroVector;
		TotalDisplacement = FVector::ZeroVector;
		HorizontalDisplacement = FVector::ZeroVector;
		HorizontalDistance = 0.f;
		VerticalDisplacement = 0.f;
		JumpLandAngleDifference = 0.f;
		bHasRecordedJumpStartLocation = false;
		bHasRecordedJumpLandLocation = false;
		bIsValid = false;
	}

	/** 
	 * 检查数据是否有效且可用于动画选择
	 * @return true 如果数据完整且水平距离足够大（> 1cm）
	 */
	bool IsValidForAnimation() const
	{
		return bIsValid && HorizontalDistance > 1.0f;
	}

	/**
	 * 检查数据是否有效且可用于调试绘制
	 * @return true 如果数据完整（不要求水平距离，垂直起跳也能绘制）
	 */
	bool IsValidForDebugDraw() const
	{
		return bIsValid;
	}

	/** 构造函数 */
	FJumpLandingMotionData() = default;
};