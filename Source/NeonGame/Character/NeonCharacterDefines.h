#pragma once

#include "GameplayEffect.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveVector.h"
#include "Engine/EngineTypes.h"
#include "Engine/DataTable.h"
#include "Engine/HitResult.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/TargetData/GameplayAbilityTargetData_Preplace.h"
#include "Delegates/IDelegateInstance.h"
#include "NeonCharacterDefines.generated.h"


#pragma region NewCharacterState
UENUM(BlueprintType)
enum class ENeonCharacterState : uint8
{
	//走
	Walk = 0,
	//跑
	Run = 1,
	//冲刺
	Sprint = 2,
	//站
	Stand = 3,
	//跳
	Jump = 4,
	//蹲
	Crouch = 5,
	//滚
	Rolling = 6,
	//InAir
	InAir = 8,
	//飞扑
	Dive = 9,
	//匍匐
	Prone = 10,
	//攀爬/跨越/翻越
	ObstacleCrossing = 11,

	//持枪
	HoldGun = 21,
	//开火
	GunFire = 22,
	//换弹
	GunReload = 23,
	//瞄准
	GunADS = 24,
	//举枪
	RaiseGun = 25,
	//投掷手雷
	ThrowingGrenade = 26,
	//空手
	EmptyHand = 27,
	// 技能瞄准
	SkillADS = 28,
	//预开火
	PreFire = 30,
	
	//上限,因为StateMask是uint64，所以只能使用0-63
	//如果超过64, 我们需要改成bit算法
	__MAX = 63,
	ENeonCharacterState_Max
};

struct FGameplayTagEventInfo
{
	FGameplayTag EventTag;
	FDelegateHandle NewOrRemoveHandle;
	FDelegateHandle AnyCountChangeHandle;
	int32 Count;

	FGameplayTagEventInfo() : Count(0)
	{

	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonCharacterStateChange, ENeonCharacterState, StateType, bool, bValue);

USTRUCT(BlueprintType)
struct FNeonCharacterState
{
	GENERATED_BODY()

	uint64 StateMask = 0;

	UPROPERTY(NotReplicated)
	FNeonCharacterStateChange NeonCharacterStateChange;

	bool bSprint2Stand = false;
	bool bInputReleaseSprint = false;
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "Neon")
	uint8 DiveStep = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bWalk = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bRun = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bSprint = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bStand = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bJump = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bCrouch = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bRolling = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bInAir = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bDive = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bProne = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bObstacleCrossing = false;
	
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bHoldGun = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bGunFire = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bGunADS = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bGunReload = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bRaiseGun = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bThrowingGrenade = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bEmptyHand = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bSkillADS = false;
	UPROPERTY(BlueprintReadWrite, Category = "Neon")
	bool bPreFire = false;

	FNeonCharacterState& operator=(const FNeonCharacterState& Rhs);

	// 设置状态
	void SetState(ENeonCharacterState NewState, bool bValue = true);

	// 添加状态
	void AddState(ENeonCharacterState NewState);

	// 移除状态
	void RemoveState(ENeonCharacterState StateToRemove);

	// 检查是否包含某个状态
	bool HasState(ENeonCharacterState StateToCheck)
	{
		return (StateMask & (1ULL << static_cast<uint8>(StateToCheck))) != 0;
	}

	// 清除所有状态
	void ClearAllStates()
	{
		StateMask = 0;
				
		bRun = false;
		bSprint = false;
		bStand = false;
		bJump = false;
		bCrouch = false;
		bRolling = false;
		bInAir = false;
		bDive = false;
		bProne = false;
		bObstacleCrossing = false;

		bHoldGun = false;
		bGunFire = false;
		bGunADS = false;
		bGunReload = false;
		bRaiseGun = false;
		bThrowingGrenade = false;
		bEmptyHand = false;
		bSkillADS = false;
		bPreFire = false;
	}

