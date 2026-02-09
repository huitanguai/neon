// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "MassRepresentationProcessor.h"
#include "NeonMassAIClientVisualizationProcessor.generated.h"

/**
 * 客户端可视化切换
 */
UCLASS(meta = (DisplayName = "NeonMassAI Client Visualization"))
class NEONGAME_API UNeonMassAIClientVisualizationProcessor : public UMassVisualizationProcessor
{
	GENERATED_BODY()
public:
	UNeonMassAIClientVisualizationProcessor();

protected:

	/** Configure the owned FMassEntityQuery instances to express processor's requirements */
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
};