// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"

#include "NeonItemWithPadSpawner.generated.h"

namespace EEndPlayReason { enum Type : int; }

class APawn;
class UCapsuleComponent;
class ULyraInventoryItemDefinition;
class ULyraWeaponPickupDefinition;
class UObject;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FFrame;
struct FGameplayTag;
struct FHitResult;

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemWithPadSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonItemWithPadSpawner();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	void OnConstruction(const FTransform& Transform) override;


	//The amount of time between weapon pickup and weapon spawning in seconds
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemPickup")
	float CoolDownTime;
protected:

	//物品ID
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Neon|ItemPickup")
	int32 ItemID = -1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, ReplicatedUsing = OnRep_ItemAvailable, Category = "Neon|ItemPickup")
	bool bIsItemAvailable;


	//Delay between when the weapon is made available and when we check for a pawn standing in the spawner. Used to give the bIsItemAvailable OnRep time to fire and play FX. 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemPickup")
	float CheckExistingOverlapDelay;

 	//Used to drive weapon respawn time indicators 0-1
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Neon|ItemPickup")
	float CoolDownPercentage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemPickup|Pickup")
	int32 SpawnCoolDownSeconds;

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemPickup")
	TObjectPtr<UCapsuleComponent> CollisionVolume;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemPickup")
	TObjectPtr<UStaticMeshComponent> PadMesh;

	UPROPERTY(BlueprintReadOnly, Category = "Neon|ItemPickup")
	TObjectPtr<UStaticMeshComponent>ItemMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Neon|ItemPickup")
	float ItemMeshRotationSpeed;

	FTimerHandle CoolDownTimerHandle;

	FTimerHandle CheckOverlapsDelayTimerHandle;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult);

	//Check for pawns standing on pad when the weapon is spawned. 
	void CheckForExistingOverlaps();

	UFUNCTION(BlueprintNativeEvent)
	void AttemptPickUpItem(APawn* Pawn);

	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|ItemPickup")
	bool GiveItem(int32 ItemConfigID, APawn* ReceivingPawn);

	void StartCoolDown();

	UFUNCTION(BlueprintCallable, Category = "Neon|ItemPickup")
	void ResetCoolDown();

	UFUNCTION()
	void OnCoolDownTimerComplete();

	void SetItemPickupVisibility(bool bShouldBeVisible);

	UFUNCTION(BlueprintNativeEvent, Category = "Neon|ItemPickup")
	void PlayPickupEffects();

	UFUNCTION(BlueprintNativeEvent, Category = "Neon|ItemPickup")
	void PlayRespawnEffects();

	UFUNCTION()
	void OnRep_ItemAvailable();

	/** Searches an item definition type for a matching stat and returns the value, or 0 if not found */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|ItemPickup")
	static int32 GetDefaultStatFromItemID(const int32 ItemConfigID, FGameplayTag StatTag);
};
