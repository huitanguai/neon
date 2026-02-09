#pragma once

#include "MassSignalProcessorBase.h"
#include "NeonMassAICharacterDeadProcessor.generated.h"

UCLASS()
class UNeonMassAICharacterDeadStartProcessor : public UMassSignalProcessorBase
{
	GENERATED_BODY()

public:
	UNeonMassAICharacterDeadStartProcessor();

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;
};

UCLASS()
class UNeonMassAICharacterDeadFinishProcesser : public UMassSignalProcessorBase
{
	GENERATED_BODY()

public:
	UNeonMassAICharacterDeadFinishProcesser();

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;
	
};