	// 设置单一状态（清除其他所有状态）
	void SetSingleState(ENeonCharacterState NewState)
	{
		StateMask = (1ULL << static_cast<uint8>(NewState));
	}

	void UpdateStateMask()
	{
		// 清空当前状态
		StateMask = 0;

		// 根据各个bool值设置对应的状态位
		if (bWalk)     StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Walk));
		if (bRun)      StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Run));
		if (bSprint)   StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Sprint));
		if (bStand)    StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Stand));
		if (bJump)     StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Jump));
		if (bCrouch)   StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Crouch));
		if (bRolling)  StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Rolling));
		if (bInAir)    StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::InAir));
		if (bDive)    StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Dive));
		if (bProne)    StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::Prone));
		if (bObstacleCrossing) StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::ObstacleCrossing));
    
		if (bHoldGun)   StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::HoldGun));
		if (bGunFire)   StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::GunFire));
		if (bGunADS)    StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::GunADS));
		if (bGunReload) StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::GunReload));
		if (bRaiseGun)  StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::RaiseGun));
		if (bThrowingGrenade) StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::ThrowingGrenade));
		if (bEmptyHand) StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::EmptyHand));
		if (bSkillADS)  StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::SkillADS));
		if (bPreFire)  StateMask |= (1ULL << static_cast<uint8>(ENeonCharacterState::PreFire));
	}

	FString ToString() const;
};

UENUM(BlueprintType)
enum class ECharacterDiveStep : uint8
{
	// 飞扑起身
	DiveStart = 0,
	// 飞扑到地面
	Dive2Land = 1,
	// 飞扑到落下
	Dive2Fall = 2,
	// 匍匐到起身
	Land2Stand = 3,
	// 飞扑接翻滚
	Dive2Roll = 4,
	// 飞扑接布娃娃
	Dive2Ragdoll = 5,
	// 飞扑无敌
	DiveGod = 6,
	// 飞扑到匍匐起身
	Dive2ProneStand = 7,
	// 飞扑落下到地面
	Fall2Land = 8,
	// 飞扑落下继承速度事件
	DiveFallInheritSpeed = 9,
	// 飞扑动画通知预测开始查找地面
	DiveANStartFindFloor = 10,
	// 飞扑动画通知进入跌落
	DiveANGotoFalling = 11,
	// 飞扑匍匐起身通知, 锁靶向
	Dive2ProneStandANBlockTargeted = 12,
};

#pragma endregion NewCharacterState

// ----------------------------------------------------------------------------
//伤害值传入类型
UENUM(BlueprintType)
enum class ENeonDamageApplyType : uint8
{
	GEClass = 0,
	GESpec = 1,
	DamageValue = 2,
};

// 伤害来源类型
UENUM(BlueprintType)
enum class ENeonDamageCauserType : uint8
{
	Default              UMETA(DisplayName = "默认"),
	Weapon               UMETA(DisplayName = "武器"),
	Grenade              UMETA(DisplayName = "手雷"),
	MonsterSkill         UMETA(DisplayName = "怪物技能"),
};

// 伤害源类型
UENUM(BlueprintType)
enum class ENeonDamageType : uint8
{
	PointDamage          UMETA(DisplayName = "点伤害"),
	RadialDamage         UMETA(DisplayName = "范围伤害"),
};

// 所有伤害类型的公共业务字段，便于后续快速添加新的字段
USTRUCT(Blueprintable)
struct FNeonCommonDamageConfig
{
	GENERATED_BODY()

	// 攻击等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo", meta = (ClampMin = "0"))
	int32 AttackLevel = 1;

	// 攻击冲量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo")
	float AttackImpulse = 100.0f;

	// 受击值. 仅作用于受击动画反馈, 并非血量计算相关参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo")
	float HitVal = 10.0f;

	//是否启用自定义冲击力方向
	UPROPERTY(BlueprintReadWrite, Category = "DamageConfig")
	bool bUseCustomHitDirection = false;

