// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Animation/BoneReference.h"
#include "Components/PrimitiveComponent.h"
#include "UObject/ObjectPtr.h"
#include "NeonAnimationDefine.generated.h"

UENUM(BlueprintType)
enum class ECharacterPoseType :uint8
{
	ECharPose_Stand UMETA(DisplayName = "站"),
	ECharPose_Crouch UMETA(DisplayName = "蹲"),
	ECharPose_SingleStand UMETA(DisplayName = "单手站"),
	ECharPose_SingleCrouch UMETA(DisplayName = "单手蹲"),
	ECharPose_Max UMETA(DisplayName = "无") //Max 255
};

UENUM(BlueprintType)
enum class ECharacterAnimType :uint8
{
	ECharAnim_Move = 0 UMETA(DisplayName = "移动"),
	ECharAnim_Aim = 1 UMETA(DisplayName = "瞄准"),

	ECharAnim_ToStand = 2 UMETA(DisplayName = "到站"),
	// 其他姿势到站
	ECharAnim_ToCrouch = 3 UMETA(DisplayName = "到蹲"),
	// 其他姿势到蹲

	ECharAnim_Hurt = 4 UMETA(DisplayName = "受击"),

	ECharAnim_Reload = 5 UMETA(DisplayName = "完整换弹"),
	// 换弹
	ECharAnim_TacticsReload = 6 UMETA(DisplayName = "战术换弹"),
	ECharAnim_Fire_Single = 7 UMETA(DisplayName = "武器开火单"),
	// 开火单发
	ECharAnim_Fire_Scope = 8 UMETA(DisplayName = "武器开镜开火"),
	ECharAnim_PullingPlug = 9 UMETA(DisplayName = "拉栓"),
	ECharAnim_PutUpWeapon = 10 UMETA(DisplayName = "上枪"),
	ECharAnim_PutDownWeapon = 11 UMETA(DisplayName = "下枪"),
	ECharAnim_PickWeapon = 12 UMETA(DisplayName = "初次拾取武器"),
	ECharAnim_ForegripAnim = 13 UMETA(DisplayName = "握把"),
	ECharAnim_WeaponIdle = 14 UMETA(DisplayName = "持枪休闲"),

	ECharAnim_Turn_L = 15 UMETA(DisplayName = "转身左"),
	ECharAnim_Turn_R = 16 UMETA(DisplayName = "转身右"),

	ECharAnim_Shovel = 17 UMETA(DisplayName = "滑铲"),

	ECharAnim_Climb = 18 UMETA(DisplayName = "攀爬"),
	ECharAnim_Hang = 19 UMETA(DisplayName = "悬挂"),
	ECharAnim_Vault = 20 UMETA(DisplayName = "悬挂上墙"),

	ECharAnim_AIM_Move = 21 UMETA(DisplayName = "瞄准下移动"),

	ECharAnim_ADSON_MTG = 22 UMETA(DisplayName = "MTG启用ADS"),
	ECharAnim_ADSOFF_MTG = 23 UMETA(DisplayName = "MTG取消ADS"),
	ECharAnim_Sprint_BS = 24 UMETA(DisplayName = "BS冲刺"),
	ECharAnim_Breathe_SEQ = 25 UMETA(DisplayName = "SEQ呼吸"),
	ECharAnim_Death_MTG = 26 UMETA(DisplayName = "MTG死亡"),

	ECharAnim_NormalMoveBack_BS = 27 UMETA(DisplayName = "BS常规后退移动"),
	ECharAnim_AimMoveBack_BS = 28 UMETA(DisplayName = "BS机瞄后退移动"),
	ECharAnim_Frisk_SEQ = 29 UMETA(DisplayName = "搜身"),

	//射击模式切换(自动/收束开)
	ECharAnim_ShootType_Automatic = 30 UMETA(DisplayName = "射击模式切换(自动)"),
	//射击模式切换(单发/收束关)
	ECharAnim_ShootType_Single = 31 UMETA(DisplayName = "射击模式切换(单发)"),
	ECharAnim_ShootType_Multiple = 32 UMETA(DisplayName = "射击模式切换(连发)"),

	ECharAnim_Skill_LeftHand = 33 UMETA(DisplayName = "左手技能"),
	ECharAnim_Skill_RightHand = 34 UMETA(DisplayName = "右手技能"),
	ECharAnim_Skill_BothHands = 35 UMETA(DisplayName = "双手技能"),

