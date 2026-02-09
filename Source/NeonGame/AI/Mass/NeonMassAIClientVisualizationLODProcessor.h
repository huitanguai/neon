// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "MassVisualizationLODProcessor.h"
#include "NeonMassAIClientVisualizationLODProcessor.generated.h"

/*
 * NeonMassAI Client 可视化LOD计算
 */
UCLASS(meta=(DisplayName="Neon MassAI Client visualization LOD"))
class NEONGAME_API UNeonMassAIClientVisualizationLODProcessor : public UMassVisualizationLODProcessor
{
	GENERATED_BODY()
public:
	UNeonMassAIClientVisualizationLODProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
};


