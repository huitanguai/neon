// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIBTTaskExecutePatrol.h"
#include "AI/NeonAILog.h"
#include "FlexPatrolComponent.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTTaskExecutePatrol::UNeonAIBTTaskExecutePatrol()
{
	bNotifyTick = true;
}

void UNeonAIBTTaskExecutePatrol::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);
	if (NodeMemory)
	{
		FBTInstanceComponent* MyMemory = reinterpret_cast<FBTInstanceComponent*>(NodeMemory);
		if (MyMemory->PatrolComponent)
		{
			if (!MyMemory->PatrolComponent->IsPatrolActive())
			{
				//OwnerComp.OnTaskFinished(this, EBTNodeResult::Succeeded);
				//bNotifyTick = false;
				this->FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
			}
		}
		//NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT("[lvzx] UNeonAIBTTaskExecutePatrol TickTask"));
	}
}