	ECharAnim_Rescue_Other = 36 UMETA(DisplayName = "抢救他人"),
	ECharAnim_Rescue_Self = 37 UMETA(DisplayName = "自救"),
	ECharAnim_Rescue_BeRescue = 38 UMETA(DisplayName = "被抢救"),

	ECharAnim_Slide_Start = 39 UMETA(DisplayName = "滑铲开始"),
	ECharAnim_Slide_Loop = 40 UMETA(DisplayName = "滑铲循环"),
	ECharAnim_Slide_End = 41 UMETA(DisplayName = "滑铲结束"),
	ECharAnim_Slide_Aim = 42 UMETA(DisplayName = "滑铲时瞄准"),

	ECharAnim_Pick_Banner = 43 UMETA(DisplayName = "拾取队友Banner"),

	ECharAnim_ADS_LeftShield = 44 UMETA(DisplayName = "ADS左手持盾"),
	ECharAnim_ADS_BreatheAdd = 45 UMETA(DisplayName = "ADS呼吸叠加"),

	ECharAnim_FoldGun = 46 UMETA(DisplayName = "顶墙收枪"),

	ECharAnim_EquipAttachment = 47 UMETA(DisplayName = "装备附件"),

	ECharAnim_SprintPutOnWeapon = 48 UMETA(DisplayName = "奔跑掏枪"),
	ECharAnim_SprintPutOffWeapon = 49 UMETA(DisplayName = "奔跑收枪"),

	ECharAnim_SingleRightHandGun = 50 UMETA(DisplayName = "单手持枪单帧"),
	ECharAnim_SwitchGun = 51 UMETA(DisplayName = "切换枪"),
	ECharAnim_ToSingleBothHand = 52 UMETA(DisplayName = "到单或双手"),

	ECharAnim_GoUpZipline = 53 UMETA(DisplayName = "上滑索"),
	ECharAnim_LoopZipline = 54 UMETA(DisplayName = "循环滑索"),
	ECharAnim_GoDownZipline = 55 UMETA(DisplayName = "下滑索"),

	ECharAnim_WeaponCharge = 56 UMETA(DisplayName = "武器充能"),

	ECharAnim_Fire_Auto = 57 UMETA(DisplayName = "自动开火"),
	ECharAnim_Fire_Burst = 58 UMETA(DisplayName = "连发开火"),
	ECharAnim_ADS_Fire_Auto = 59 UMETA(DisplayName = "开镜自动开火"),
	ECharAnim_ADS_Fire_Burst = 60 UMETA(DisplayName = "开镜连发开火"),

	ECharAnim_UnEquipToUnArm = 61 UMETA(DisplayName = "收枪到空手"),
	ECharAnim_PreFire = 62 UMETA(DisplayName = "开火蓄能"),

	ECharAnim_OrientationWarpingMove_BS = 63 UMETA(DisplayName = "Orientation Warping移动BS"),

	ECharAnim_FakeUnEquipHeirloom = 64 UMETA(DisplayName = "空手收传家宝"),
	ECharAnim_OrientationWarpingMoveWhenADS = 65 UMETA(DisplayName = "ADS时的Orientation Warping移动BS"),
	ECharAnim_PutUpProps = 66 UMETA(DisplayName = "掏出道具"),
	ECharAnim_PutDownProps = 67 UMETA(DisplayName = "收起道具"),

	ECharAnim_SkillAo = 68 UMETA(DisplayName = "SkillAo"),
	ECharAnim_SkillBs = 69 UMETA(DisplayName = "SkillBs"),
	ECharAnim_SkillSeq = 70 UMETA(DisplayName = "SkillSeq"),
	ECharAnim_GroundSlideStart = 71 UMETA(DisplayName = "地面滑铲开始"),

	ECharAnim_Display1 = 72 UMETA(DisplayName = "展示动作1"),
	ECharAnim_AimPullingPlug = 73 UMETA(DisplayName = "开镜拉栓"),
	ECharAnim_SniperPullingPlug = 74 UMETA(DisplayName = "开狙击镜拉栓"),
	ECharAnim_Display2 = 75 UMETA(DisplayName = "展示动作2"),

