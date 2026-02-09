// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Actor/NeonAIActor.h"
#include "Task/NeonTaskItemActorBase.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "TaskAIItemBase.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API ATaskAIItemBase : public ANeonAIActor, public INeonTaskItemActorInterface, public INeonDamageHandlerInterface
{
	GENERATED_BODY()

public:
	ATaskAIItemBase();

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

	UFUNCTION()
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	UFUNCTION(BlueprintImplementableEvent)
	FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext);

	UFUNCTION()
	virtual bool IsAlive() const override;

	UFUNCTION(BlueprintImplementableEvent)
	bool IsActorAlive() const;

	UFUNCTION(BlueprintCallable)
	void SetTeamId(const FGenericTeamId& NewTeamID);

	UFUNCTION(BlueprintCallable)
	FGenericTeamId GetTeamId();

	

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "task", meta = (ClampMin = "0", UIMin = "0"))
	float Health;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	FBuoyData BuoyData;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "task")
	TObjectPtr<UNeonTaskItemActorComponent> NeonTaskItemActorComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 ActorId = 0;
	
};
