// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Actor/Turret/NeonAITurretBase.h"
#include "Task/NeonTaskItemActorBase.h"
#include "TaskCannonBase.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API ATaskCannonBase : public ANeonAITurretBase, public INeonTaskItemActorInterface
{
	GENERATED_BODY()
	
public:
	ATaskCannonBase();

	// ILocationActorIdInterface
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual int32 GetActorLocationId() const override;
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual int64 GetActorLocationInstanceId() const override;
	virtual void SetLocationId(int32 NewLocationId) override;
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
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


protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "task")
	TObjectPtr<UNeonTaskItemActorComponent> NeonTaskItemActorComponent;

	/*UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 ActorId = 0;*/
	
	
};