	ECharAnim_EnterSprint = 76 UMETA(DisplayName = "进入疾跑"),
	//AnimSequence
	ECharAnim_KeepSprintPose = 77 UMETA(DisplayName = "保持疾跑姿势"),
	//AnimSequence
	ECharAnim_LeaveSprintInStand = 78 UMETA(DisplayName = "退出疾跑(站)"),
	//AnimSequence
	ECharAnim_LeaveSprintInSlide = 79 UMETA(DisplayName = "退出疾跑(滑铲)"),
	//AnimSequence
	ECharAnim_EnterZiplineWeapon = 80 UMETA(DisplayName = "手持武器进入滑索"),
	//AnimSequence
	ECharAnim_KeepZiplineWeaponPose = 81 UMETA(DisplayName = "手持武器保持滑索姿势"),
	//AnimSequence
	ECharAnim_LeaveZiplineWeapon = 82 UMETA(DisplayName = "手持武器离开滑索"),
	//AnimSequence
	ECharAnim_MovingUpBodyOverlay = 83 UMETA(DisplayName = "移动中上半身覆盖BS"),
	//BlendSpace

	ECharAnim_MeleeAttackBack = 84 UMETA(DisplayName = "近战攻击回正montage"),
	//Montage
	ECharAnim_SprintMeleeAttackBack = 85 UMETA(DisplayName = "奔跑近战攻击回正montage"),
	//Montage

	// ***  Add Common Pose Key Begin   ***
	// ***  考虑到资源管理&统一性, 特殊common类型也配置在基础表里, 对于一些不区分姿势的模块, 节省槽位所有合并姿势操作				 ***
	// ***  站: 倒下启, 蹲: 倒下向前, 单手站: 倒下向后                      ***
	ECharAnim_DownMove = 86 UMETA(DisplayName = "倒下移动&Idle"),

	// ***  站: 胸口打药Idle, 蹲: 胸口打药Add,							     ***
	ECharAnim_TakeMedicineBaseOrAdd = 87 UMETA(DisplayName = "胸口打药Idle"),

	// ***  站: 带护盾倒下Idle, 蹲: 带护盾倒下向前, 单手站: 带护盾倒下向后, 单手蹲: 带护盾倒下BS      ***
	ECharAnim_DownProtectBaseMoveOrIdle = 88 UMETA(DisplayName = "带护盾倒下移动&Idle"),

	// ***  站: 手枪类型AA, 蹲: 步枪类型AA       ***
	ECharAnim_HoldGunAimAddive = 89 UMETA(DisplayName = "ADSAimAdd"),

	ECharAnim_ZipLineV_Addtive = 90 UMETA(DisplayName = "滑索垂直Add"),

	// ***  站: 投掷物Base, 蹲: 投掷物Add      ***
	ECharAnim_GrenadeBaseOrAdd = 91 UMETA(DisplayName = "投掷物Base"),

	ECharAnim_SlideStartHoldWeapon = 92 UMETA(DisplayName = "持武器滑铲开启"),

	// ***  站: 空手悬挂启,  蹲: Rifle		***
	ECharAnim_ClimbHangingStart = 93 UMETA(DisplayName = "悬挂启"),

	// ***  站: 空手FaillingFwd,  蹲: Pistol,		单手站: Rifle       ***
	ECharAnim_JumpFaillingFwd = 94 UMETA(DisplayName = "Falling向前"),

	// ***  站: 空手SlidingSprintStart,  蹲: 手枪,		单手站: 步枪       ***
	ECharAnim_Sliding_SprintStart = 95 UMETA(DisplayName = "滑铲sprint启"),
	// ***  站: 空手SlidingFallingStart, 蹲: 步枪						   ***
	ECharAnim_Sliding_FallingStart = 96 UMETA(DisplayName = "滑铲FallingStart"),
	ECharAnim_Sliding_FallingLoop = 97 UMETA(DisplayName = "滑铲FallingLoop"),

	// ***  站: 受击左腿, 蹲: 受击右腿, 单手站: 受击头部 ***
	ECharAnim_HitLLOrRLOrHead = 98 UMETA(DisplayName = "受击具体部位"),

	// ***  站: 无武器的IDLE, 蹲: 持武器的IDLE  ***
	ECharAnim_BeginnerGuideIdle = 99 UMETA(DisplayName = "新手引导Idle"),

	ECharAnim_ClimbMoveLoop = 100 UMETA(DisplayName = "攀爬Loop"),