	//以怪物的正前方为参考方向  0-360作为冲击力方向
	UPROPERTY(BlueprintReadWrite, Category = "DamageConfig")
	float CustomHitDirection = .0f;
	
	// 对破坏物造成的伤害
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo", meta = (ClampMin = "0"))
	float SceneDestroyableDamage = 0.f;

	// 对破坏物造成的伤害等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo")
	int32 SceneDestroyableLevel = -1;

	// 对破坏物造成的冲量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo", meta = (ClampMin = "0"))
	float SceneDestroyableMagnitude = 0;

	// 是否重载同阵营的伤害系数(小于0表示不重载，否则重载)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo")
	float OverrideSameTeamDamageMultiplier = -1.f;

	// 伤害来源类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CommonDamageInfo")
	ENeonDamageCauserType DamageCauserType = ENeonDamageCauserType::Default;

	FString ToString() const;
};

// 作为默认的伤害配置参数，也可以不用此结构体，自定义相关伤害参数，但尽量包含 FNeonCommonDamageConfig 信息
USTRUCT(Blueprintable)
struct FNeonUnifiedDamageConfig
{
	GENERATED_BODY()

	// 基础伤害值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig")
	float Damage = 5.0f; // 添加一个默认值

	// 伤害类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig")
	ENeonDamageType DamageType = ENeonDamageType::PointDamage;

	// 对于范围伤害，是否区分内外圈效果（如果内外圈对应的受击表现效果是一致的，则不用打开此开关）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig", meta = (EditCondition = "DamageType == ENeonDamageType::RadialDamage", EditConditionHides = true))
	bool bSeparateInnerOuterEffect = false;

	// 伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig", meta = (EditCondition = "!bSeparateInnerOuterEffect", EditConditionHides = true))
	FGameplayTag DamageTypeTag;

	// 对于范围伤害，内圈伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig", meta = (EditCondition = "bSeparateInnerOuterEffect", EditConditionHides = true))
	FGameplayTag InnerDamageTypeTag;

	// 对于范围伤害，外圈伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig", meta = (EditCondition = "bSeparateInnerOuterEffect", EditConditionHides = true))
	FGameplayTag OuterDamageTypeTag;

	// 一些公共的业务伤害字段
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageConfig")
	FNeonCommonDamageConfig CommonDamageInfo;

};

//USTRUCT 伤害源相关扩展数据，主要放一些特定伤害对应的业务字段
USTRUCT(Blueprintable)
struct FDamageCauserExtendInfo
{
	GENERATED_BODY()

	// 伤害源的位置，范围伤害武器需传递伤害源中心点【DamageType=PointDamage可以缺省，DamageType=RadialDamage的时候必须填写】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageCauserHitInfo")
	FVector CauserOrigin = FVector::ZeroVector;

	// 造成这次伤害时伤害源影响的范围，用来做部位伤害时的获取受击的多个骨骼 【DamageType=PointDamage可以缺省，DamageType=RadialDamage的时候必须填写】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageCauserHitInfo")
	float DamageRadius = 100.f;
	
	// 伤害附加TagContainer，用于施加不同的效果(如眩晕等等)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageCauserHitInfo")
	FGameplayTagContainer AdditionalDamageTag;

	FString ToString() const;
};

// 伤害上下文数据
USTRUCT(BlueprintType)
struct FNeonDamageContext
{
	GENERATED_BODY()

	// 基础伤害值
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float Damage = 5.0f;

	// 伤害类型Tag
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FGameplayTag DamageTypeTag;
	
	// 造成伤害的Actor
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<AActor> Instigator = nullptr;

	// 伤害的武器BP
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<AActor> DamageCauser = nullptr;

	// 造成伤害的武器实例
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<UObject> DamageCausersAddtional = nullptr;

