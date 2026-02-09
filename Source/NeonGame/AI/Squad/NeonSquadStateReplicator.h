#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "NeonSquadTypes.h"
#include "NeonSquadStateReplicator.generated.h"

// 针对客户端复制优化的结构体
USTRUCT()
struct FNeonSquadReplicatedInfo
{
	GENERATED_BODY()

	UPROPERTY()
	int32 SquadID = InvalidSquadID;

	UPROPERTY()
	ENeonSquadState CurrentState = ENeonSquadState::Idle;

	UPROPERTY()
	int32 LeaderID = -1; // 可选: 用于客户端查找的 ID, 或者可以是 Actor*

	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;
};

/**
 * 由 NeonSquadManagerSubsystem 生成的 AInfo Actor，用于处理网络复制。
 * Subsystems 本身不支持原生复制，所以这个代理是必要的。
 */
UCLASS()
class NEONGAME_API ANeonSquadStateReplicator : public AInfo
{
	GENERATED_BODY()

public:
	ANeonSquadStateReplicator();

	// --- 网络复制 ---
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 从 Subsystem 更新数据 (仅限服务器)
	void Server_UpdateSquadInfo(int32 SquadID, const FNeonSquadReplicatedInfo& NewInfo);
	void Server_RemoveSquadInfo(int32 SquadID);

protected:
	// 复制的小队信息数组
	UPROPERTY(Replicated)
	TArray<FNeonSquadReplicatedInfo> ReplicatedSquads;
};
