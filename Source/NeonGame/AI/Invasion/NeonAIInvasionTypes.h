#pragma once

#include "AI/Delivery/NeonAIDeliverySpawnerBase.h"
#include "NeonAIInvasionTypes.generated.h"

class UNeonAIInvasionSubsystem;
// AI 入侵 脚本 spawner
UCLASS(Abstract)
class UNeonAIInvasionScriptSpawnerBase : public UNeonAIDeliveryScriptSpawnerBase
{
	GENERATED_BODY()

public:
	virtual void Initialize(UNeonAISpawnerSubsystemBase* SpawnerSubsystem) override;
	virtual void Reset() override;
	
protected:
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<UNeonAIInvasionSubsystem> CachedInvasionSubsystem;
};