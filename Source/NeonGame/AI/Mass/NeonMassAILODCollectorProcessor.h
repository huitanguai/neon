// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassLODCollectorProcessor.h"
#include "MassLODDistanceCollectorProcessor.h"
#include "NeonMassAILODCollectorProcessor.generated.h"

/**
 * NeonMassAI LOD收集计算
 */
UCLASS()
class NEONGAME_API UNeonMassAILODCollectorProcessor : public UMassLODCollectorProcessor
{
	GENERATED_BODY()
public:
	UNeonMassAILODCollectorProcessor();
protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
};

UCLASS()
class UNeonMassAILODDistanceCollectorProcessor : public UMassLODDistanceCollectorProcessor
{
	GENERATED_BODY()

public:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
};
