// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Task/LocationActorBase.h"
#include "TaskComponent.generated.h"


UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class NEONGAME_API UTaskComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UTaskComponent(const FObjectInitializer& ObjectInitializer);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(Server, Reliable)
	void SetAIActorActive(int actorId, bool bActive);

	UFUNCTION( BlueprintCallable)
	void SetActorActive(int actorId, bool bActive);

	UFUNCTION(Server, Reliable)
	void SetAIActorPause(int actorId, bool bActive);

	UFUNCTION(BlueprintCallable)
	void SetActorPause(int actorId, bool bPause);

	UFUNCTION(Server, Reliable)
	void AwardItem(int32 ItemID, int32 Count);

	UFUNCTION(BlueprintCallable)
	void AwardItemFromTask(int32 ItemID, int32 Count);

	FGameplayMessageListenerHandle InventoryStackEventHandle;
	void OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload);

	UFUNCTION(BlueprintCallable)
	TArray<AActor*> GetLocationActorList(int32 ActorId);

	UFUNCTION(Server, Reliable)
	void SetGamePaused(bool bPaused);

	UFUNCTION(BlueprintCallable)
	void TaskSetGamePaused(bool bPaused);

	UFUNCTION(Server, Reliable, BlueprintCallable)
	void AddWardWeaponToPlayer(int32 SlotIndex);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void CPPTaskTargetUpdateRPC(int32 TaskId, const FString& TaskInfo);
	
	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void CPPTaskHasPreDoneMulticastRPC(int32 TaskId);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void CPPAcceptTaskMulticastRPC(const FString& TaskServerData);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void CPPSubmitTaskMulticastRPC(int32 TaskId, const FString& addAcceptList);
};
