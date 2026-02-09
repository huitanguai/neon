#pragma once

#include "CoreMinimal.h"
#include "Task/LocationActorBase.h"
#include "NeonTaskContextActor.generated.h"

UCLASS()
class NEONGAME_API ANeonTaskContextActor : public ALocationActorBase
{
	GENERATED_BODY()

public:
	ANeonTaskContextActor();

	UFUNCTION(BlueprintCallable, Category = "Identifier")
	FGuid GetTaskContextActorUniqueId() const;

	UFUNCTION(BlueprintCallable, Category = "Identifier")
	int32 GetTaskId() const;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable)
	void RegisterAll();

	UFUNCTION()
	void RegisterToOuterLevelInstance();

	UFUNCTION(BlueprintImplementableEvent)
	void OnClientLogin();

private:
	UPROPERTY(ReplicatedUsing = OnRep_TaskContextActorUniqueId)
	FGuid TaskContextActorUniqueId = FGuid();

	UFUNCTION()
	void OnRep_TaskContextActorUniqueId();

private:
	UPROPERTY(EditAnywhere, Category = "task")
	int32 TaskId = -1;
};
