// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FlexPatrol/Public/BTTaskExecutePatrol.h"
#include "NeonAIBTTaskExecutePatrol.generated.h"

UCLASS(Blueprintable)
class NEONGAME_API UNeonAIBTTaskExecutePatrol : public UBTTaskExecutePatrol
{
	GENERATED_BODY()

public:
	UNeonAIBTTaskExecutePatrol();

	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
