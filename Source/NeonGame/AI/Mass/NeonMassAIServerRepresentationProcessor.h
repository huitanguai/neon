#pragma once

#include "MassRepresentationProcessor.h"
#include "NeonMassAIServerRepresentationProcessor.generated.h"

/**
 * 服务器端可视化计算
 */
UCLASS(meta = (DisplayName = "Neon Mass AI Server Representation"))
class NEONGAME_API UNeonMassAIServerRepresentationProcessor : public UMassVisualizationProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIServerRepresentationProcessor();

	/** Configure the owned FMassEntityQuery instances to express processor's requirements */
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
};