	// ***  站: 空手悬挂End, 蹲: 持武器悬挂End ***
	ECharAnim_HangingEnd = 101 UMETA(DisplayName = "悬挂End"),
	ECharAnim_LeftHandPickup = 102 UMETA(DisplayName = "左手拾取"),
	ECharAnim_FullBodyPickup = 103 UMETA(DisplayName = "全身拾取"),
	ECharAnim_Autonomous_ADSON_MTG = 104 UMETA(DisplayName = "主端MTG启用ADS"),
	ECharAnim_Autonomous_ADSON_MTG_Sprint = 105 UMETA(DisplayName = "主端MTG启用ADS疾跑"),
	ECharAnim_DestoryWeaponToUnArm = 106 UMETA(DisplayName = "丢枪到空手"),
	// 开火单发有倍镜
	ECharAnim_Fire_Scope_Optical = 107 UMETA(DisplayName = "武器开倍镜开火"),

	// *** Add Common Pose Key End ***

	ECharAnim_Max UMETA(DisplayName = "无") //Max 255
};

UENUM(BlueprintType)
enum class ECharacterJumpType :uint8
{
	ECharJump_ADSForward UMETA(DisplayName = "ADS跳跃"),
	ECharJump_Forward UMETA(DisplayName = "前跳"),
	ECharJump_Back UMETA(DisplayName = "后跳"),
	ECharJump_SprintForward UMETA(DisplayName = "加速跳"),
	ECharJump_CrouchForward UMETA(DisplayName = "蹲前跳"),
	ECharJump_CrouchBackward UMETA(DisplayName = "蹲后跳"),
	ECharJump_SightADSForward UMETA(DisplayName = "指定倍镜ADS跳跃"),

	ECharJump_Max UMETA(DisplayName = "无")
};

// 角色表现特殊状态
UENUM(BlueprintType)
enum class ECharAnimSpecicalState :uint8
{
	Normal,
	Rescuing,
	Parachute,
	Climb,
	NearDeath,
	Zipline,
};

// 角色Zipline
UENUM(BlueprintType)
enum class ECharZipLineState :uint8
{
	None,
	ZiplineVertical,
	ZiplineNotLeftHand,
	NearWallRootOffset,
};

UENUM(BlueprintType)
enum class ECharAnimRescueType : uint8
{
	None,
	Rescuing,
	RescuingOther,
	RescuingSelf
};

UENUM(BlueprintType)
enum class ECharAnimClimbOverType : uint8
{
	Below,
	Level,
	Above,
	High,
	Hanging
};

USTRUCT(BlueprintType)
struct FOrientationWarpingAngleConfig
{
	GENERATED_USTRUCT_BODY()

	// Caution! Currently this only work with an apex-standard blend space, which 
	// use horizontal axis to be its direction index axis, and start from 0. 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Default)
	TArray<float> OrientationWarpingAngles;
};

USTRUCT(BlueprintType)
struct FOrientationWarpingSpineConfig
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, Category = OrientationWarping)
	TEnumAsByte<EAxis::Type> YawRotationAxis;

	UPROPERTY(EditAnywhere, Category = OrientationWarping)
	FBoneReference SpineBone;

	UPROPERTY(EditAnywhere, Category = OrientationWarping)
	float InterpWeight;
};

UENUM(BlueprintType)
enum class ECharacterCameraPoseType :uint8
{
	Stand UMETA(DisplayName = "站"),
	Crouch UMETA(DisplayName = "地面蹲"),
	Dying UMETA(DisplayName = "倒地"),
	Sliding UMETA(DisplayName = "滑铲"),
	AirCrouch UMETA(DisplayName = "空中蹲"),
	InCatMode UMETA(DisplayName = "Her13猫形态"),
	Max UMETA(DisplayName = "无") //Max 255
};


UENUM(BlueprintType)
enum class EPawnRotationMode : uint8
{
	VelocityDirection,
	ViewDirection,
	Aiming
};

UENUM(BlueprintType)
enum class ENeonInAirRotationMode : uint8
{
	RotateToVelocityOnJump,
	KeepRelativeRotation,
	KeepWorldRotation
};