	// 造成伤害方的阵营id【预防owner死亡，伤害判定时获取不到阵营id，如果缺省，将尝试从Instigator中获取阵营id】
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 TeamID = INDEX_NONE;

	// 额外数据
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FHitResult DamageHitResult;

	// 公共的业务字段
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FNeonCommonDamageConfig CommonDamageInfo;

	// 伤害源相关扩展数据
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FDamageCauserExtendInfo DamageCauserExtendInfo;

	FString GetInstigatorInfo() const;

	FString ToString() const;

	// GameplayEffect类
	//UPROPERTY(BlueprintReadWrite, EditAnywhere)
	//TSubclassOf<UGameplayEffect> GameplayEffectClass;

	//GES
	//UPROPERTY(BlueprintReadWrite, EditAnywhere)
	//FGameplayEffectSpec  GameplayEffectSpec;

	// GameplayEffect等级
	//UPROPERTY(BlueprintReadWrite, EditAnywhere)
	//int32 GameplayEffectLevel = 1;

	// 堆叠次数
	//UPROPERTY(BlueprintReadWrite, EditAnywhere)
	//int32 Stacks = 1;
	// 
	// 设置标记，用于判断使用哪种类型作为伤害传入值
	//UPROPERTY(BlueprintReadWrite, EditAnywhere)
	//ENeonDamageApplyType DamageApplyType = ENeonDamageApplyType::GEClass;
};

// 返回对应的部位伤害计算结果
USTRUCT(BlueprintType)
struct FBodypartDamageResult
{
	GENERATED_BODY()

	// 对应的部位名称
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString BodypartName;

	// 计算伤害时对应的骨骼名
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName SocketName;

	// 对部位造成的伤害
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float BodypartDamage = 0.0f;

	// 换算后对本体造成的伤害
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float MainBodyDamage = 0.0f;

	// 部位剩余血量
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float BodyPartRemainHealth = 0.0f;

	// 本次伤害是否对本体致命
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bWasFatal = false;

	// 本次伤害是否被阻挡--伤害等级 < 护甲等级
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bDamageBlocked = false;

	// 击中的是否是主体部位
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool IsMainPart = false;

	// 击中的是否是弱点部位
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool IsWeakPart = false;

	FString ToString() const;
};

// 返回对应的伤害结果
USTRUCT(BlueprintType)
struct FNeonDamageResult
{
	GENERATED_BODY()

	// 实际造成的伤害
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ActualDamage = 0.0f;

	// 是否致命
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bWasFatal = false;

	// 应用的GameplayEffect句柄
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<FActiveGameplayEffectHandle> AppliedEffects;
	
	// 本次伤害被阻挡--伤害等级 < 护甲等级
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bDamageBlocked = false;

	// 对应的部位伤害信息，一次伤害可能包含多个部位伤害数据，注意下面的ToString默认不要打印这个，以免信息太多
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<FBodypartDamageResult> BodypartDamageResults;

	FString ToString() const;
};


//Judge is server
#define IS_SERVER_OR_STANDALONE (NM_Client != GetNetMode())
//Judge is client
#define IS_CLIENT (NM_Client == GetNetMode())
//Judge is dedicated server
#define IS_DEDICATED_SERVER (NM_DedicatedServer == GetNetMode())
//Judge is listen server
#define IS_LISTEN_SERVER (NM_ListenServer == GetNetMode())
//Judge is server
#define IS_SERVER (IS_DEDICATED_SERVER || IS_LISTEN_SERVER)
//Judge is standalone
#define IS_STAND_ALONE (NM_Standalone == GetNetMode())
//Judge is server or standalone
#define IS_SERVER_OR_STAND_ALONE (IS_SERVER||IS_STAND_ALONE)
//Judge is server or standalone
#define IS_CLIENT_OR_STAND_ALONE (IS_CLIENT||IS_STAND_ALONE)
//Judge is AUTONOMOUS client
#define IS_AUTONOMOUS_CLIENT (ROLE_AutonomousProxy == Role)
//Judge is SIMULATE client
#define IS_SIMULATED_CLIENT (ROLE_SimulatedProxy == Role)
#define IS_SINGLE_PLAYER_FROM_PAWN(Pawn) (ROLE_Authority == Role&&Pawn->IsLocallyControlled())
#define IS_SINGLE_PLAYERF_ROM_CONTROLLER(Controller) (ROLE_Authority == Role&&Controller->IsLocalPlayerController())

