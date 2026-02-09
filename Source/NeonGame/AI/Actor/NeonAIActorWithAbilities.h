// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "NeonAIActor.h"
#include "NeonAIActorWithAbilities.generated.h"

UCLASS()
class NEONGAME_API ANeonAIActorWithAbilities : public ANeonAIActor, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ANeonAIActorWithAbilities();

	virtual void BeginPlay() override;

#pragma region IAbilitySystemInterface
public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "NeonAIActorWithAbilities")
	ULyraHealthComponent* GetHealthComponent() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon/AI", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class ULyraAbilitySystemComponent> AbilitySystem;

	// Health attribute set used by this actor.
	UPROPERTY()
	TObjectPtr<const class ULyraHealthSet> HealthSet;
	// Combat attribute set used by this actor.
	UPROPERTY()
	TObjectPtr<const class ULyraCombatSet> CombatSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lyra|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class ULyraHealthComponent> HealthComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Abilities")
	TObjectPtr<class ULyraAbilitySet> AIAbilitySet;

	// Apply the startup gameplay abilities and effects
	void AddStartupGameplayAbilities();

	// Attempts to remove any startup gameplay abilities 
	void RemoveStartupGameplayAbilities();

	// Begins the death sequence for the character (disables collision, disables movement, etc...)
	UFUNCTION(BlueprintNativeEvent)
	void OnDeathStarted(AActor* OwningActor);

	// Ends the death sequence for the character (detaches controller, destroys pawn, etc...)
	UFUNCTION(BlueprintNativeEvent)
	void OnDeathFinished(AActor* OwningActor);

	UPROPERTY()
	int32 bAbilitiesInitialized;
#pragma endregion IAbilitySystemInterface
};
