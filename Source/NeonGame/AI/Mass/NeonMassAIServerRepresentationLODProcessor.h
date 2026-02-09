#pragma once

#include "MassDistanceLODProcessor.h"
#include "MassProcessor.h"
#include "MassVisualizationLODProcessor.h"
#include "NeonMassAIServerRepresentationLODProcessor.generated.h"

/**
 * 服务器端可视化LOD计算
 */
UCLASS()
class NEONGAME_API UNeonMassAIServerRepresentationLODProcessor : public UMassVisualizationLODProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIServerRepresentationLODProcessor();
	
protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery DeadEntityLimitQuery;
};

UCLASS()
class UNeonMassAIServerDistanceLODProcessor : public UMassDistanceLODProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIServerDistanceLODProcessor();
	
protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	UPROPERTY(config, EditDefaultsOnly, Category = "Mass")
	bool bDoAdjustmentFromCount = true;

	FMassEntityQuery CloseEntityAdjustDistanceQuery;
	FMassEntityQuery DeadEntityLimitQuery;
};