//check raw pointer is valid or return
#define CHECK_RAW_POINTER_IS_VALID_OR_RETURN(Pointer) if(nullptr==(Pointer)){return;}
//check raw pointer is valid or return val
#define CHECK_RAW_POINTER_IS_VALID_OR_RETURN_VAL(Pointer,Val) if(nullptr==(Pointer)){return (Val);}
#define CHECK_RAW_POINTER_IS_VALID_OR_RETURN_VAL_WITH_MSG(Pointer,Val,_LogCategory,_LogType,_Msg, ...)  \
if(nullptr==(Pointer)) \
{ \
	UE_LOG(_LogCategory,_LogType,_Msg, ##__VA_ARGS__); \
	return (Val); \
}

// check condition or return
#define CHECK_CONDITION_TRUE_OR_RETURN(Condition)                                                                                \
	if (false == (Condition))                                                                                                    \
	{                                                                                                                            \
		return;                                                                                                                  \
	}
#define CHECK_CONDITION_TRUE_OR_RETURN_VAL(Condition, Val)                                                                       \
	if (false == (Condition))                                                                                                    \
	{                                                                                                                            \
		return (Val);                                                                                                            \
	}
#define CHECK_CONDITION_TRUE_OR_RETURN_WITH_MSG(Condition, _LogCategory, _LogType, _Msg, ...)                                    \
	if (false == (Condition))                                                                                                    \
	{                                                                                                                            \
		UE_LOG(_LogCategory, _LogType, _Msg, ##__VA_ARGS__);                                                                     \
		return;                                                                                                                  \
	}
#define CHECK_CONDITION_TRUE_OR_RETURN_VAL_WITH_MSG(Condition, Val, _LogCategory, _LogType, _Msg, ...)                           \
	if (false == (Condition))                                                                                                    \
	{                                                                                                                            \
		UE_LOG(_LogCategory, _LogType, _Msg, ##__VA_ARGS__);                                                                     \
		return (Val);                                                                                                            \
	}


UENUM(BlueprintType)
enum class ESlidingFormula : uint8
{
	None = 0,
	Gravity = 0x1 UMETA(DisplayName = "斜坡重力公式"),
	ExpDecay = 0x2 UMETA(DisplayName = "指数衰减"),
	ConstDecay = 0x3 UMETA(DisplayName = "常数衰减"),
	WantToStopDecay = 0x4 UMETA(DisplayName = "手动取消额外衰减"),
	PlayerControlAcceleration = 0x5 UMETA(DisplayName = "玩家控制速度影响"),
	PlayerControlAccelerationAffectDir = 0x6 UMETA(DisplayName = "玩家控制速度影响速度方向")
};

UENUM(BlueprintType)
enum class ENeonCameraLerpType : uint8
{
	//无
	None,

	CameraRelativeLocation,
	CameraRelativeRotation,
	SpringArmRelativeLocation,
	SpringArmLength,
	Fov,
	SeparateFov,


	_Max,
};

UENUM(BlueprintType)
enum class ENeonCameraModifyType : uint8
{
	//无
	None,
	Add,
	Multiply,
	MultiplicativeAdd,
	Override,
};

USTRUCT(BlueprintType)
struct FStateLerpInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	uint8 Priority;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	ENeonCameraModifyType ModifyType = ENeonCameraModifyType::Multiply;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float DelayTime = 0.f;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool UseCurve = true;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (EditCondition = "UseCurve == false"))
	FVector FPPTargetValue;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (EditCondition = "UseCurve == false"))
	FVector TPPTargetValue;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (EditCondition = "UseCurve == false"))
	float LerpTime = 2.f;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (EditCondition = "UseCurve == true"))
	TObjectPtr<UCurveVector> LerpCurve = nullptr;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (EditCondition = "UseCurve == true"))
	FVector CurveScale = FVector(1.f);
};

