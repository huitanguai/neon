// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "LyraAttributeSet.h"
#include "NeonTurretAttributeSet.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonTurretAttributeSet : public ULyraAttributeSet
{
	GENERATED_BODY()

public:
	UNeonTurretAttributeSet();
	
	ATTRIBUTE_ACCESSORS(UNeonTurretAttributeSet, SparePart);

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
protected:

	UFUNCTION()
	void OnRep_SparePart(const FGameplayAttributeData& OldValue);

private:

	// The base amount of damage to apply in the damage execution.
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_SparePart, Category = "Neon|Turret", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData SparePart;
};
