#pragma once

#include "CoreMinimal.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "UObject/Interface.h"
#include "NeonSquadMemberInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class UNeonSquadMemberInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 由 Agent (Character, Vehicle 等) 实现的接口，使其能成为小队的一部分。
 */
class NEONGAME_API INeonSquadMemberInterface
{
	GENERATED_BODY()

public:
	// --- 核心小队管理 ---

	// 为 Agent 分配小队 ID
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void SetSquadID(int32 ID);

	// 获取当前小队 ID (-1 表示无)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	int32 GetSquadID() const;

	// --- 权力优先级 ---

	// 获取成员的权力优先级（越高越容易成为队长）
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	int32 GetSquadMemberAuthorityPriority() const;

	// 设置成员的权力优先级（运行时动态调整）
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void SetSquadMemberAuthorityPriority(int32 NewPriority);

	// 绑定/解绑权力优先级变更事件
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void RegisterSquadMemberAuthorityPriorityChanged(UObject* Listener, FName FunctionName, bool bRegister);

	// --- 命令 (由 SquadController 发送) ---

	// 命令 Agent 移动到特定位置 (队形点)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void ReceiveSquadOrder_MoveTo(FVector TargetLocation);

	// 命令 Agent 立即停止
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void ReceiveSquadOrder_Stop();

	// 命令 Agent 攻击特定目标
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void ReceiveSquadOrder_Attack(AActor* TargetActor);

	// 命令 Agent 进入特定状态 (例如蹲伏、警戒)
	// 后续可扩展。

	// --- 查询 (发送给 SquadController) ---

	// 获取当前位置用于小队计算
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	FVector GetSquadMemberLocation() const;

	//  获取成员小队当前动画在当前帧的速度
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	float GetSquadMemberCurrentAnimationAverageSpeed() const;
	
	// 获取成员小队当前动画的平均速度
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	float GetSquadMemberCurrentAnimationSpeed() const;

	// 设置成员目标速度 (用于同步配速)（通过设置速度比率实现）
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void SetSquadMemberTargetSpeed(float NewSpeed);

	// 获取成员移动速度比率
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	float GetSquadMemberMoveSpeedScale() const;

	// 设置成员移动速度比率
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void SetSquadMemberMoveSpeedScale(float NewSpeedScale);

	// 查询当前行为状态
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	ENeonAIBehaviorState GetSquadMemberBehaviorState() const;

	// 查询当前行为状态组
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	ENeonAIBehaviorStateGroup GetSquadMemberBehaviorStateGroup() const;

	// 绑定/解绑行为状态变更事件
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Neon|Squad")
	void RegisterSquadMemberBehaviorStateChanged(UObject* Listener, FName FunctionName, bool bRegister);
};