USTRUCT(BlueprintType)
struct FStateLerpArrayInfos
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<ENeonCameraLerpType, FStateLerpInfo> Infos;
};

UENUM(BlueprintType)
enum EClimbOverFrom
{
	EClimbOverFrom_Falling,
	EClimbOverFrom_Climbing,
	EClimbOverFrom_Hanging,
	EClimbOverFrom_Max,
};

UENUM(BlueprintType)
enum class EViewControlReason:uint8
{
	PlayerInput, //玩家输入
	ShootWeaponFireRecoil, //反冲
	ShootWeaponFireSpring, //回弹
	ShootWeaponProgramBreath, //枪械程序化呼吸
};

USTRUCT(BlueprintType)
struct FCameraStateNodeRef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	int32 NodeIndex = INDEX_NONE;
};

UENUM(BlueprintType)
enum class EHeroHitDirection : uint8
{
	Front,
	FrontRight,
	Right,
	BackRight,
	Back,
	BackLeft,
	Left,
	FrontLeft
};

UENUM(BlueprintType)
enum class EHeroHitType : uint8
{
	Ragdoll,
	InPlace,
	Moving,
	Max
};

USTRUCT(BlueprintType)
struct FNeonHitFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EHeroHitDirection HitDirection;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bFaceDown;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EHeroHitType HitType;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer DamageTag = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer OwnerTag = FGameplayTagContainer::EmptyContainer;
	
	FNeonHitFilter(): HitDirection(EHeroHitDirection::Front), bFaceDown(false), HitType(EHeroHitType::Max)
	{
	}
};

USTRUCT(BlueprintType)
struct FNeonHitOutputFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float Cooldown;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float Percentage;
	
	FNeonHitOutputFilter(): Cooldown(0.f), Percentage(0)
	{
	}
};

USTRUCT(BlueprintType)
struct FPredictionMontageInfo
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	uint32 LocalID;

	/** AnimMontage ref */
	UPROPERTY()
	TObjectPtr<class UAnimMontage> AnimMontage;

	/** Play Rate */
	UPROPERTY()
	float PlayRate;

	/** Montage position */
	UPROPERTY()
	float Position;

	/** Montage current blend time */
	UPROPERTY()
	float BlendTime;

	UPROPERTY()
	float AnimRootMotionTranslationScale;

	/** NextSectionID */
	UPROPERTY()
	uint8 NextSectionID;

	UPROPERTY()
	bool bRepPlayRate;

	UPROPERTY()
	bool bRepPosition;

	UPROPERTY()
	bool bStopped;

	UPROPERTY()
	bool bIgnoreMotionBlend;

	UPROPERTY()
	bool bNetStopAll;

	UPROPERTY()
	uint8 TargetMovementMode;

	UPROPERTY()
	FGameplayTag GaitGameplayTag;

	UPROPERTY()
	FGameplayTag RotationModeGameplayTag;

	UPROPERTY()
	FGameplayTag StanceGameplayTag;

	UPROPERTY()
	uint8 CurrCharacterRopeStep;
