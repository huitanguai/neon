#pragma once

#include "CoreMinimal.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "NeonSquadTypes.generated.h"

// 无效 SquadID 常量
static constexpr int32 InvalidSquadID = -1;

// 定义小队的当前状态
UENUM(BlueprintType)
enum class ENeonSquadState : uint8
{
	Idle UMETA(DisplayName = "空闲"),
	Assemble UMETA(DisplayName = "集合"),
	Patrol UMETA(DisplayName = "巡逻"),
	Combat UMETA(DisplayName = "战斗"),
	Search UMETA(DisplayName = "搜寻"),
	Retreat UMETA(DisplayName = "撤退")
};

// 小队控制后端
UENUM(BlueprintType)
enum class ENeonSquadControlBackend : uint8
{
	LegacyCpp UMETA(DisplayName = "C++ Legacy"),
	StateTree UMETA(DisplayName = "StateTree")
};

// 定义小队使用的队形类型
UENUM(BlueprintType)
enum class ENeonFormationType : uint8
{
	Line UMETA(DisplayName = "一字长蛇阵"),
	Wedge UMETA(DisplayName = "楔形阵"),
	Column UMETA(DisplayName = "纵队"),
	Circle UMETA(DisplayName = "圆形阵"),
	Rectangle UMETA(DisplayName = "长方形阵")
};

// 保存小队成员运行时信息的结构体
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonSquadMemberInfo
{
	GENERATED_BODY()

	// 对实际 Actor (Character/Pawn) 的引用
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> AgentActor = nullptr;

	// 计算出的相对于队长的队形偏移量
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector RelativeFormationOffset = FVector::ZeroVector;

	// 小队成员数组中的索引
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MemberIndex = -1;

	// 该成员当前是否为队长？
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsLeader = false;

	// 缓存的目标位置，用于在非计算帧平滑移动指令
	UPROPERTY()
	FVector CachedTargetLocation = FVector::ZeroVector;

	// 上次下发移动指令的时间戳（秒）
	UPROPERTY()
	float LastMoveCommandTime = 0.0f;

	// 缓存的行为状态，便于队伍逻辑基于状态做过滤
	UPROPERTY()
	ENeonAIBehaviorState CachedBehaviorState = ENeonAIBehaviorState::Idle;

	// 缓存的行为状态组，便于队伍整体战斗/放松判定
	UPROPERTY()
	ENeonAIBehaviorStateGroup CachedBehaviorStateGroup = ENeonAIBehaviorStateGroup::Relax;

	// 分配的队形槽位索引（非队长从 1 开始）
	UPROPERTY()
	int32 AssignedFormationSlot = INDEX_NONE;

	// 追赶加速窗口剩余时间（秒）
	UPROPERTY()
	float CatchUpBoostRemaining = 0.0f;

	// 用于解绑行为状态变更委托（当前动态委托不需要句柄，预留以便扩展）
	FDelegateHandle BehaviorStateChangedHandle;

	bool operator==(const FNeonSquadMemberInfo& Other) const
	{
		return AgentActor == Other.AgentActor;
	}
};
