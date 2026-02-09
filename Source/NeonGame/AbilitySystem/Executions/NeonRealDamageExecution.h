#pragma once
#include "GameplayEffectExecutionCalculation.h"
#include "NeonRealDamageExecution.generated.h"

UCLASS()
class NEONGAME_API UNeonRealDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UNeonRealDamageExecution();

protected:

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
