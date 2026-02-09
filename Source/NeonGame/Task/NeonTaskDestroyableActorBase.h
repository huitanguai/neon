// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonTaskItemActorBase.h"
#include "AI/Spawn/NeonAISceneDestroyable.h"
#include "NeonTaskDestroyableActorBase.generated.h"

class USphereComponent;
class UNiagaraSystem;

UCLASS()
class NEONGAME_API ANeonTaskDestroyableActorBase : public ANeonAISceneDestroyable, public INeonTaskItemActorInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonTaskDestroyableActorBase();
	
	// ILocationActorIdInterface
	virtual int32 GetActorLocationId() const override;
	virtual int64 GetActorLocationInstanceId() const override;
	virtual void SetLocationId(int32 NewLocationId) override;
	virtual bool ResetLocationId(int32 NewLocationId) override;
	// ~ILocationActorIdInterface

	// INeonTaskItemActorInterface
	// 获取Outer中为ANeonTaskLevelInstance类型的LI，再拿到里面唯一的TaskActor的GUID。
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual FGuid GetOuterLevelInstanceOwnerTaskActorGuid() const override;
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual ETaskItemState GetTaskItemState() const override;
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual void SetTaskItemState(ETaskItemState NewState) override;
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual int32 GetOwnerSpawnerActorId() const override;
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual void SetOwnerSpawnerActorId(int32 NewID) override;
	UFUNCTION(BlueprintImplementableEvent, Category = "NeonTaskItemActorInterface")
	void OnStateChanged();
	// ~INeonTaskItemActorInterface
public:
	/** 是否使用StaticMesh，不使用则自行创建 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUseMeshCollision = true;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "task")
	TObjectPtr<UNeonTaskItemActorComponent> NeonTaskItemActorComponent;
	
};
