// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "LyraAttributeSet.h"
#include "NeonBerserkerAttributeSet.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonBerserkerAttributeSet : public ULyraAttributeSet
{
	GENERATED_BODY()

public:
	UNeonBerserkerAttributeSet();
	
	ATTRIBUTE_ACCESSORS(UNeonBerserkerAttributeSet, FakeHealth);

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	
	
protected:
	UFUNCTION()
	void OnRep_FakeHealth(const FGameplayAttributeData& OldValue);

	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;

private:

	// The base amount of damage to apply in the damage execution.
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_FakeHealth, Category = "Neon|Berserker", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData FakeHealth;
};
