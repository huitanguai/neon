// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystem/NeonAbilitySystemListener.h"
#include "NeonInputBufferComponent.generated.h"

class ULyraAbilitySystemComponent;
class UGameplayAbility;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonInputBufferComponent : public UActorComponent, public INeonAbilitySystemListener
{
	GENERATED_BODY()

public:
	UNeonInputBufferComponent();

	void BufferAbilityInput(FGameplayAbilitySpecHandle NewHandle);
	void BufferAbilityInputByClass(TSubclassOf<UGameplayAbility> AbilityClass);

	//~INeonAbilitySystemListener interface
	virtual void InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC) override;
	virtual void UninitializeFromAbilitySystem() override;
	//~End of INeonAbilitySystemListener interface

protected:
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SendBufferedInput(TSubclassOf<UGameplayAbility> AbilityClassToActivate);

	void OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount);
	void TryActivateBufferedAbility();
	FGameplayAbilitySpecHandle FindAbilitySpecHandleByClass(TSubclassOf<UGameplayAbility> AbilityClass) const;
	void UnregisterBlockingTagDelegate();

	UPROPERTY(EditDefaultsOnly, Category = "InputBuffering")
	FGameplayTag BlockingTagToListen = FGameplayTag::RequestGameplayTag(FName("Ability.Skill.BufferedBlocked"));

private:
	TWeakObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;
	FGameplayAbilitySpecHandle CurrentBufferedAbilityHandle;
	FDelegateHandle TagChangedDelegateHandle;
};
