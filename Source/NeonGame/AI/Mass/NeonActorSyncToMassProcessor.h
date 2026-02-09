#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "NeonActorSyncToMassProcessor.generated.h"

/**
 * 处理Actor到Mass的一些数据同步
 * 暂时简单处理，不以Translator的形式
 */
UCLASS()
class NEONGAME_API UNeonActorSyncToMassProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UNeonActorSyncToMassProcessor();
protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

	FMassEntityQuery EntityQuery;
};