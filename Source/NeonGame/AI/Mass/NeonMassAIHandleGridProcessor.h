#pragma once

#include "MassObserverProcessor.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "NeonMassAIHandleGridProcessor.generated.h"

UCLASS()
class NEONGAME_API UNeonMassAIHandleGridProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIHandleGridProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};

UCLASS()
class NEONGAME_API UNeonMassAIHandleGridRemoverProcessor : public UMassObserverProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAIHandleGridRemoverProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};
