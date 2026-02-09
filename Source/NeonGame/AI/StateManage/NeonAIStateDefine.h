#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonAIStateDefine.generated.h"

// TODO: 将受伤状态移至当前文件中，并迁入状态集合集中管理，AICondition判断新增条件用于测试状态

// AI的行为状态所处的组类别，互斥
UENUM(BlueprintType)
enum class ENeonAIBehaviorStateGroup :uint8
{
	Relax = 0				UMETA(DisplayName = "休闲"),
	Combat = 1				UMETA(DisplayName = "战斗"),
};

// AI的行为状态枚举，互斥
UENUM(BlueprintType)
enum class ENeonAIBehaviorState : uint8
{
	Idle = 0				UMETA(DisplayName = "休闲状态"),
	Patrol = 1				UMETA(DisplayName = "巡逻状态"),
	Search = 2				UMETA(DisplayName = "搜索状态"),
	Alert = 3				UMETA(DisplayName = "警戒状态"),
	Combat = 4				UMETA(DisplayName = "战斗状态"),
	RequestSupport = 5		UMETA(DisplayName = "请求支援"),
	ExitCombat = 6			UMETA(DisplayName = "退战斗状态"),
	Max,
};

// 行为状态细分
#pragma region BehaviorState Detail

// 巡逻行为策略
UENUM(BlueprintType)
enum class ENeonAIPatrolBehaviorStrategy : uint8
{
	Default = 0				UMETA(DisplayName = "默认"),
	ToArea = 1				UMETA(DisplayName = "向区域移动"),
	ToPlayer = 2			UMETA(DisplayName = "向玩家移动"),
};

// 战斗行为策略
UENUM(BlueprintType)
enum class ENeonAICombatBehaviorStrategy : uint8
{
	Default = 0				UMETA(DisplayName = "默认"),
	SeekNearestPlayer = 1	UMETA(DisplayName = "寻找最近玩家强制战斗"),
};

#pragma endregion 

// AI的生命周期状态枚举，互斥
UENUM(BlueprintType)
enum class ENeonAILifeCycleState : uint8
{
	None = 0				UMETA(DisplayName = "未设置"),
	Born = 1				UMETA(DisplayName = "出生"),
	Alive = 2				UMETA(DisplayName = "存活"),
	Dying = 3				UMETA(DisplayName = "濒死"),
	Dead = 4				UMETA(DisplayName = "死亡"),
	Max
};

// AI异常状态枚举，非互斥
UENUM(meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAIAbnormalState : uint32
{
	None = 0				UMETA(DisplayName = "无异常"),
	HitLevel1 = 1 << 0		UMETA(DisplayName = "受击等级1"),
	HitLevel2 = 1 << 1		UMETA(DisplayName = "受击等级2"),
	HitLevel3 = 1 << 2		UMETA(DisplayName = "受击等级3"),
	Stun = 1 << 3			UMETA(DisplayName = "眩晕"),
	Poison = 1 << 4			UMETA(DisplayName = "中毒"),
};
ENUM_CLASS_FLAGS(ENeonAIAbnormalState);

// AI逻辑失去控制状态，非互斥
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAIOutOfLogicControlState : uint8
{
	None = 0				UMETA(DisplayName = "正常"),
	OutOfNav = 1 << 0		UMETA(DisplayName = "超出导航范围"),
};
ENUM_CLASS_FLAGS(ENeonAIOutOfLogicControlState);

// AI状态位运算操作枚举
UENUM(BlueprintType)
enum class ENeonAIStateBitwiseOperation : uint8
{
	And,
	Not,
	Or,
	Xor
};

// 用于描述一个特定的行为状态
USTRUCT(BlueprintType)
struct FNeonAIBehaviorStateDescription
{
	GENERATED_BODY()

	// 行为枚举
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Behavior)
	ENeonAIBehaviorState BehaviorState;

	// 巡逻行为策略
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Behavior)
	ENeonAIPatrolBehaviorStrategy PatrolBehaviorStrategy;

	// 战斗行为策略
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Behavior)
	ENeonAICombatBehaviorStrategy CombatBehaviorStrategy;

	FORCEINLINE uint64 ToPackedId() const
	{
		uint64 Packed = 0;
		Packed |= static_cast<uint64>(BehaviorState);
		Packed |= static_cast<uint64>(PatrolBehaviorStrategy) << 8;
		Packed |= static_cast<uint64>(CombatBehaviorStrategy) << 16;
		return Packed;
	}

	bool operator==(const FNeonAIBehaviorStateDescription& Other) const
	{
		return ToPackedId() == Other.ToPackedId();
	}

	friend uint32 GetTypeHash(const FNeonAIBehaviorStateDescription& Value)
	{
		uint64 PackedId = Value.ToPackedId();
		return GetTypeHash(PackedId);
	}
};

// AI状态合集
USTRUCT(BlueprintType)
struct FNeonAIStateCollection
{
	GENERATED_BODY()

	friend class UNeonAIStateManageComponent;
public:
	// 读取接口
	ENeonAIBehaviorStateGroup GetBehaviorStateGroup() const { return BehaviorStateGroup; }
	ENeonAIBehaviorState GetBehaviorState() const { return BehaviorState; }
	ENeonAILifeCycleState GetLifeCycleState() const { return LifeCycleState; }
	ENeonAIAbnormalState GetAbnormalState() const { return AbnormalState; }
	ENeonAIOutOfLogicControlState GetOutOfLogicControlState() const { return OutOfLogicControlState; }

	// 互斥状态切换接口
	void SwitchToBehaviorStateGroup(ENeonAIBehaviorStateGroup NewGroup);
	void SwitchToBehaviorState(ENeonAIBehaviorState NewState);
	void SwitchToLifeCycleState(ENeonAILifeCycleState NewState);

	// 非互斥状态修改接口
	bool IsInAbnormalState(ENeonAIAbnormalState StateMask, ENeonAIStateBitwiseOperation Operation) const;
	void AddAbnormalState(ENeonAIAbnormalState StateMask);
	void RemoveAbnormalState(ENeonAIAbnormalState StateMask);
	void ClearAbnormalState();

	bool IsInOutOfLogicControlState(ENeonAIOutOfLogicControlState State, ENeonAIStateBitwiseOperation Operation) const;
	void AddOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask);
	void RemoveOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask);
	void ClearOutOfLogicControlState();

	// Debug 描述
	FString ToDebugString() const;

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	/**
	 * 
	 */
	void ResetStateCollection();

private:
	// 对外不可见，Blueprint 只读
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ENeonAIBehaviorStateGroup BehaviorStateGroup = ENeonAIBehaviorStateGroup::Relax;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ENeonAIBehaviorState BehaviorState = ENeonAIBehaviorState::Idle;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ENeonAILifeCycleState LifeCycleState = ENeonAILifeCycleState::Max;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ENeonAIAbnormalState AbnormalState = ENeonAIAbnormalState::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ENeonAIOutOfLogicControlState OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;
};

// 使结构体启用自定义网络序列化
template<>
struct TStructOpsTypeTraits<FNeonAIStateCollection> : public TStructOpsTypeTraitsBase2<FNeonAIStateCollection>
{
	enum
	{
		WithNetSerializer = true
	};
};
