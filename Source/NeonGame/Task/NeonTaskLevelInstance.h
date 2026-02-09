#pragma once

#include "CoreMinimal.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "NeonTaskLevelInstance.generated.h"

UCLASS(BlueprintType, ClassGroup = NeonTask)
class NEONGAME_API ANeonTaskLevelInstance : public ALevelInstance
{
	GENERATED_BODY()

public:
	ANeonTaskLevelInstance();

	void RegisterTaskContextActor(class ANeonTaskContextActor* InActor);

	UFUNCTION(BlueprintCallable, Category = "Identifier")
	FGuid GetTaskContextActorUniqueId() const;

#if WITH_EDITOR
	/** 纯逻辑：根据 ID 获取内部 Actor 列表，此函数可在运行时或编辑器下调用 */
	UFUNCTION(BlueprintCallable, Category = "NeonTask|Query")
	TArray<AActor*> GetActorsByLocationId(int32 TargetId) const;

	/** 检查当前是否处于编辑状态（封装引擎子系统） */
	UFUNCTION(BlueprintPure, Category = "NeonTask|Query")
	bool IsEditingMode() const;

	UFUNCTION(BlueprintCallable, Category = "NeonTask|Query")
	void FocusOnActor(AActor* TargetActor);
#endif

protected:
	UPROPERTY()
	TObjectPtr<ANeonTaskContextActor> TaskContextActor;
};