#pragma region [BaseMovementState]
USTRUCT(BlueprintType)
struct FNeonBaseMovementState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	TObjectPtr<UPrimitiveComponent> Primitive{ nullptr };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FName BoneName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bBaseChanged{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bHasRelativeLocation{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bHasRelativeRotation{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FVector Location{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FQuat Rotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FRotator DeltaRotation{ ForceInit };
};

#pragma endregion [BaseMovementState]

#pragma region [GroundedState]
UENUM(BlueprintType)
enum class ENeonHipsDirection : uint8
{
	Forward,
	Backward,
	LeftForward,
	LeftBackward,
	RightForward,
	RightBackward,
};

USTRUCT(BlueprintType)
struct FNeonVelocityBlendState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bReinitializationRequired{ true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float ForwardAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float BackwardAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float LeftAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float RightAmount{ 0.0f };
};

USTRUCT(BlueprintType)
struct FNeonRotationYawOffsetsState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float ForwardAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float BackwardAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float LeftAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float RightAngle{ 0.0f };
};

UENUM(BlueprintType)
enum class ENeonMovementDirection : uint8
{
	Forward,
	Backward,
	Left,
	Right
};

USTRUCT(BlueprintType)
struct FNeonMovementDirectionCache
{
	GENERATED_BODY()

private:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (AllowPrivateAccess))
	ENeonMovementDirection MovementDirection{ ENeonMovementDirection::Forward };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (AllowPrivateAccess))
	bool bForward{ true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (AllowPrivateAccess))
	bool bBackward{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (AllowPrivateAccess))
	bool bLeft{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (AllowPrivateAccess))
	bool bRight{ false };

public:
	constexpr FNeonMovementDirectionCache() = default;

	// ReSharper disable once CppNonExplicitConvertingConstructor
	constexpr FNeonMovementDirectionCache(const ENeonMovementDirection NewMovementDirection)
	{
		MovementDirection = NewMovementDirection;

		bForward = MovementDirection == ENeonMovementDirection::Forward;
		bBackward = MovementDirection == ENeonMovementDirection::Backward;
		bLeft = MovementDirection == ENeonMovementDirection::Left;
		bRight = MovementDirection == ENeonMovementDirection::Right;
	}

	constexpr bool IsForward() const
	{
		return bForward;
	}

	constexpr bool IsBackward() const
	{
		return bBackward;
	}

	constexpr bool IsLeft() const
	{
		return bLeft;
	}

	constexpr bool IsRight() const
	{
		return bRight;
	}

	// ReSharper disable once CppNonExplicitConversionOperator
	constexpr operator ENeonMovementDirection() const
	{
		return MovementDirection;
	}
};


USTRUCT(BlueprintType)
struct FNeonGroundedState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	ENeonHipsDirection HipsDirection{ ENeonHipsDirection::Forward };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -1, ClampMax = 1))
	float HipsDirectionLockAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bPivotActivationRequested{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bPivotActive{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FNeonMovementDirectionCache MovementDirection;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FNeonVelocityBlendState VelocityBlend;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FNeonRotationYawOffsetsState RotationYawOffsets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "s"))
	float SprintTime{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -1, ClampMax = 1))
	float SprintAccelerationAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float SprintBlockAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float WalkRunBlendAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float StrideBlendAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "x"))
	float StandingPlayRate{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "x"))
	float CrouchingPlayRate{ 1.0f };
};
#pragma endregion [GroundedState]

