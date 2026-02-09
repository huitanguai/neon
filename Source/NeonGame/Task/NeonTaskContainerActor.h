#pragma once

#include "CoreMinimal.h"
#include "NeonTaskItemActorBase.h"
#include "NeonTaskContainerActor.generated.h"

UCLASS(Abstract)
class NEONGAME_API ANeonTaskContainerActor : public ANeonTaskItemActorBase
{
	GENERATED_BODY()

public:
	ANeonTaskContainerActor();

#if WITH_EDITOR
	virtual void DrawReferenceActorsDebugLine();
#endif //WITH_EDITOR

private:
#if WITH_EDITOR
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PushSelectionToProxies() override;

	static void DrawReferenceSpawnableLines(const ANeonTaskItemActorBase* ByReferencedActor,
	                                        const TArray<TSoftObjectPtr<ANeonTaskItemActorBase>>& ReferencedActors,
	                                        FColor LineColor = FColor::Purple);
#endif //WITH_EDITOR

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "任务", DisplayName = "任务物件容器")
	TArray<TSoftObjectPtr<ANeonTaskItemActorBase>> SpawnerBox;
};