public:

	FPredictionMontageInfo()
		: LocalID(0)
		, AnimMontage(nullptr)
		, PlayRate(1.f)
		, Position(0.f)
		, BlendTime(-1.f)
		, AnimRootMotionTranslationScale(1.f)
		, NextSectionID(0)
		, bRepPlayRate(false)
		, bRepPosition(false)
		, bStopped(false)
		, bIgnoreMotionBlend(false)
		, bNetStopAll(false)
		, TargetMovementMode(MOVE_None)
		, CurrCharacterRopeStep(0)
	{
	}

	/*
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
	{
		bOutSuccess = true;

		Ar << LocalID;
		Ar << AnimMontage;
		Ar << PlayRate;
		Ar << Position;
		Ar << BlendTime;

		// uint8 NextSectionID;
		// uint8 bRepPlayRate : 1;
		// uint8 bRepPosition : 1;
		// uint8 IsStopped : 1;
		// uint8 ForcePlayBit : 1;
		// uint8 SkipPositionCorrection : 1;
		// uint8 IgnoreMotionBlend : 1;
		// uint8 TargetMovementMode;
		return true;
	}
	*/

	FString ToString() const;

	bool operator==(const FPredictionMontageInfo& InOther) const
	{
		return InOther.LocalID == LocalID && InOther.AnimMontage == AnimMontage;
	}
};


USTRUCT(BlueprintType)
struct FLevelTrapInfo
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	TObjectPtr<AActor> Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	int32 DTId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	double Speed; 

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	bool isBreakSprint;

	// 要激活的技能TriggerTag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	FGameplayTag TriggerTag_LevelTrap;

	// 进入环境的LocomotionTags
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	FGameplayTagContainer Locomotion_Environment_Tags;

	// 后处理CameraPostProcess
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelTrapInfo")
	FGameplayTagContainer CameraPostProcess_Tags;

	FString ToString() const;
};


USTRUCT(BlueprintType)
struct FHeroMutualExclusionEffectLocostate
{
	GENERATED_BODY()

	// 进入时是否影响Locostate
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Locostate")
	bool bEnterEffectLocostate = false;

	// 进入时期望设置的步态
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Gait")
	FGameplayTag EnterGait4GameplayTag;

	// 进入时期望设置的旋转模式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Rotate")
	FGameplayTag EnterRotationMode4GameplayTag;

	// 进入时期望设置的姿态
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero StandTag")
	FGameplayTag EnterStance4GameplayTag;

	// 离开时是否影响Locostate
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Locostate")
	bool bCheckCurrentRotationMode = false;

	// 离开时是否影响Locostate
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Locostate")
	bool bLeaveEffectLocostate = false;

	// 离开时期望设置的步态
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Gait")
	FGameplayTag LeaveGait4GameplayTag;

	// 离开时期望设置的旋转模式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Rotate")
	FGameplayTag LeaveRotationMode4GameplayTag;

	// 离开时期望设置的步态
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero StandTag")
	FGameplayTag LeaveStance4GameplayTag;

	// 离开时是否尝试激活冲刺
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero State")
	bool bLeaveEffectTrySprint = false;
};

USTRUCT(BlueprintType)
struct FHeroMutualExclusionEffectSpeed
{
	GENERATED_BODY()

	// true: 进入时尝试修改的速度值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	bool bEnterEffectSpeedValue = false;

	// 进入时的期望设置的速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	float SpeedValue = 200.f;

	// true: 进入时尝试修改的速度比例
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	bool bEnterEffectSpeedRatio = false;

	// 进入时的期望设置的速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	float SpeedRatio = 1.f;

	// 进入时是否忽略Other速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	bool bIgnoreOther = false;

	// 进入时是否叠加
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	bool bOverlay = false;

	// 进入时的期望设置的速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	bool bMutual = true;

	
};


USTRUCT(BlueprintType)
struct FHeroMutualExclusionLocostateTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 技能的AbilityTag或者OwnedTag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero AbilityTag Or OwnedTag")
	FGameplayTag ASCTag;

	// true: 仅在客户端运行, 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Client/Server")
	bool bOnlyClient = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Locostate")
	FHeroMutualExclusionEffectLocostate EffectLocostate;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero Speed")
	FHeroMutualExclusionEffectSpeed EffectSpeed;
};