#pragma region [LocomotionState]
USTRUCT(BlueprintType)
struct FNeonLocomotionState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bHasInput{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float ViewRelativeTargetYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float InputYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bHasSpeed{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "cm/s"))
	float Speed{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FVector PreviousVelocity{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FVector Velocity{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float VelocityYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FVector Acceleration{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0))
	float MaxAcceleration{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0))
	float MaxBrakingDeceleration{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	float WalkableFloorZ{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bMoving{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bRotationTowardsLastInputDirectionBlocked{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bMovingSmooth{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float TargetYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FVector Location{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FRotator Rotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	FQuat RotationQuaternion{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float PreviousYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ForceUnits = "deg/s"))
	float YawSpeed{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ForceUnits = "x"))
	float Scale{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "cm"))
	float CapsuleRadius{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "cm"))
	float CapsuleHalfHeight{ 0.0f };

	// Used for extra smooth actor rotation, in other cases equal to the regular target yaw angle.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float SmoothTargetYawAngle{ 0.0f };
};
#pragma endregion [LocomotionState]

#pragma region [InAir]
USTRUCT(BlueprintType)
struct FNeonInAirState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ForceUnits = "cm/s"))
	float VerticalVelocity{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bJumpRequested{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon")
	bool bJumped{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ForceUnits = "x"))
	float JumpPlayRate{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon", Meta = (ClampMin = 0, ClampMax = 1))
	float GroundPredictionAmount{ 1.0f };
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonViewNetworkSmoothingState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bEnabled{ false };

	// Used to track the time of the last server move.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "s"))
	float ServerTime{ 0.0f };

	// Used to track client time as we try to match the server.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "s"))
	float ClientTime{ 0.0f };

	// Used for remembering how much time passed between server corrections.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "s"))
	float Duration{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FRotator InitialRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FRotator TargetRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FRotator CurrentRotation{ ForceInit };
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonViewState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FNeonViewNetworkSmoothingState NetworkSmoothing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FRotator Rotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "deg/s"))
	float YawSpeed{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float PreviousYawAngle{ 0.0f };
};
#pragma endregion [InAir]

#pragma region [FootState]
USTRUCT(BlueprintType)
struct FNeonFootState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float IkAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float LockAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector TargetLocation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat TargetRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector LockLocation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat LockRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector LockComponentRelativeLocation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat LockComponentRelativeRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector LockMovementBaseRelativeLocation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat LockMovementBaseRelativeRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	float OffsetTargetLocationZ{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat OffsetTargetRotation{ ForceInit };

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	// FNeonSpringFloatState OffsetSpringState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	float OffsetLocationZ{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat OffsetRotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector IkLocation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FQuat IkRotation{ ForceInit };
};

USTRUCT(BlueprintType)
struct FNeonFeetState
{
	GENERATED_BODY()

	// Choose whether a foot is planted or about to plant when stopping using the foot planted animation
	// curve. A value less than 0.5 means the foot is planted and a value more than 0.5 means the
	// foot is still in the air. The foot planted curve also determines which foot is planted (or
	// about to plant). Positive values mean the right foot is planted, negative values mean the left.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -1, ClampMax = 1))
	float FootPlantedAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float FeetCrossingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FNeonFootState Left;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FNeonFootState  Right;

	// Pelvis
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FVector2f MinMaxPelvisOffsetZ{ ForceInit };
};
#pragma endregion [FootState]

#pragma region [PoseState]
USTRUCT(BlueprintType)
struct FNeonPoseState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float GroundedAmount{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float InAirAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float StandingAmount{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float CrouchingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float MovingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 3))
	float GaitAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float GaitWalkingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float GaitRunningAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float GaitSprintingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 3))
	float UnweightedGaitAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float UnweightedGaitWalkingAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float UnweightedGaitRunningAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float UnweightedGaitSprintingAmount{ 0.0f };
};
#pragma endregion [PoseState]

#pragma region [ViewState]
USTRUCT(BlueprintType)
struct FNeonLookState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bReinitializationRequired{ true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float WorldYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float YawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -90, ClampMax = 90, ForceUnits = "deg"))
	float PitchAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float YawForwardAmount{ 0.5f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 0.5))
	float YawLeftAmount{ 0.5f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0.5, ClampMax = 1))
	float YawRightAmount{ 0.5f };
};

USTRUCT(BlueprintType)
struct FNeonSpineRotationState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bSpineRotationAllowed{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float SpineAmount{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float InitialYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float TargetYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float CurrentYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float YawAngle{ 0.0f };
};

USTRUCT(BlueprintType)
struct FNeonViewAnimationState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FRotator Rotation{ ForceInit };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -180, ClampMax = 180, ForceUnits = "deg"))
	float YawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "deg/s"))
	float YawSpeed{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = -90, ClampMax = 90, ForceUnits = "deg"))
	float PitchAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float PitchAmount{ 0.5f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 1))
	float LookAmount{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FNeonSpineRotationState SpineRotation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FNeonLookState Look;
};


#pragma endregion [ViewState]


#pragma region [RotateInPlaceState]
USTRUCT(BlueprintType)
struct FNeonRotateInPlaceState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bRotatingLeft{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bRotatingRight{ false };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "x"))
	float PlayRate{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bFootLockInhibited{ false };
};

#pragma endregion [RotateInPlaceState]


#pragma region [TurnInPlaceState]
USTRUCT(BlueprintType)
struct FNeonTurnInPlaceState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ForceUnits = "s"))
	float ActivationDelay{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	FName QueuedSlotName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ClampMax = 180, ForceUnits = "deg"))
	float QueuedTurnYawAngle{ 0.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON", Meta = (ClampMin = 0, ForceUnits = "x"))
	float PlayRate{ 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NEON")
	bool bFootLockInhibited{ false };
};
#pragma endregion [TurnInPlaceState]