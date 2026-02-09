#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonNavModifierComponent.h"
#include "NeonDynamicNavModifierActor.generated.h"

class UStaticMeshComponent;

/**
 * ANeonDynamicNavModifierActor
 * 
 * Base class for Actors that dynamically modify navigation connectivity (e.g., Gates, Destructible Walls).
 * Combines a StaticMesh with a NavModifierComponent.
 * Handles logic for toggling passage (Collision & NavArea) at runtime.
 */
UCLASS()
class NEONGAME_API ANeonDynamicNavModifierActor : public AActor
{
	GENERATED_BODY()
	
public:	
	ANeonDynamicNavModifierActor();

protected:
	virtual void BeginPlay() override;

public:	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	// The Navigation Modifier component used to verify/override navigation areas.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNeonNavModifierComponent> ModifierComponent;

	// Initial state of the passage.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	bool bStartBlocked = true;

	// Unlocks the passage (NavArea_Default + NoCollision).
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void UnlockPassage();

	// Locks the passage (NavArea_Null + Original Collision).
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void LockPassage();

	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void TogglePassage();

	UFUNCTION(BlueprintPure, Category = "Neon|Navigation")
	bool IsLocked() const { return bIsLocked; }

private:
	bool bIsLocked;
	ECollisionEnabled::Type CachedCollisionType;
};
