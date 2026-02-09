#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "NeonMassAISyncToActorProcessor.generated.h"

/**
 * 实体到Actor的信息传递
 * 目前简单处理，不以Translator的形式
 */
UCLASS()
class NEONGAME_API UNeonMassAISyncToActorProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UNeonMassAISyncToActorProcessor();
	
protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};