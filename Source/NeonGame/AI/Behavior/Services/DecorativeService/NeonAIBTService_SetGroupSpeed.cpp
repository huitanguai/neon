// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAIBTService_SetGroupSpeed.h"
#include "AIController.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Data/NeonAICharacterConfigDataTable.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_SetGroupSpeed::UNeonAIBTService_SetGroupSpeed()
{
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = true;  // 启用Tick持续检查

	bResetOnCease = true;
	QueryType = ENeonAISpeedQueryType::UseAbsoluteSpeed;
	CustomSpeedScale = 1.0f;
}

void UNeonAIBTService_SetGroupSpeed::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	const AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller)
	{
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Controller->GetPawn());
	if (!AICharacter)
	{
		return;
	}
	UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(AICharacter->GetMovementComponent());
	if (!MovementComponent)
	{
		return;
	}

	FNeonAIBTService_SetGroupSpeedMemory* Memory = CastInstanceNodeMemory<FNeonAIBTService_SetGroupSpeedMemory>(NodeMemory);
	if (!Memory)
	{
		return;
	}

	// 保存原速度（总倍率，用于恢复）
	if (bResetOnCease)
	{
		Memory->SavedSpeedScale = MovementComponent->CachedSpeedScaleRatio;

#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(AICharacter, LogNeonAI, Log,
			TEXT("[SetGroupSpeed] Init | SavedScale=%.3f")
			, Memory->SavedSpeedScale);
#endif
	}
}

void UNeonAIBTService_SetGroupSpeed::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	const AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller)
	{
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Controller->GetPawn());
	if (!AICharacter)
	{
		return;
	}
	UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(AICharacter->GetMovementComponent());
	if (!MovementComponent)
	{
		return;
	}

	FNeonAIBTService_SetGroupSpeedMemory* Memory = CastInstanceNodeMemory<FNeonAIBTService_SetGroupSpeedMemory>(NodeMemory);
	if (!Memory)
	{
		return;
	}

	switch (QueryType)
	{
	case ENeonAISpeedQueryType::UseAbsoluteSpeed:
		{
			// 直接使用 CMC 的接口设置绝对速度
			MovementComponent->SetTargetAbsoluteSpeed(TargetAbsoluteSpeed);
			break;
		}
	case ENeonAISpeedQueryType::UseCustomScale:
		{
			// 自定义倍率模式
			MovementComponent->SetSpeedScale(CustomSpeedScale);
			break;
		}
	case ENeonAISpeedQueryType::ByRace:
	case ENeonAISpeedQueryType::ByAITag:
		{
			const float SpeedScale = QuerySpeedScaleFromDataTable(AICharacter);
			MovementComponent->SetSpeedScale(SpeedScale);
			break;
		}
	}
}

void UNeonAIBTService_SetGroupSpeed::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	if (!bResetOnCease)
	{
		return;
	}
	const AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller)
	{
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Controller->GetPawn());
	if (!AICharacter)
	{
		return;
	}
	UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(AICharacter->GetMovementComponent());
	if (!MovementComponent)
	{
		return;
	}
	FNeonAIBTService_SetGroupSpeedMemory* Memory = CastInstanceNodeMemory<FNeonAIBTService_SetGroupSpeedMemory>(NodeMemory);
	if (Memory)
	{
		const float OldScale = MovementComponent->CachedSpeedScaleRatio;
		MovementComponent->SetSpeedScale(Memory->SavedSpeedScale);

#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(AICharacter, LogNeonAI, Log,
			TEXT("[SetGroupSpeed] Restore | Scale %.3f->%.3f")
			, OldScale, Memory->SavedSpeedScale);
#endif
		Memory->Reset();
	}
}

uint16 UNeonAIBTService_SetGroupSpeed::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_SetGroupSpeedMemory);
}

void UNeonAIBTService_SetGroupSpeed::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_SetGroupSpeedMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_SetGroupSpeed::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_SetGroupSpeedMemory>(NodeMemory, CleanupType);
}

float UNeonAIBTService_SetGroupSpeed::QuerySpeedScaleFromDataTable(const ANeonAICharacter* AICharacter) const
{
	if (!AICharacter)
	{
		return 1.0f;
	}
	const FGameplayTag AITag = AICharacter->GetAITag();
	if (!AITag.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("[SetGroupSpeed] %s: Invalid AITag"), *AICharacter->GetName());
		return 1.0f;
	}
	const UNeonAIManager* AIManager = UNeonAIManager::Get(AICharacter);
	if (!AIManager)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("[SetGroupSpeed] AIManager not found"));
		return 1.0f;
	}
	const FNeonAICharacterConfigTableRow* ConfigRow = AIManager->TryGetCharacterConfigTableRow(AITag);
	if (!ConfigRow)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("[SetGroupSpeed] %s: Config not found for %s"), *AICharacter->GetName(), *AITag.ToString());
		return 1.0f;
	}
	float ResultSpeedScale = 1.0f;
	switch (QueryType)
	{
	case ENeonAISpeedQueryType::ByRace:
		// TODO: 数据表更新GroupSpeedScale字段后取消注释
		// ResultSpeedScale = ConfigRow->GroupSpeedScale;
		break;
	case ENeonAISpeedQueryType::ByAITag:
		// TODO: 数据表更新GroupSpeedScale字段后取消注释
		// ResultSpeedScale = ConfigRow->GroupSpeedScale;
		break;
	default:
		break;
	}
	return ResultSpeedScale;
}
