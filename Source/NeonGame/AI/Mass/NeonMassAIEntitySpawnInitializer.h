#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "NeonMassAIEntitySpawnInitializer.generated.h"

/**
 * Initializes the AI entity.
 */
UCLASS()
class UNeonMassAIEntitySpawnInitializer : public UMassProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIEntitySpawnInitializer();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};

UCLASS()
class UNeonMassAIEntitySpawnClientInitializer : public UMassProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIEntitySpawnClientInitializer();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};
